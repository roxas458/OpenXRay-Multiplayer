#pragma once
#include "stock_quest_witness.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <chrono>
#include <deque>
#include <set>

class CGameTask;
class CGameTaskManager;
namespace oxrmp::stock_task_grant {
// Value-only, process-local verification. This type cannot create a task,
// give a flag/reward, invoke a script, or provide a network permission.
struct Scope{
    stock_quest::Context story;
    const void* manager{};
    std::uint64_t scene{},load{};
    bool valid()const noexcept{return story.valid()&&manager&&scene;}
    bool operator==(const Scope& b)const noexcept{return story==b.story&&manager==b.manager&&scene==b.scene&&load==b.load;}
};
inline bool key_ok(std::string_view s)noexcept{
    if(s.empty()||s.size()>128)return false;
    for(char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c==':'))return false;
    return true;
}
struct Root{
    std::string id;
    const void* native{};
    std::uint64_t received{};
    QuestPhase phase{};
    bool operator==(const Root& b)const noexcept{return id==b.id&&native==b.native&&received==b.received&&phase==b.phase;}
};
struct Snapshot{
    Scope scope;
    std::vector<Root> roots;
    bool valid()const{
        if(!scope.valid()||roots.size()>65535)return false;
        std::set<const void*> nodes;
        for(const auto& row:roots)if(!key_ok(row.id)||!row.native||!nodes.insert(row.native).second||
            (row.phase!=QuestPhase::active&&row.phase!=QuestPhase::completed&&row.phase!=QuestPhase::failed))return false;
        return true;
    }
};
struct Proof{Scope scope;Root root;};
class Pass{
    Snapshot before_;
    const void* target_{};
    std::string id_;
    bool attempted_{};
public:
    Pass(Snapshot before,const void* target,std::string id):before_(std::move(before)),target_(target),id_(std::move(id)){}
    Pass(const Pass&)=delete;Pass& operator=(const Pass&)=delete;Pass(Pass&&)=default;
    const Scope& scope()const noexcept{return before_.scope;}
    const void* target()const noexcept{return target_;}
    const std::string& id()const noexcept{return id_;}
    bool valid()const{
        if(!before_.valid()||!target_||!key_ok(id_))return false;
        for(const auto& root:before_.roots)
            if(root.native==target_||(root.id==id_&&root.phase==QuestPhase::active))return false;
        return true;
    }
    std::optional<Proof> finish(const Snapshot& after){
        if(attempted_)return {};
        attempted_=true;
        if(!valid()||!after.valid()||!(before_.scope==after.scope)||after.roots.size()!=before_.roots.size()+1)return {};
        std::map<const void*,const Root*> actual;
        for(const auto& row:after.roots)actual.emplace(row.native,&row);
        for(const auto& old:before_.roots){
            auto found=actual.find(old.native);
            if(found==actual.end()||!(*found->second==old))return {};
            actual.erase(found);
        }
        if(actual.size()!=1)return {};
        const auto& candidate=*actual.begin()->second;
        if(candidate.native==target_&&candidate.id==id_&&candidate.phase==QuestPhase::active)
            return Proof{after.scope,candidate};
        return {};
    }
};
// Each subscriber can obtain a cursor before its independently validated
// host dialogue. Match an expected concrete task after the actual LTX effect
// executed. Equal old task IDs in history aren't a new acceptance. A generic
// "some quest was added" result must never authorize an unattributed reward.
using Clock=std::chrono::steady_clock;
struct Cursor{Scope scope;std::uint64_t serial{};};
class Ledger{
    struct Receipt{Proof proof;std::uint64_t serial;Clock::time_point at;};
    Scope scope_{};
    std::uint64_t serial_{};
    std::deque<Receipt> pending_;
    static constexpr auto ttl=std::chrono::seconds(30);
    void refresh(const Scope& scope,Clock::time_point now){
        if(!(scope_==scope)){scope_=scope;pending_.clear();}
        while(!pending_.empty()&&(now<pending_.front().at||now-pending_.front().at>=ttl))pending_.pop_front();
    }
public:
    Cursor cursor(const Scope& scope,Clock::time_point now){refresh(scope,now);return {scope,serial_};}
    bool publish(Proof proof,Clock::time_point now){
        if(!proof.scope.valid()||!key_ok(proof.root.id)||!proof.root.native||proof.root.phase!=QuestPhase::active||serial_==UINT64_MAX)return false;
        refresh(proof.scope,now);
        for(const auto& row:pending_)if(row.proof.root.native==proof.root.native)return false;
        if(pending_.size()>=128)pending_.pop_front(); // bounded diagnostics; never create a new receipt from an omission
        pending_.push_back({std::move(proof),++serial_,now});return true;
    }
    template<class Verify>
    std::optional<Proof> consume(const Cursor& cursor,const Snapshot& current,std::string_view expected,Clock::time_point now,Verify&& verify){
        if(!cursor.scope.valid()||!current.valid()||!(current.scope==cursor.scope)||!key_ok(expected))return {};
        refresh(current.scope,now);
        auto one=pending_.end();
        for(auto it=pending_.begin();it!=pending_.end();++it)if(it->serial>cursor.serial&&it->proof.root.id==expected){
            if(one!=pending_.end())return {};one=it;
        }
        if(one==pending_.end())return {};
        const auto& root=one->proof.root;
        if(std::count(current.roots.begin(),current.roots.end(),root)!=1||!verify(root))return {};
        auto result=std::move(one->proof);pending_.erase(one);return result;
    }
    // Exact native root version for one original action-list receipt. Equal
    // old task IDs in the cursor interval are not interchangeable editions.
    template<class Verify>
    std::optional<Proof> consume_exact(const Cursor& cursor,const Snapshot& current,const Root& expected,Clock::time_point now,Verify&& verify){
        if(!cursor.scope.valid()||!current.valid()||!(current.scope==cursor.scope)||!key_ok(expected.id)||!expected.native)return {};
        refresh(current.scope,now);
        auto one=pending_.end();
        for(auto it=pending_.begin();it!=pending_.end();++it)if(it->serial>cursor.serial&&it->proof.root==expected){
            if(one!=pending_.end())return {};one=it;
        }
        if(one==pending_.end()||std::count(current.roots.begin(),current.roots.end(),expected)!=1||!verify(expected))return {};
        auto result=std::move(one->proof);pending_.erase(one);return result;
    }

};
// Called only by the actual stock CGameTaskManager::GiveGameTaskToActor
// body. Native game owner, installed source and call stack are checked by
// the implementation. No Lua/network APIs are exported here.
std::optional<Pass> begin(CGameTaskManager*,CGameTask*,std::uint32_t,bool,std::uint32_t)noexcept;
void finish(std::optional<Pass>&,CGameTaskManager*,CGameTask*)noexcept;
std::optional<Cursor> current_cursor()noexcept;
std::optional<Proof> consume(const Cursor&,std::string_view expected)noexcept;
// Authority is retained only inside the host; weak marks never prolong a
// disconnected actor or rebind a returned guest to an earlier claim.
struct GuestClaim {
    stock_quest::Context story; party_profile::Guid member{};std::uint64_t peer{};
    lifetime::Mark lease,actor,scene,owner;
    bool live()const noexcept{return story.valid()&&peer&&(member[0]||member[1])&&lease.alive()&&actor.alive()&&scene.alive()&&owner.alive();}
};
void arm_guest_flag(GuestClaim,std::string_view,std::uint64_t)noexcept;
// Exact Gate-retained native removal. Never create an info flag or task.
void arm_guest_removal(GuestClaim,std::string_view,std::uint64_t)noexcept;
void guest_receipts_tick()noexcept;

// Called around the *existing* root objective UpdateState/SetTaskState.
// A nonzero cookie is local and can only attest an actual canonical
// completion; it cannot set a game task state or authorize a new reward.
std::uint64_t completion_begin(CGameTaskManager*,CGameTask*,std::uint32_t)noexcept;
void completion_finish(std::uint64_t,CGameTaskManager*,bool)noexcept;

}
