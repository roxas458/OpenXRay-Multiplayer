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
    Scope scope;std::uint64_t era{},availability_generation{};Clock::time_point at{};std::array<Fvector,capacity> positions{};std::size_t count{};
    // Exact original script-factory type proofs from the owner thread.
    // The ALife worker must not actualize the Lua-backed object factory.
    std::uint64_t world_classes{};
    bool retail_artifact_keep{};
    bool fresh(const Scope& s,Clock::time_point now)const noexcept{
        return scope.valid()&&scope==s&&count&&count<=positions.size()&&now>=at&&now-at<std::chrono::milliseconds(250);
    }
};
inline SnapshotSlot<Frame>& publication(){static SnapshotSlot<Frame> slot;return slot;}
// The full cohort is mandatory for source-script/AI geometry and condition
// transactions. Availability alone is positive evidence: one independently
// verified active guest can justify keeping an actual stock row online,
// even if a different invited guest is still joining. Never expose a
// partial or stale cohort to those other consumers.
inline SnapshotSlot<Frame>& availability_publication(){static SnapshotSlot<Frame> slot;return slot;}
inline thread_local std::shared_ptr<const Frame> owner_view,availability_owner_view;
inline thread_local bool owner_published{},availability_published{};
inline std::atomic<std::uint64_t>& era(){static std::atomic<std::uint64_t> value{1};return value;}
inline std::atomic<std::uint64_t>& availability_era(){static std::atomic<std::uint64_t> value{1};return value;}
inline void revoke(std::atomic<std::uint64_t>& generation)noexcept{
    auto old=generation.load(std::memory_order_relaxed);
    while(old!=UINT64_MAX&&!generation.compare_exchange_weak(old,old+1,std::memory_order_release,std::memory_order_relaxed)){}
}
inline void clear_complete()noexcept{
    revoke(era());owner_view.reset();
    try{publication().store({});}catch(...){}
}
inline void clear_availability()noexcept{
    revoke(availability_era());availability_owner_view.reset();
    try{availability_publication().store({});}catch(...){}
}
inline void clear()noexcept{
    // All explicit world/session losses invalidate both owner and worker
    // passes even if they already borrowed the old immutable image.
    clear_complete();clear_availability();
}
struct OwnerFrame final{
    bool prior=owner_published,availability_prior=availability_published;
    OwnerFrame()noexcept{owner_published=false;availability_published=false;}
    ~OwnerFrame(){if(!owner_published)clear_complete();if(!availability_published)clear_availability();
        owner_published=prior;availability_published=availability_prior;}
};
inline bool frame_positions(const Frame& frame)noexcept{
    if(!frame.fresh(frame.scope,Clock::now()))return false;
    for(std::size_t i=0;i<frame.count;++i)if(!_valid(frame.positions[i]))return false;
    return true;
}
inline void publish_availability(Frame frame)noexcept{
    try{
        frame.era=0; // never a complete-script/AI proof
        frame.availability_generation=availability_era().load(std::memory_order_acquire);
        if(frame.availability_generation==UINT64_MAX||!frame_positions(frame))return;
        auto image=std::make_shared<const Frame>(std::move(frame));
        availability_publication().store(image);availability_owner_view=std::move(image);availability_published=true;
    }catch(...){}
}
inline void publish(Frame frame)noexcept{
    try{
        frame.era=era().load(std::memory_order_acquire);
        frame.availability_generation=availability_era().load(std::memory_order_acquire);
        if(frame.era==UINT64_MAX||frame.availability_generation==UINT64_MAX||!frame_positions(frame))return;
        auto image=std::make_shared<const Frame>(std::move(frame));
        publication().store(image);owner_view=image;owner_published=true;
        availability_publication().store(image);availability_owner_view=std::move(image);availability_published=true;
    }catch(...){}
}
inline thread_local const Frame* active{};
inline thread_local const Frame* availability_active{};
class Pass final{
    const Frame* prior_=active;
    const Frame* availability_prior_=availability_active;
    std::shared_ptr<const Frame> held_,availability_held_;
public:
    explicit Pass(const Scope& scope)noexcept{
        active=nullptr;availability_active=nullptr;
        try{
            auto current=publication().load();
            if(current&&current->fresh(scope,Clock::now())){held_=std::move(current);active=held_.get();}
            auto presence=availability_publication().load();
            if(presence&&presence->fresh(scope,Clock::now())){availability_held_=std::move(presence);availability_active=availability_held_.get();}
        }catch(...){}
    }
    Pass(const Pass&)=delete;Pass& operator=(const Pass&)=delete;
    ~Pass(){active=prior_;availability_active=availability_prior_;}
};
inline bool current(const Scope& scope)noexcept{
    return active&&active->era!=UINT64_MAX&&active->era==era().load(std::memory_order_acquire)&&active->fresh(scope,Clock::now());
}
inline bool availability_current(const Scope& scope)noexcept{
    return availability_active&&availability_active->availability_generation!=UINT64_MAX&&
        availability_active->availability_generation==availability_era().load(std::memory_order_acquire)&&availability_active->fresh(scope,Clock::now());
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
// A positive distance proof can only add stock availability. No caller
// can use a missing/far partial row as a complete geometric result.
inline bool availability_distance(const Scope& scope,const Fvector& object,float limit)noexcept{
    if(!availability_current(scope)||!_valid(object)||!std::isfinite(limit)||limit<0.f)return false;
    for(std::size_t n=0;n<availability_active->count;++n)
        if(availability_active->positions[n].distance_to(object)<=limit)return availability_current(scope);
    return false;
}
}
