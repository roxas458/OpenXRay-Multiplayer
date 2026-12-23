#pragma once
#include "oxrmp/journal.hpp"
#include "oxrmp/personal_profile.hpp"
#include <map>
#include <optional>

// Owner-thread transaction prototype for ONE authored delivery quest per host.
// Neither an engine inventory mirror, generic Lua invocation API, nor a packet handler.
// A joint state is authoritative only inside this detached domain; a real native
// campaign must not import a guest's backpack or reuse this as an install receipt.
namespace oxrmp::party_quest {
using Guid=personal::Guid;
// Native item debit/reward cannot be committed together with this snapshot yet.
inline constexpr bool native_executor_available() noexcept{return false;}
struct Scope{Guid campaign{};std::uint64_t session{},level{};std::uint32_t epoch{};};
inline bool operator==(const Scope& a,const Scope& b){return std::tie(a.campaign,a.session,a.level,a.epoch)==std::tie(b.campaign,b.session,b.level,b.epoch);}
enum class Action{take,turn_in};
enum class Result{committed,denied,stale,missing_item,full,unavailable,busy};
struct Rule{JournalKey key;std::uint32_t story;std::uint64_t section;std::string title,description;};
struct Request{Scope scope;std::uint32_t revision;std::uint64_t npc_token,sequence;Action action;};
// Produced synchronously by the native validator. No client-supplied actor,
// NPC handle, inventory rows or reward can be passed in a Request.
struct Contact{Scope scope;Guid member;std::uint64_t peer,token;std::uint16_t actor,npc;std::uint32_t story;std::uint64_t section;unsigned eligible_medkits;};
inline unsigned count(const personal::State& s,personal::Kind k){unsigned n=0;for(const auto& row:s.items)if(row.kind==k)n+=row.count;return n;}
class Host final{
    using Kind=personal::Kind;
    struct Member{personal::Record r;};
    struct Frame{std::uint32_t revision=1;std::map<Guid,Member> roster;std::optional<Guid> taken,reward;};
    Profile profile_;Scope scope_;Rule rule_;bool usable_,busy_=false;
    std::shared_ptr<const unsigned char> instance_=std::make_shared<const unsigned char>(0);
    std::shared_ptr<const Frame> frame_=std::make_shared<const Frame>();
    // Bound attempts, not gameplay state. A refusal must not become payment later.
    // Key by durable member, not the current socket. Maximum eight entries.
    std::map<Guid,std::uint64_t> consumed_;
    bool bound(const personal::Binding& b)const{return usable_&&b.campaign()==scope_.campaign&&b.manifest()==profile_.manifest;}
    bool writable()const{return usable_&&frame_->revision!=UINT32_MAX;}
    bool publish(std::shared_ptr<Frame> next){++next->revision;frame_=std::move(next);return true;}
    static Result exchange(personal::State& s){
        auto med=std::find_if(s.items.begin(),s.items.end(),[](const auto& i){return i.kind==Kind::medkit;});
        if(med==s.items.end())return Result::missing_item;
        if(--med->count==0)s.items.erase(med);
        auto grant=std::find_if(s.items.begin(),s.items.end(),[](const auto& i){return i.kind==Kind::antirad&&i.count<1024;});
        if(grant!=s.items.end())++grant->count;
        else{
            if(s.items.size()>=personal::capacity)return Result::full;
            std::uint16_t free=1;auto at=s.items.begin();
            while(at!=s.items.end()&&at->id==free){++at;++free;} // at most 64 items
            s.items.insert(at,{free,Kind::antirad,1,1000,0});
        }
        return personal::valid(s)?Result::committed:Result::unavailable;
    }
public:
    class Checkpoint final {
        friend class Host;std::weak_ptr<const unsigned char> owner_;std::shared_ptr<const Frame> state_;Scope scope_;
        Checkpoint(const Host& h):owner_(h.instance_),state_(h.frame_),scope_(h.scope_){}
    };
    Host(const Profile& p,Scope scope,Rule rule):profile_(p),scope_(scope),rule_(std::move(rule)),usable_(
        party_profile::is_campaign(p)&&scope.campaign!=Guid{}&&scope.session&&scope.level&&scope.level==campaign_level_id(p.adapter)&&(scope.epoch&1u)&&
        rule_.key.task&&rule_.story!=UINT32_MAX&&rule_.section&&!rule_.title.empty()&&
        valid_journal_row({rule_.key,0,QuestPhase::active,false,rule_.title,rule_.description})){}
    Host(const Host&)=delete;Host& operator=(const Host&)=delete;
    Scope scope()const noexcept{return scope_;}
    std::uint32_t revision()const noexcept{return frame_->revision;}
    std::optional<Guid> reward_owner()const{return frame_->reward;}
    std::optional<Guid> accepted_by()const{return frame_->taken;}
    std::optional<personal::Record> state_for(const personal::Binding& b)const{
        auto i=frame_->roster.find(b.player());return bound(b)&&i!=frame_->roster.end()?std::optional<personal::Record>{i->second.r}:std::nullopt;
    }
    // Local host seeding only. An absent profile is NOT a reason to grant a starter kit.
    bool enroll(const personal::Binding& b,const personal::Record& r){
        if(busy_||!bound(b)||!writable()||!r.revision||!personal::valid(r.state)||frame_->roster.size()>=8||frame_->roster.count(b.player()))return false;
        auto next=std::make_shared<Frame>(*frame_);next->roster.emplace(b.player(),Member{r});return publish(std::move(next));
    }
    // Local host-authorized external edit with CAS; never reachable from a guest.
    bool replace_inventory(const personal::Binding& b,std::uint32_t expected,const personal::State& state){
        const auto i=frame_->roster.find(b.player());
        if(busy_||!bound(b)||!writable()||!expected||expected==UINT32_MAX||i==frame_->roster.end()||i->second.r.revision!=expected||
           !personal::valid(state)||state==i->second.r.state)return false;
        auto next=std::make_shared<Frame>(*frame_);next->roster.at(b.player()).r={expected+1,state};return publish(std::move(next));
    }
    // Return this floor only to the independently authenticated member. The last
    // processed intent survives replacement of that member's connection in this epoch.
    std::uint64_t next_sequence(const personal::Binding& member)const{
        if(!bound(member)||!frame_->roster.count(member.player()))return 0;
        const auto i=consumed_.find(member.player());
        if(i==consumed_.end())return 1;
        return i->second==UINT64_MAX?0:i->second+1;
    }
    template<class Identify,class Inspect>
    Result apply(const personal::Binding& bound_member,std::uint64_t actual_peer,const Request& intent,Identify&& identify,Inspect&& inspect){
        if(busy_)return Result::busy;
        if(!writable()||!bound(bound_member))return Result::unavailable;
        if(!(intent.scope==scope_))return Result::stale;
        const auto i=frame_->roster.find(bound_member.player());
        if(!actual_peer||!intent.sequence||i==frame_->roster.end())return Result::denied;
        struct Guard{bool& flag;~Guard(){flag=false;}}guard{busy_};busy_=true;
        // A failed actor/NPC distance or inventory proof is not a failed player
        // identity proof. Only the authenticated member can consume their nonce.
        if(!identify(bound_member,actual_peer,scope_))return Result::denied;
        if(intent.sequence!=next_sequence(bound_member))return Result::denied;
        consumed_[bound_member.player()]=intent.sequence;
        if(intent.revision!=revision())return Result::stale;
        if(!intent.npc_token||(intent.action!=Action::take&&intent.action!=Action::turn_in))return Result::denied;
        if(frame_->reward||(intent.action==Action::take)==bool(frame_->taken))return Result::stale;
        const auto proof=inspect(intent,rule_); // Resolve actual registry/interaction NOW. Never cache for next tick.
        if(!proof||!(proof->scope==scope_)||proof->member!=bound_member.player()||proof->peer!=actual_peer||
           proof->token!=intent.npc_token||proof->actor==UINT16_MAX||proof->npc==UINT16_MAX||proof->actor==proof->npc||
           proof->story!=rule_.story||proof->section!=rule_.section)return Result::denied;
        auto next=std::make_shared<Frame>(*frame_);auto& member=next->roster.at(bound_member.player());
        if(!member.r.state.health)return Result::denied;
        if(intent.action==Action::take)next->taken=bound_member.player();
        else{
            const auto modeled=count(member.r.state,Kind::medkit);
            if(!proof->eligible_medkits||!modeled)return Result::missing_item;
            if(proof->eligible_medkits!=modeled)return Result::denied; // divergent actor and member inventory
            if(member.r.revision==UINT32_MAX)return Result::unavailable;
            const auto outcome=exchange(member.r.state);if(outcome!=Result::committed)return outcome;
            ++member.r.revision;next->reward=bound_member.player();
        }
        publish(std::move(next));return Result::committed;
    }
    JournalPtr journal()const{
        auto book=std::make_shared<JournalBook>();book->revision=revision();book->epoch=scope_.epoch;
        if(frame_->taken)book->rows.push_back({rule_.key,0,frame_->reward?QuestPhase::completed:QuestPhase::active,false,rule_.title,rule_.description});
        return book;
    }
    // Compose with the already confirmed native journal, not a local guest task. A
    // partial, differently scoped or colliding book can never erase/replace a stock row.
    std::optional<JournalBook> project(const JournalPtr& native,std::uint64_t level)const{
        if(!usable_||!native||native->epoch!=scope_.epoch||!native->revision||native->omitted||
           level!=scope_.level||!valid_journal(*native))return {};
        JournalBook merged=*native;merged.revision=merged.epoch=0;
        const auto side=journal();
        if(!side->rows.empty()){
            if(merged.rows.size()>=journal_rows_max)return {};
            if(std::any_of(merged.rows.begin(),merged.rows.end(),[&](const auto& r){return r.key==rule_.key;}))return {};
            merged.rows.push_back(side->rows.front());
        }
        // Unversioned complete book is suitable for the existing host JournalStore
        // to version/publish atomically. No production publisher is enabled here.
        return merged;
    }
    Checkpoint checkpoint()const{return Checkpoint(*this);}
    // Owner-thread call AFTER a verified real rollback (or the fixture's equivalent).
    // New epoch invalidates ALL queued old intents including a previously unprocessed one.
    // The party task AND every member's payment/reward roll back as one prior frame.
    bool restore(const Checkpoint& cp,std::uint32_t new_epoch){
        if(busy_||!usable_||!cp.state_||cp.owner_.lock()!=instance_||!(new_epoch&1u)||new_epoch<=scope_.epoch||
           cp.scope_.session!=scope_.session||cp.scope_.campaign!=scope_.campaign||cp.scope_.level!=scope_.level||
           cp.scope_.epoch>scope_.epoch)return false;
        scope_.epoch=new_epoch;frame_=cp.state_;consumed_.clear();return true;
    }
};
}
