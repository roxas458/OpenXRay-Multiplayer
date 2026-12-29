#pragma once
#include "oxrmp/snapshot_slot.hpp"
#include "managed_scripted_emission.hpp"
#include "xrCore/_vector3d.h"
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <utility>
#include <optional>
#include <cstdint>

namespace oxrmp::managed_alife_proximity {
// Immutable actual native foot positions, not packet wishes. A scheduler
// worker borrows one snapshot for the original stock switch traversal;
// it cannot call the multiplayer runtime, inspect guest objects or obtain
// authority over the stock A-Life graph.
using Clock=std::chrono::steady_clock;
inline constexpr std::size_t capacity=3;
struct Scope {
    std::uintptr_t simulator{},actor{};std::uint64_t load{};std::uint32_t level{};
    bool valid()const noexcept{return simulator&&actor&&load;}
    bool operator==(const Scope& b)const noexcept{return simulator==b.simulator&&actor==b.actor&&load==b.load&&level==b.level;}
};
struct Frame {
    Scope scope;std::uint64_t era{};Clock::time_point at{};std::array<Fvector,capacity> positions{};std::size_t count{};
    // Exact original script-factory type proofs from the owner thread.
    // The ALife worker must not actualize the Lua-backed object factory.
    std::uint64_t world_classes{};
    bool retail_artifact_keep{};
    bool fresh(const Scope& s,Clock::time_point now)const noexcept{
        return scope.valid()&&scope==s&&count&&count<=positions.size()&&now>=at&&now-at<std::chrono::milliseconds(250);
    }
};
inline SnapshotSlot<Frame>& publication(){static SnapshotSlot<Frame> slot;return slot;}
// Retain the same immutable object on the publishing game thread for the
// native AI scheduler. Solo play / unrelated worker threads do not lock or
// consult the server, and a cross-thread clear still revokes the era.
inline thread_local std::shared_ptr<const Frame> owner_view;
inline thread_local bool owner_published{};
inline std::atomic<std::uint64_t>& era(){static std::atomic<std::uint64_t> value{1};return value;}
inline void clear()noexcept{
    // Explicit loss invalidates even a worker pass that already holds the
    // old immutable publication. Ordinary valid frames do not change era.
    auto old=era().load(std::memory_order_relaxed);
    while(old!=UINT64_MAX&&!era().compare_exchange_weak(old,old+1,std::memory_order_release,std::memory_order_relaxed)){}
    owner_view.reset();
    try{publication().store({});}catch(...){}
}
struct OwnerFrame final{
    bool prior=owner_published;
    OwnerFrame()noexcept{owner_published=false;}
    ~OwnerFrame(){if(!owner_published)clear();owner_published=prior;}
};
inline void publish(Frame frame)noexcept{
    try{
        frame.era=era().load(std::memory_order_acquire);
        if(frame.era==UINT64_MAX||!frame.fresh(frame.scope,Clock::now()))return;
        for(std::size_t i=0;i<frame.count;++i)if(!_valid(frame.positions[i]))return;
        auto image=std::make_shared<const Frame>(std::move(frame));
        publication().store(image);owner_view=std::move(image);owner_published=true;
    }catch(...){}
}
inline thread_local const Frame* active{};
class Pass final{
    const Frame* prior_=active;
    std::shared_ptr<const Frame> held_;
public:
    explicit Pass(const Scope& scope)noexcept{
        active=nullptr;
        try{
            auto current=publication().load();
            if(current&&current->fresh(scope,Clock::now())){held_=std::move(current);active=held_.get();}
        }catch(...){}
    }
    Pass(const Pass&)=delete;Pass& operator=(const Pass&)=delete;
    ~Pass(){active=prior_;}
};
inline bool current(const Scope& scope)noexcept{
    return active&&active->era!=UINT64_MAX&&active->era==era().load(std::memory_order_acquire)&&active->fresh(scope,Clock::now());
}
// Exact stock squared distance, only for a complete current native cohort.
inline std::optional<float> nearest_distance2(const Scope& scope,const Fvector& object)noexcept{
    if(!current(scope)||!_valid(object))return {};
    std::optional<float> nearest;
    for(std::size_t n=0;n<active->count;++n){const auto d=active->positions[n].distance_to_sqr(object);
        if(!std::isfinite(d)||d<0.f)return {};
        if(!nearest||d<*nearest)nearest=d;
    }
    return current(scope)?nearest:std::nullopt;
}
inline bool distance(const Scope& scope,const Fvector& object,float limit)noexcept{
    if(!current(scope)||!_valid(object)||!std::isfinite(limit)||limit<0.f)return false;
    for(std::size_t n=0;n<active->count;++n)
        if(active->positions[n].distance_to(object)<=limit)return true;
    return false;
}
}
