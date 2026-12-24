#pragma once
#include "oxrmp/checkpoint_wire.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <chrono>
namespace oxrmp::checkpoint {
enum class Phase { idle, saving, preparing, committing };
struct Host {
    Phase phase=Phase::idle;
    SyncFrame frame{}; std::map<std::uint64_t,SyncVerb> peers;
    bool begin(SyncFrame f,const std::vector<std::uint64_t>& ready) {
        if(phase!=Phase::idle||!sync_valid(true,1,f)||(f.verb!=SyncVerb::save&&f.verb!=SyncVerb::prepare)||ready.empty()||ready.size()>7)return false;
        std::map<std::uint64_t,SyncVerb> slots;
        for(auto id:ready)if(id<=1 || !slots.emplace(id,f.verb).second)return false;
        peers=std::move(slots); frame=f;phase=f.target?Phase::preparing:Phase::saving;return true;
    }
    bool receive(std::uint64_t peer,const SyncFrame& f) {
        auto i=peers.find(peer);
        if(phase==Phase::idle||i==peers.end()||!sync_same(frame,f)||!sync_valid(false,peer,f))return false;
        if(i->second==SyncVerb::failed||i->second==SyncVerb::saved||i->second==SyncVerb::departing)return false;
        if(f.verb!=SyncVerb::failed && !((phase==Phase::saving&&f.verb==SyncVerb::saved)||
           (phase==Phase::preparing&&f.verb==SyncVerb::ready)||(phase==Phase::committing&&f.verb==SyncVerb::departing)))return false;
        if(i->second==f.verb)return false;
        i->second=f.verb;return true;
    }
    unsigned count(SyncVerb v) const {return static_cast<unsigned>(std::count_if(peers.begin(),peers.end(),[v](const auto& p){return p.second==v;}));}
    bool agreed_roster(const std::vector<std::uint64_t>& live) const {
        if(phase!=Phase::preparing || peers.empty() || live.size()!=peers.size() ||
           count(SyncVerb::ready)!=peers.size()) return false;
        const std::set<std::uint64_t> unique(live.begin(),live.end());
        return unique.size()==peers.size() && std::all_of(unique.begin(),unique.end(),
            [this](std::uint64_t id){return peers.count(id)!=0;});
    }
    bool commit() {
        if(phase!=Phase::preparing||count(SyncVerb::ready)!=peers.size())return false;
        frame.verb=SyncVerb::commit;phase=Phase::committing;return true;
    }
};
struct Guest {
    SyncFrame last{};bool closed=false;
    enum class Action { ignore, save, prepare, commit, cancel, release };
    Action receive(const SyncFrame& f) {
        if(!sync_valid(true,1,f)||(last.nonce&&f.nonce!=last.nonce))return Action::ignore;
        // A committed route cannot be displaced by a later command or cancellation.
        if(!closed&&(last.verb==SyncVerb::commit||last.verb==SyncVerb::departing)){
            if(last.verb==SyncVerb::departing&&f.verb==SyncVerb::recorded&&sync_same(last,f)){closed=true;return Action::release;}
            return Action::ignore;
        }
        if(f.tx>last.tx && (f.verb==SyncVerb::save||f.verb==SyncVerb::prepare)){
            last=f;closed=false;return f.target?Action::prepare:Action::save;
        }
        if(closed||!sync_same(f,last))return Action::ignore;
        if(f.verb==SyncVerb::cancel) {closed=true;return Action::cancel;}
        if(f.verb==SyncVerb::commit&&last.verb==SyncVerb::ready){last.verb=f.verb;return Action::commit;}
        return Action::ignore;
    }
    bool acknowledge(SyncVerb verb) {
        if(closed||!last.tx)return false;
        if(verb==SyncVerb::failed||
          (last.verb==SyncVerb::prepare&&verb==SyncVerb::ready)||
          (last.verb==SyncVerb::save&&verb==SyncVerb::saved)||
          (last.verb==SyncVerb::commit&&verb==SyncVerb::departing)){
            last.verb=verb;closed=verb!=SyncVerb::ready&&verb!=SyncVerb::departing;return true;
        }
        return false;
    }
};

// The pinned stock ALife callback can edit a route. Evaluate this guard at
// both native boundaries; packet bytes are checked independently by the adapter.
inline bool may_stage(bool bound, bool same_epoch, bool is_host, bool frozen, bool unaccompanied,
    bool replaying, const Host& host, const Guest& guest, const std::vector<std::uint64_t>& live) {
    if(!bound || !same_epoch)return false;
    if(unaccompanied)return is_host && frozen && replaying && live.empty();
    if(!replaying)return false;
    return is_host ? frozen && host.agreed_roster(live)
        : !guest.closed && guest.last.verb==SyncVerb::commit;
}

// Armed only AFTER successful native verification of this instance's immutable
// arrival save. One native reconnect per committed local departure, even if a
// peer drops every last acknowledgement. Never equate timeout with receipt.
struct Departure {
    using Clock=std::chrono::steady_clock;
    bool active=false,host=false,held=false,receipt=false;
    SyncFrame frame{}; Clock::time_point deadline{};
    void stage(bool is_host,const SyncFrame& f,Clock::time_point now) {
        frame=f;active=true;host=is_host;held=false;receipt=false;
        deadline=now+std::chrono::seconds(is_host?15:8);
    }
    bool hold(){if(!active)return false;held=true;return true;}
    bool confirm(const SyncFrame& f) {
        if(!active||host||f.verb!=SyncVerb::recorded||!sync_same(frame,f))return false;
        receipt=true;return true;
    }
    bool take(bool same_session,bool host_waiters,Clock::time_point now) {
        if(!active||!held)return false;
        if(same_session&&now<deadline&&(host?host_waiters:!receipt))return false;
        active=false;held=false;return true;
    }
};
}
