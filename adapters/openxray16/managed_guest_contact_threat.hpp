#pragma once
#include "managed_projectile_stamp.hpp"
#include "oxrmp/native_guest_actor.hpp"
#include "oxrmp/managed_ai_attention.hpp"
#include "oxrmp/observer_control.hpp"
#include <array>
#include <chrono>
#include <optional>
#include <tuple>

namespace oxrmp::managed_guest_contact_threat {
// Numeric, short-lived native AI preference from a real later paid PM
// material contact. This is not a hit/damage receipt or a stock enemy
// pointer, and never executes Lua or awards an original quest/statistic.
using Clock=std::chrono::steady_clock;
struct Contact{
    std::uint64_t epoch{},level{},incarnation{},actor_birth{},serial{},stock_hit_revision{};
    std::uint32_t world{},native_client{};
    std::uint16_t target{},actor{};
    personal::Guid member{};
    lifetime::Mark lease,role;
    Clock::time_point at{},expires{};
};
inline constexpr auto contact_ttl=std::chrono::milliseconds(1200);
// Pinned native CBaseMonster initializes HitMemory to 50000 ms. Only a
// committed matching sanitized hit may keep a longer hint, and only while
// its actual non-wrapping native record revision is still current.
inline constexpr auto hit_memory_ttl=std::chrono::milliseconds(50000);
inline bool eligible_revision(const Contact& c,std::uint64_t stock_revision,Clock::time_point now)noexcept{
    return now>=c.at&&now<c.expires&&managed_ai_attention::paid_contact_current(now-c.at<contact_ttl,stock_revision,c.stock_hit_revision);
}
inline thread_local std::array<std::optional<Contact>,64> rows{};
inline thread_local std::uint64_t last_serial{};
inline bool live(const Contact& c,std::uint64_t epoch,std::uint64_t level,std::uint32_t world,Clock::time_point now)noexcept{
    return c.epoch==epoch&&c.level==level&&c.world==world&&now>=c.at&&now<c.expires&&c.lease.alive()&&c.role.alive();
}
// Called only after FlightTargetReceiver reborrows the exact sealed
// manager-owned terminal material contact of an already paid projectile.
// Flight/child marks are checked at insertion; the flight itself normally
// retires immediately afterwards. Only the same living role/lease can
// remain the short-lived candidate measured by current native perception.
inline bool record(const managed_projectile::GuestTargetProbe& target,const personal::Binding& member,
    const observer_control::Lease& lease,const lifetime::Mark& flight,std::uint64_t serial,
    std::uint64_t level,Clock::time_point now=Clock::now())noexcept{
    const auto& source=target.source;
    if(!target.valid()||target.kind!=2||!source.valid()||!lease.alive()||!flight.alive()||
       flight.same(source.role)||flight.same(source.child)||!serial||serial<=last_serial||!level||
       lease.session()!=source.epoch||lease.world()!=target.world||!lease.body_lifetime().alive()||
       !observer_action::matches(member,lease.offer())||
       member.player()==personal::Guid{}||target.target==source.actor_id)return false;
    Contact value{source.epoch,level,target.incarnation,source.actor_birth,serial,0,target.world,source.native_client,
        target.target,source.actor_id,member.player(),lease.body_lifetime(),source.role,now,now+contact_ttl};
    std::optional<Contact>* chosen=nullptr,*empty=nullptr,*oldest=nullptr;
    for(auto& row:rows){
        if(row&&!live(*row,value.epoch,value.level,value.world,now))row.reset();
        if(!row){if(!empty)empty=&row;continue;}
        if(row->target==value.target&&row->incarnation==value.incarnation){if(chosen)return false;chosen=&row;}
        if(!oldest||row->at<(*oldest)->at)oldest=&row;
    }
    // More than the maximum independent native guests may contact distinct
    // mutants. Keep a fixed bounded cache, never an identity table that
    // allocates on repeated contact. The oldest local preference may expire
    // early; no mutation or original native stock memory is lost.
    static_assert(std::tuple_size<decltype(rows)>::value>=bootstrap::max_managed_guests);
    if(!chosen)chosen=empty?empty:oldest;
    if(!chosen)return false;
    *chosen=value;last_serial=serial;return true;
}
// Confirm only after the actual durable native hit transaction committed.
// A different contact, lease, or active role may not extend this row; no
// health, combat state, AI memory, or actor pointer is written here.
inline bool confirm_stock_hit(const managed_projectile::GuestTargetProbe& target,const personal::Binding& member,
    const observer_control::Lease& lease,std::uint64_t serial,std::uint64_t revision,
    Clock::time_point now=Clock::now())noexcept{
    const auto& source=target.source;
    if(!target.valid()||!revision||!lease.alive()||!source.valid()||!serial||
       !observer_action::matches(member,lease.offer()))return false;
    Contact* found=nullptr;
    for(auto& row:rows)if(row&&row->serial==serial&&row->target==target.target&&row->incarnation==target.incarnation&&
        live(*row,source.epoch,row->level,target.world,now)&&now-row->at<contact_ttl&&
        row->actor_birth==source.actor_birth&&row->actor==source.actor_id&&row->native_client==source.native_client&&
        row->member==member.player()&&lease.session()==source.epoch&&lease.world()==target.world&&
        row->lease.same(lease.body_lifetime())&&row->role.same(source.role)){
        if(found)return false;found=&*row;
    }
    if(!found||found->stock_hit_revision)return false;
    found->stock_hit_revision=revision;found->expires=found->at+hit_memory_ttl;return true;
}
inline const Contact* current(std::uint64_t epoch,std::uint64_t level,std::uint32_t world,
    std::uint16_t target,std::uint64_t incarnation,std::uint64_t stock_revision=0,Clock::time_point now=Clock::now())noexcept{
    const Contact* found=nullptr;
    for(const auto& row:rows)if(row&&live(*row,epoch,level,world,now)&&row->target==target&&row->incarnation==incarnation&&eligible_revision(*row,stock_revision,now)){
        if(found)return nullptr;found=&*row;
    }
    return found;
}
inline bool preferred(std::uint64_t epoch,std::uint64_t level,std::uint32_t world,std::uint16_t target,
    std::uint64_t incarnation,const observer_control::Lease& lease,const native_guest_actor::Observation& pose,
    std::uint64_t stock_revision=0,Clock::time_point now=Clock::now())noexcept{
    const auto* c=current(epoch,level,world,target,incarnation,stock_revision,now);
    return c&&lease.alive()&&native_guest_actor::valid(pose)&&pose.offer==lease.offer().token&&
        lease.session()==epoch&&lease.world()==world&&c->lease.same(lease.body_lifetime())&&
        pose.member==c->member&&pose.birth==c->actor_birth&&pose.native_client==c->native_client&&pose.id==c->actor&&pose.world==world;
}
}
