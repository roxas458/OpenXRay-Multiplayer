#pragma once
#include "oxrmp/local_lifetime.hpp"
#include <array>
#include <atomic>
#include <cstdint>

namespace oxrmp::managed_clock_change {
// This is an interlock for an observed stock time discontinuity, NOT a sleep
// implementation. The protected guest's bounded condition tick cannot replay
// the original story sleep/script effects. Do not silently bless that world.
// Watch/record/reset run on the stock owner thread only; write preflight may
// read the latch independently. Weak marks cannot prolong a native role.
class Fence final {
    struct Watch {const void* scene{};const void* server{};lifetime::Mark role;};
    std::array<Watch,8> watches_{}; // host + at most seven private guest slots
    std::atomic<bool> blocked_{false};
public:
    bool blocked()const noexcept{return blocked_.load(std::memory_order_acquire);}
    bool watch(const void* scene,const void* server,const lifetime::Mark& role)noexcept{
        if(!scene||!server||!role.alive()||blocked())return false;
        Watch* free=nullptr;
        for(auto& row:watches_){
            if(row.role.same(role))return row.scene==scene&&row.server==server;
            if(!row.role.alive()&&!free)free=&row;
        }
        if(!free)return false;
        *free={scene,server,role};return true;
    }
    bool stock_changed(const void* scene,const void* server,std::uint32_t environment_seconds,
        std::uint32_t stock_ms,std::uint64_t before,std::uint64_t after)noexcept{
        // Both actual stock mutation calls already returned. Reject a true
        // zero-duration stock invocation; ordinary Device time progression
        // around it is not an explicit script jump. A nonzero environment
        // request with wrapped stock_ms or a non-monotone/unexpected actual
        // clock still needs recovery, not an inferred successful sleep.
        if(!scene||!server||(!environment_seconds&&!stock_ms)||blocked())return false;
        // Preserve the existing safe bounded physiology path for a proven
        // forward jump no larger than one native tick. Stock Lua arguments
        // normally have minute granularity; small wrapped/ambiguous results
        // or a rewind must not be mistaken for that ordinary progression.
        if(environment_seconds<=5&&stock_ms==environment_seconds*1000u&&
           after>=before&&after-before>=stock_ms&&after-before<=5000)return false;
        for(const auto& row:watches_)if(row.role.alive()&&row.scene==scene&&row.server==server){
            blocked_.store(true,std::memory_order_release);return true;
        }
        return false;
    }
    // Only the existing successful stock world-load/new-game completion
    // boundary may call this. Transport/role retirement is not recovery.
    void reset()noexcept{watches_={};blocked_.store(false,std::memory_order_release);}
};
inline Fence& fence()noexcept{static Fence state;return state;}
inline bool watch(const void* scene,const void* server,const lifetime::Mark& role)noexcept{return fence().watch(scene,server,role);}
inline bool record_stock_change(const void* scene,const void* server,std::uint32_t environment_seconds,
    std::uint32_t stock_ms,std::uint64_t before,std::uint64_t after)noexcept{
    return fence().stock_changed(scene,server,environment_seconds,stock_ms,before,after);
}
inline bool checkpoint_blocked()noexcept{return fence().blocked();}
inline void reset_stock_world()noexcept{fence().reset();}
inline bool current_step(std::uint64_t consumed_step,std::uint64_t consumed_game,
    std::uint64_t step,std::uint64_t game)noexcept{
    return step==consumed_step&&game>=consumed_game&&game-consumed_game<=5000;
}
}
