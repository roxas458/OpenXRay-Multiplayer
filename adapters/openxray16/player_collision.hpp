#pragma once
#include "collision_math.hpp"
#include "oxrmp/snapshot_slot.hpp"
#include <chrono>
#include <memory>
#include <thread>

namespace oxrmp::player_collision {
using Clock = std::chrono::steady_clock;
constexpr double max_pose_age_s=0.45;
constexpr double max_step_m=8.; // discontinuities from saves, level changes or scripts aren't walks
struct Peer { std::uint64_t id; ActorBounds bounds; Clock::time_point deadline; };
struct Snapshot {
    std::array<Peer,8> peers{};
    std::size_t count=0;
    std::uint64_t epoch=0;
    const void* level=nullptr;
    const void* actor=nullptr;
    std::thread::id owner;
};
using Frame = std::shared_ptr<const Snapshot>;
inline SnapshotSlot<Snapshot>& slot() { static SnapshotSlot<Snapshot> value; return value; }
inline void clear() { slot().store({}); }

// Publish from the owner after filtering for valid world bounds and actual
// visible avatars. The physics callback never reads the mutable replica map.
template<class Views>
inline void publish(const Views& views, std::uint64_t epoch, const void* level, const void* actor,
                    Clock::time_point now=Clock::now()) {
    if (!level || !actor || !epoch || views.empty() || views.size()>8) { clear(); return; }
    auto next=std::make_shared<Snapshot>();
    next->level=level; next->actor=actor; next->epoch=epoch; next->owner=std::this_thread::get_id();
    for (const auto& v:views) {
        if (!v.id || !v.health || v.health>1000 || !valid_motion(v.motion,v.direction) ||
            !std::isfinite(v.pose_age_s) || v.pose_age_s<0. || v.pose_age_s>=max_pose_age_s) continue;
        const auto bounds=bounds_for(v.position,v.motion);
        if (!bounds.valid()) continue;
        for (std::size_t i=0;i<next->count;++i) if (next->peers[i].id==v.id) { clear(); return; }
        // Repainting an old pose cannot renew the deadline.
        const auto remaining=std::chrono::duration<double>(max_pose_age_s-v.pose_age_s);
        next->peers[next->count++]={v.id,bounds,now+std::chrono::duration_cast<Clock::duration>(remaining)};
    }
    if (!next->count) { clear(); return; }
    slot().store(std::move(next));
}
inline Frame current(const void* level,const void* actor) {
    auto f=slot().load();
    if (!f || f->owner!=std::this_thread::get_id() || f->level!=level || f->actor!=actor) return {};
    return f;
}
inline Hit blocking(const Snapshot& f,const ActorBounds& local,const Point& accepted,
                    Clock::time_point now) noexcept {
    Hit nearest;
    const auto& p=local.feet;
    const double dx=double(accepted[0])-p[0], dy=double(accepted[1])-p[1], dz=double(accepted[2])-p[2];
    const double d=dx*dx+dy*dy+dz*dz;
    if (!std::isfinite(d) || d==0. || d>max_step_m*max_step_m) return nearest;
    for (std::size_t i=0;i<f.count;++i) {
        const auto& peer=f.peers[i];
        if (now>=peer.deadline) continue;
        const auto h=sweep(local,accepted,peer.bounds,peer.id);
        if (h.id && (h.time<nearest.time || (h.time==nearest.time && h.id<nearest.id))) nearest=h;
    }
    return nearest;
}

// Instantiated with the pinned CPHMovementControl and Fvector inside Actor.cpp.
// GetPosition is its cached/interpolated feet; GetCharacterPosition reads the
// actual ODE body. SetPosition updates BOTH caches, body, interpolation and
// spatial registration before the original GetPosition(Position()) runs.
template<class Movement,class Vector>
inline std::uint64_t constrain(const Frame& f, std::uint64_t live_epoch,
                               const Vector& previous,Movement& m,Clock::time_point now=Clock::now()) {
    // Calculate/border notifications can reenter scripts. A frame invalidated by
    // disconnect, level teardown or republication must never drive this body.
    if (!f || !live_epoch || f->epoch!=live_epoch || current(f->level,f->actor)!=f ||
        !m.CharacterExist() || m.bNonInteractiveMode) return 0;
    Vector accepted=previous;
    m.GetCharacterPosition(accepted);
    const auto radius=m.FootRadius();
    const auto& box=m.Box();
    const float h=box.y2-box.y1;
    if (!(radius>=0.05f && radius<=1.f && h>=2.f*radius && h<=3.0f)) return 0;
    const ActorBounds local{{previous.x,previous.y,previous.z},radius,h};
    const Point target{accepted.x,accepted.y,accepted.z};
    const auto hit=blocking(*f,local,target,now);
    if (!hit.id) return 0;
    Vector velocity=previous;
    m.GetCharacterVelocity(velocity);
    const Point v{velocity.x,velocity.y,velocity.z};
    if (!finite(v)) return 0;
    const auto clipped=truncate(local.feet,target,hit.time);
    const auto out=outward_velocity(v,hit.normal);
    if (!finite(out)) return 0;
    m.SetPosition(accepted.set(clipped[0],clipped[1],clipped[2]));
    m.SetVelocity(velocity.set(out[0],out[1],out[2]));
    return hit.id;
}
}
