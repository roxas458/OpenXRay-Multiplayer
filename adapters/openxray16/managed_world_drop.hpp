#pragma once
#include "oxrmp/local_lifetime.hpp"
#include "oxrmp/personal_profile.hpp"
#include <chrono>
#include <array>
#include <mutex>
#include <optional>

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
