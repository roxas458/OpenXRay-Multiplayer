#pragma once
#include "oxrmp/rescue_wire.hpp"
#include <algorithm>
#include <map>
#include <optional>
#include <utility>
#include <vector>
namespace oxrmp::rescue {
inline std::uint32_t slot_generation(const RescueFrame& f) noexcept {return f.source_generation?f.source_generation:f.generation;}
enum class Phase { idle,sealing,armed,countdown,preparing,committing,recovery };
using Ids=std::vector<std::uint64_t>;
using Commands=std::vector<std::pair<std::uint64_t,RescueFrame>>;
inline std::uint64_t roster_id(Ids guests) {
    if(guests.empty()||guests.size()>7)return 0;
    std::sort(guests.begin(),guests.end());
    if(guests.front()<2 || std::adjacent_find(guests.begin(),guests.end())!=guests.end())return 0;
    std::uint64_t h=14695981039346656037ull;
    for(auto id:guests)for(unsigned i=0;i<8;++i){h^=static_cast<unsigned char>(id>>(i*8));h*=1099511628211ull;}
    return h?h:1;
}
// Single owner: call tick with the ACTUAL ready roster before processing receipts.
// staged local disk operations must run outside this pure coordinator. Including
// member 1 in every quorum prevents treating a queued host QuickLoad as success.
class Host {
    using V=RescueVerb;
    struct Slot {std::uint64_t fingerprint=0;bool ack=false;};
    Phase phase_=Phase::idle;
    std::map<std::uint64_t,Slot> slots_;
    RescueFrame key_{};
    std::uint32_t previous_slot_=0;
    std::map<std::uint64_t,Slot> previous_;
    std::uint64_t since_=0;
    Commands out_;
    void emit(V verb) {
        for(auto& row:slots_){
            auto f=key_;f.verb=verb;f.fingerprint=verb==V::seal||verb==V::abort?0:row.second.fingerprint;
            f.recovery=verb==V::abort&&phase_==Phase::committing;
            out_.emplace_back(row.first,f);row.second.ack=false;
        }
    }
    void cancel(bool unchanged=true){
        out_.clear();
        // Rechecking A under the new B transaction is not replaying an old
        // seal. Every member is challenged with the exact receipt it supplied
        // for its own A slot. Failure to recheck is terminal, never recursive.
        if(unchanged && phase_==Phase::sealing && previous_slot_ && !key_.source_generation){
            key_.source_generation=previous_slot_;previous_slot_=0;
            slots_.swap(previous_);previous_.clear();emit(V::rebind);return;
        }
        previous_slot_=0;previous_.clear();emit(V::abort);phase_=phase_==Phase::committing?Phase::recovery:Phase::idle;
    }
    static bool waiting(Phase p){return p==Phase::sealing||p==Phase::preparing||p==Phase::committing;}
    void expire(std::uint64_t now){
        // Native compressed save/load may be slow. Expiry is never a receipt.
        if(waiting(phase_) && now>=since_ && now-since_>=60000){since_=now;cancel();}
    }
public:
    Phase phase() const noexcept{return phase_;}
    const RescueFrame& current() const noexcept{return key_;}
    Commands take(){Commands r;r.swap(out_);return r;}
    bool seal(std::uint64_t session,std::uint64_t level,std::uint32_t generation,const Ids& guests,std::uint64_t now){
        const auto roster=roster_id(guests);
        if(!out_.empty()||!session||!level||!generation||!roster||(phase_!=Phase::idle&&phase_!=Phase::armed))return false;
        if(key_.session && (key_.session!=session||generation<=key_.generation))return false;
        previous_slot_=0;previous_.clear();
        if(phase_==Phase::armed && key_.level==level && key_.roster==roster && slots_.size()==guests.size()+1 &&
            std::all_of(guests.begin(),guests.end(),[&](auto id){return slots_.count(id)!=0;})){
            previous_slot_=slot_generation(key_);previous_=slots_;
        }
        key_={session,level,roster,generation,0,0,V::seal};slots_.clear();
        slots_.emplace(1,Slot{});for(auto id:guests)slots_.emplace(id,Slot{});
        since_=now;phase_=Phase::sealing;emit(V::seal);return true;
    }
    void tick(const Ids& guests,std::uint64_t now){
        if(phase_==Phase::idle||phase_==Phase::recovery)return;
        // Exact set, not just a count or a wire fingerprint.
        if(roster_id(guests)!=key_.roster||guests.size()+1!=slots_.size()||
            std::any_of(guests.begin(),guests.end(),[&](auto id){return !slots_.count(id);})){cancel(false);return;}
        expire(now);
        if(phase_==Phase::countdown&&now>=since_&&now-since_>=3000){
            phase_=Phase::preparing;since_=now;emit(V::prepare);
        }
    }
    bool receive(std::uint64_t member,const RescueFrame& f,std::uint64_t now){
        expire(now);
        auto it=slots_.find(member);
        if(phase_==Phase::idle||phase_==Phase::recovery||it==slots_.end()||!rescue_key(key_,f)||
            f.episode!=key_.episode||!rescue_valid(false,f,false))return false;
        auto& slot=it->second;
        if(f.verb==V::missing){since_=now;cancel();return true;}
        if(f.verb==V::death){
            if(phase_!=Phase::armed||slot.fingerprint!=f.fingerprint||key_.episode==UINT32_MAX)return false;
            ++key_.episode;phase_=Phase::countdown;since_=now;emit(V::countdown);return true;
        }
        if(!(phase_==Phase::sealing&&f.verb==V::sealed)&&!(phase_==Phase::preparing&&f.verb==V::ready)&&
            !(phase_==Phase::committing&&f.verb==V::loaded))return false;
        if(slot.ack)return false;
        if(phase_==Phase::sealing && !key_.source_generation)slot.fingerprint=f.fingerprint;
        else if(slot.fingerprint!=f.fingerprint){cancel();return false;}
        slot.ack=true;
        if(std::all_of(slots_.begin(),slots_.end(),[](const auto& p){return p.second.ack;})){
            since_=now;
            if(phase_==Phase::sealing){previous_slot_=0;previous_.clear();phase_=Phase::armed;emit(V::armed);}
            else if(phase_==Phase::preparing){phase_=Phase::committing;emit(V::commit);}
            else{phase_=Phase::armed;emit(V::finish);}
        }
        return true;
    }
};
// Feed only channel-zero commands from the admitted host, never from another
// guest. Preserve this across a native QuickLoad if the same ENet session lives;
// a new connection starts unbound and may not continue another generation.
class Guest {
    using V=RescueVerb;
    RescueFrame cur_{},previous_{};
    bool closed_=true,recovery_=false,death_sent_=false;
public:
    const RescueFrame& current() const noexcept{return cur_;}
    bool recovery() const noexcept{return recovery_;}
    bool receive(const RescueFrame& f){
        if(recovery_||!rescue_valid(true,f))return false;
        if(f.verb==V::seal){
            if(cur_.session && (f.session!=cur_.session||f.generation<=cur_.generation||
               (!closed_&&cur_.verb!=V::armed&&cur_.verb!=V::finish)))return false;
            previous_=(!closed_&&(cur_.verb==V::armed||cur_.verb==V::finish))?cur_:RescueFrame{};
            cur_=f;closed_=false;death_sent_=false;return true;
        }
        if(f.verb==V::rebind){
            // B may have failed before this peer even started sealing. The
            // still-armed A can answer the same fresh, exact recheck.
            const auto prior=(cur_.generation==f.generation && !cur_.source_generation)?previous_:
                ((!closed_ && (cur_.verb==V::armed||cur_.verb==V::finish) && f.generation>cur_.generation)?cur_:RescueFrame{});
            if(!prior.session || prior.session!=f.session || prior.level!=f.level || prior.roster!=f.roster ||
                slot_generation(prior)!=f.source_generation || prior.fingerprint!=f.fingerprint)return false;
            cur_=f;previous_={};closed_=false;death_sent_=false;return true;
        }
        if(!rescue_key(cur_,f))return false;
        if(closed_){
            if(f.verb==V::abort&&f.recovery&&f.episode==cur_.episode){recovery_=true;cur_=f;return true;}
            return false;
        }
        if(f.verb==V::abort){
            if(f.episode!=cur_.episode && !((cur_.verb==V::armed||cur_.verb==V::finish)&&cur_.episode!=UINT32_MAX&&f.episode==cur_.episode+1))return false;
            previous_={};recovery_=f.recovery||cur_.verb==V::commit||cur_.verb==V::loaded;closed_=true;cur_=f;return true;
        }
        if(f.fingerprint!=cur_.fingerprint)return false;
        if(f.verb==V::countdown){
            if((cur_.verb!=V::armed&&cur_.verb!=V::finish)||cur_.episode==UINT32_MAX||f.episode!=cur_.episode+1)return false;
        }else if(f.episode!=cur_.episode||!((f.verb==V::armed&&cur_.verb==V::sealed)||
            (f.verb==V::prepare&&cur_.verb==V::countdown)||(f.verb==V::commit&&cur_.verb==V::ready)||
            (f.verb==V::finish&&cur_.verb==V::loaded)))return false;
        cur_=f;if(f.verb==V::armed)previous_={};death_sent_=false;return true;
    }
    std::optional<RescueFrame> reply(V verb,std::uint64_t fingerprint){
        if(closed_)return {};
        auto f=cur_;f.verb=verb;f.fingerprint=fingerprint;
        if(!rescue_valid(false,f,false))return {};
        if(verb==V::missing){closed_=true;recovery_=cur_.verb==V::commit||cur_.verb==V::loaded;return f;}
        if(verb==V::death){
            if(death_sent_||(cur_.verb!=V::armed&&cur_.verb!=V::finish)||f.fingerprint!=cur_.fingerprint)return {};
            death_sent_=true;return f;
        }
        if(!((cur_.verb==V::seal||cur_.verb==V::rebind)&&verb==V::sealed) && !(cur_.verb==V::prepare&&verb==V::ready) &&
           !(cur_.verb==V::commit&&verb==V::loaded))return {};
        if((verb!=V::sealed||cur_.verb==V::rebind) && f.fingerprint!=cur_.fingerprint)return {};
        cur_=f;return f;
    }
};
}
