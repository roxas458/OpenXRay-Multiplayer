#pragma once
#include "oxrmp/local_lifetime.hpp"
#include "oxrmp/personal_profile.hpp"
#include <chrono>
#include <array>
#include <mutex>
#include <optional>
#include <algorithm>

namespace oxrmp::managed_supply::world_drop {
// Local owner-frame status. Pending is NOT a successful wire/world receipt.
enum class Status{denied,pending,applied,recovery};
struct Outcome{Status status=Status::denied;std::uint8_t medkits{};bool inventory_known{};};
using Clock=std::chrono::steady_clock;
struct Key{
    const void* registry{};const void* entity{};std::uint16_t id{};
    lifetime::Mark birth,bag;std::array<std::int32_t,3> origin{};
};
inline bool valid(const Key& k){return k.registry&&k.entity&&k.id&&k.id!=UINT16_MAX&&k.birth.alive()&&k.bag.alive()&&!k.birth.same(k.bag);}
inline bool cookie(const Key& a,const Key& b){return a.registry==b.registry&&a.entity==b.entity&&a.id==b.id;}
inline bool same(const Key& a,const Key& b){return valid(a)&&valid(b)&&cookie(a,b)&&
    a.birth.same(b.birth)&&a.bag.same(b.bag)&&a.origin==b.origin;}
// Receipt owns the former private unit's lifetime, NOT the CSE object: the
// stock ALife object registry becomes its sole CSE owner at adoption.
struct Promotion{Key key;personal::State after;lifetime::Owner birth;};
class Journal final {
    enum class Phase{idle,staging,awaiting,fault};
    mutable std::mutex mutex_;Phase phase_=Phase::idle;
    std::optional<Key> key_;Clock::time_point deadline_{};
public:
    bool begin(const Key& key,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::idle||!valid(key))return false;
            key_=key;deadline_=now+std::chrono::seconds(8);phase_=Phase::staging;return true;}catch(...){return false;}
    }
    bool cancel(const Key& key)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::staging||!key_||!same(*key_,key))return false;
            key_.reset();phase_=Phase::idle;return true;}catch(...){return false;}
    }
    bool adopted(const Key& key)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::staging||!key_||!same(*key_,key))return false;
            phase_=Phase::awaiting;return true;}catch(...){return false;}
    }
    bool owns_awaiting(const Key& key)const noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);return phase_==Phase::awaiting&&key_&&same(*key_,key);}catch(...){return false;}
    }
    Status pending(const Key& key,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);
            if(!key_||!cookie(*key_,key))return Status::denied;
            if(phase_==Phase::fault)return Status::recovery;
            if(phase_!=Phase::awaiting)return Status::denied;
            if(!same(*key_,key)||now>=deadline_){phase_=Phase::fault;return Status::recovery;}
            return Status::pending;
        }catch(...){return Status::recovery;}
    }
    bool visible(const Key& key,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);
            if(phase_!=Phase::awaiting||!key_||!same(*key_,key)||now>=deadline_)return false;
            key_.reset();phase_=Phase::idle;return true;
        }catch(...){return false;}
    }
    // A real native ALife unregister/removal revokes a pending exact birth,
    // before memory or server ID can be reused. Our private staging rollback
    // removes its own inserted row while Phase::staging, before adoption.
    void removing(const void* registry,std::uint16_t id)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_==Phase::awaiting&&key_&&key_->registry==registry&&key_->id==id)phase_=Phase::fault;}catch(...){}
    }
    void stock_transition(const void* registry,std::uint16_t id,const void* entity)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_==Phase::awaiting&&key_&&key_->registry==registry&&key_->id==id&&key_->entity==entity)phase_=Phase::fault;}catch(...){}
    }
    void registry_gone(const void* registry)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::idle&&key_&&key_->registry==registry)phase_=Phase::fault;}catch(...){}
    }
    void fail()noexcept{try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::idle)phase_=Phase::fault;}catch(...){}}
    bool blocked()const noexcept{try{std::lock_guard<std::mutex> l(mutex_);return phase_!=Phase::idle;}catch(...){return true;}}
    // Only actual native world shutdown/reload, never a request timeout,
    // dropped client or someone's attempt to submit a second action.
    void reset_world()noexcept{try{std::lock_guard<std::mutex> l(mutex_);key_.reset();phase_=Phase::idle;}catch(...){}}
};
inline Journal& journal(){static Journal j;return j;}
}


namespace oxrmp::managed_supply::world_pickup {
using world_drop::Clock;using world_drop::Status;
// Exact ordinary native source + private destination. No network target.
struct Key {
    const void* scene{};const void* server{};const void* registry{};
    const void* object{};const void* entity{};std::uint16_t id{};std::uint32_t graph{};
    lifetime::Mark bag;std::uint64_t serial{};
};
inline bool same(const Key& a,const Key& b)noexcept{return a.serial&&a.serial==b.serial&&a.scene==b.scene&&a.server==b.server&&
    a.registry==b.registry&&a.object==b.object&&a.entity==b.entity&&a.id==b.id&&a.graph==b.graph&&a.bag.same(b.bag);}
// The only allowed new private unit is a single pristine medkit, with
// stable existing logical stack IDs, no change to currency or health.
inline std::optional<personal::State> project(const personal::State& before){
    if(!personal::valid(before)||!before.health||before.hand||before.outfit||before.detector||!before.money)return {};
    unsigned n=0;for(const auto& item:before.items){if(item.kind<personal::Kind::medkit||item.kind>personal::Kind::tin)return {};n+=item.count;}
    if(n>=personal::capacity)return {};
    auto next=before;
    for(auto& row:next.items)if(row.kind==personal::Kind::medkit){++row.count;return next;}
    for(std::uint16_t id=1;id<=personal::capacity;++id){
        auto at=std::lower_bound(next.items.begin(),next.items.end(),id,[](const auto& row,auto value){return row.id<value;});
        if(at==next.items.end()||at->id!=id){next.items.insert(at,{id,personal::Kind::medkit,1,1000,0});return next;}
    }return {};
}
class Journal final {
    enum class Phase{idle,requesting,waiting,ready,crediting,fault};
    mutable std::mutex m_;Phase phase_=Phase::idle;Key key_{};std::uint64_t serial_{};
    Clock::time_point deadline_{};bool registry_removed_{},local_destroyed_{};
    bool matches(const Key& k)const noexcept{return same(key_,k);}
    bool fresh(Clock::time_point t)const noexcept{return key_.bag.alive()&&t<deadline_;}
public:
    std::optional<Key> begin(Key k,lifetime::Mark placement,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle||!k.scene||!k.server||!k.registry||!k.object||!k.entity||
            !k.id||k.id==UINT16_MAX||!k.bag.alive()||!placement.alive()||k.bag.same(placement)||serial_==UINT64_MAX)return {};
            k.serial=++serial_;key_=k;deadline_=t+std::chrono::seconds(8);phase_=Phase::requesting;registry_removed_=local_destroyed_=false;return key_;}catch(...){return {};}
    }
    void removing(const void* registry,std::uint16_t id)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_==Phase::idle||key_.registry!=registry||key_.id!=id)return;
            if(phase_!=Phase::requesting||registry_removed_)phase_=Phase::fault;else registry_removed_=true;}catch(...){}
    }
    // Called at the real CGameObject::net_Destroy edge, not its request.
    void destroying(const void* scene,std::uint16_t id,const void* object)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_==Phase::idle||key_.scene!=scene||key_.id!=id)return;
            if((phase_!=Phase::requesting&&phase_!=Phase::waiting)||key_.object!=object||!registry_removed_||local_destroyed_)phase_=Phase::fault;
            else local_destroyed_=true;}catch(...){}
    }
    void parent_changing(const void* scene,std::uint16_t id)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle&&key_.scene==scene&&key_.id==id)phase_=Phase::fault;}catch(...){}
    }
    void registry_gone(const void* registry)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle&&key_.registry==registry)phase_=Phase::fault;}catch(...){}
    }
    // Direct local CLevel::Send completes stock server destroy in the same
    // call; asynchronous server absence alone is never sufficient.
    bool server_returned(const Key& k,bool absent,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k))return false;
            if(phase_!=Phase::requesting||!registry_removed_||!absent||!fresh(t)){phase_=Phase::fault;return false;}
            phase_=Phase::waiting;return true;}catch(...){return false;}
    }
    Status state(const Key& k,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k))return Status::denied;
            if(!fresh(t))phase_=Phase::fault;
            return phase_==Phase::fault?Status::recovery:Status::pending;}catch(...){return Status::recovery;}
    }
    bool complete_removal(const Key& k,bool absent,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k)||phase_!=Phase::waiting||!fresh(t)||!local_destroyed_||!absent)return false;
            phase_=Phase::ready;return true;}catch(...){return false;}
    }
    bool claim(const Key& k,const lifetime::Mark& bag,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k)||phase_!=Phase::ready||!bag.same(key_.bag)||!fresh(t))return false;
            phase_=Phase::crediting;return true;}catch(...){return false;}
    }
    bool credited(const Key& k,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k)||phase_!=Phase::crediting||!fresh(t))return false;
            key_={};phase_=Phase::idle;return true;}catch(...){return false;}
    }
    void fail()noexcept{try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle)phase_=Phase::fault;}catch(...){}}
    bool blocked()const noexcept{try{std::lock_guard<std::mutex> l(m_);return phase_!=Phase::idle;}catch(...){return true;}}
    void reset_world()noexcept{try{std::lock_guard<std::mutex> l(m_);key_={};phase_=Phase::idle;}catch(...){}}
};
inline Journal& journal(){static Journal j;return j;}
}
