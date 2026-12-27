#pragma once
#include "native_guest_seed_gate.hpp"
#include "oxrmp/native_guest_clock.hpp"
#include "oxrmp/endpoint.hpp"
#include "bridge.hpp"
#include "game_cl_single.h"
#include "game_sv_single.h"
#include "alife_simulator.h"
#include "alife_graph_registry.h"
#include "alife_object_registry.h"
#include "alife_time_manager.h"
#include "ai_space.h"
#include "Actor.h"
#include "Level.h"

namespace oxrmp::native_guest_game_host {
// This helper reads the actual already-running host only. The caller must be
// the native owner thread, using PendingResidents' current collision-verified
// Nomination and Registry's exact paired native owner callback. No default
// local Game context, stock packet, save reload or guest time claim is used.
template<class CurrentControl>
inline std::optional<native_guest_actor::GameClock> capture_checked(const native_guest_seed::Nomination& n,CurrentControl&& control){
    using native_guest_actor::GameClock;
    static_assert(eGameIDSingle==1&&GAME_PHASE_INPROGRESS==1&&egdNovice==0&&egdMaster==3);
    try{
        const auto frame=Device.dwFrame;
        auto current=[&](){
            if(Device.dwFrame!=frame||!n.scope.active()||!native_guest_seed::valid(n.seed)||!n.lease.alive()||
               n.lease.session()!=n.scope.session||n.lease.world()!=n.scope.world||n.lease.offer().base.level!=n.scope.level||
               !native::is_host()||!native::shared_campaign()||!control(n.lease)||
               !g_pGameLevel||&Level()!=n.scope.scene||!Level().Server||Level().Server!=n.scope.server||!Level().game||
               !Level().bReady||!Level().pLevel||!g_actor||g_actor->getDestroy()||!g_actor->getReady()||!g_actor->g_Alive()||
               Level().CurrentControlEntity()!=g_actor||!g_ai_space||!g_ai_space->get_alife()||!g_ai_space->get_alife()->initialized())return false;
            const auto authority=native::companion_authority();auto& sim=ai().alife();
            auto* story=sim.graph().actor();auto* local=Level().Server->GetServerClient();
            return authority.open()&&authority.session==n.scope.session&&authority.world==n.scope.world&&native::campaign_level()==n.scope.level&&
                story&&story==n.scope.story&&story->g_Alive()&&local&&local->flags.bLocal&&local->flags.bConnected&&
                Level().Server->ID_to_client(local->ID)==local&&story->owner&&story->owner==local&&story->owner->owner==story&&story->m_bALifeControl&&
                story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)&&story->ID==g_actor->ID()&&Level().Objects.net_Find(story->ID)==g_actor&&
                Level().Server->ID_to_entity(story->ID)==story&&sim.objects().object(story->ID,true)==story;
        };
        if(!current())return {};
        auto& level=Level();auto& sim=ai().alife();auto* client=dynamic_cast<game_cl_Single*>(level.game);
        auto* server=dynamic_cast<game_sv_Single*>(level.Server->GetGameState());
        if(!client||!server||!server->custom_sls_default()||&server->alife()!=&sim||server->Type()!=eGameIDSingle||client->Type()!=eGameIDSingle||
           server->Phase()!=GAME_PHASE_INPROGRESS||client->Phase()!=server->Phase()||server->Round()!=-1||client->Round()!=server->Round())return {};
        const auto phase_start=server->StartTime();const auto elapsed=native_guest_actor::phase_elapsed(level.timeServer(),phase_start);
        const auto difficulty=static_cast<std::uint32_t>(g_SingleGameDifficulty);if(!elapsed||difficulty>egdMaster)return {};
        const auto& manager=sim.time_manager();
        // Stock initialized game_cl_Single uses this same ALife time manager
        // for full campaign and environment clocks in the current frame.
        const auto start=manager.start_game_time(),game=manager.game_time();const auto factor=manager.time_factor();
        const auto environment=level.GetEnvironmentGameTime();const auto env_factor=level.GetEnvironmentTimeFactor();
        if(level.GetStartGameTime()!=start||level.GetGameTime()!=game||level.GetGameTimeFactor()!=factor||
           environment!=game||env_factor!=factor)return {};
        const GameClock sample{start,game,environment,factor,env_factor,*elapsed,server->Round(),server->Phase(),
            std::uint8_t(server->Type()),std::uint8_t(difficulty),bool(Device.Paused())};
        if(!native_guest_actor::valid(sample)||!current()||Level().game!=client||Level().Server->GetGameState()!=server||
           server->StartTime()!=phase_start||server->Phase()!=sample.phase||server->Round()!=sample.round||
           static_cast<std::uint32_t>(g_SingleGameDifficulty)!=difficulty||Device.Paused()!=sample.paused)return {};
        return sample;
    }catch(...){return {};}
}
inline std::optional<native_guest_actor::GameClock> capture(const native_guest_seed::Nomination& n){
    return capture_checked(n,[](const observer_control::Lease& lease){return native::observer_control_active(lease);});
}
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
inline std::optional<native_guest_actor::GameClock> capture_authenticated(const native_guest_seed::Nomination& n,
    const Endpoint& endpoint,const checkpoint_transfer::NativeRequest& request,const lifetime::Mark& writer){
    // A real signed pending body receipt, current on the exact authenticated
    // link, substitutes ONLY the control proof. The actual original host
    // Game/ALife/time/difficulty reads and all rechecks remain shared.
    const auto exact=[&](const observer_control::Lease& lease){
        const auto authority=native::companion_authority();
        return authority.open()&&authority.endpoint==&endpoint&&request.live()&&request.link_lifetime().same(lease.control_lifetime())&&
            endpoint.checkpoint_native_pending_control_current(request,lease,writer)&&
            endpoint.checkpoint_native_pending_feedback_current(request,lease,writer,n.seed.body,n.seed.pitch);
    };
    return capture_checked(n,exact);
}
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
inline std::optional<native_guest_actor::GameClock> capture_authenticated_held(const native_guest_seed::Nomination& n,
    const Endpoint& endpoint,const personal::Binding& member,const lifetime::Mark& writer){
    const auto exact=[&](const observer_control::Lease& lease){
        const auto authority=native::companion_authority();
        const auto bound=endpoint.checkpoint_native_member_binding(lease,writer);
        return authority.open()&&authority.endpoint==&endpoint&&bound&&observer_action::same(*bound,member)&&
            endpoint.checkpoint_native_context_hold_current(lease,writer);
    };
    return capture_checked(n,exact);
}
#endif
inline std::optional<native_guest_actor::GameClock> capture_authenticated_active(const native_guest_seed::Nomination& n,
    const Endpoint& endpoint,const personal::Binding& member,const lifetime::Mark& writer,const lifetime::Mark& role){
    const auto exact=[&](const observer_control::Lease& lease){
        const auto authority=native::companion_authority();
        const auto bound=endpoint.checkpoint_native_member_binding(lease,writer);
        return authority.open()&&authority.endpoint==&endpoint&&role.alive()&&bound&&observer_action::same(*bound,member);
    };
    return capture_checked(n,exact);
}
#endif
}
