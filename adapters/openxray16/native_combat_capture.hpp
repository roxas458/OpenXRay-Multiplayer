#pragma once
#include "oxrmp/native_combat.hpp"
#include "visual_overlay_native.hpp"
#include "host_checkpoint_map.hpp"
#include "npc_community_native.hpp"
#include "native_guest_host_runtime.hpp"
#include "pending_resident_actor.hpp"
#include "bridge.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "Actor.h"
#include "Level.h"
#include "xrServer.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "managed_weapon_visual_native.hpp"
#include "stock_party_gait_native.hpp"
#include <cstring>
#endif

namespace oxrmp::native_combat_capture {
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
inline std::optional<native_combat::ManagedSample> observe(const CActor& actor,const observer_control::Lease& lease,
    const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool admitted){
    namespace nc=native_combat;namespace vo=visual_overlay;
    // Bootstrap-only static body, no live gameplay role, cannot assert firing,
    // reload, damage or death. The Registry rechecks scope after the visitor.
    if(!admitted||!lease.alive()||!solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||actor.ID()!=pose.id||
       !actor.Visual()||!actor.g_Alive()||!pose.body.health||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return {};
    const auto visual=actor.cNameVisual();const auto name=npc_scene::host_model(visual.c_str()?visual.c_str():"");
    string_path file;if(name.empty()||!FS.exist(file,"$game_meshes$",(name+".ogf").c_str()))return {};
    const auto model=model_id(name);if(!model)return {};
    nc::ManagedSample row{lease,pose,solved.step,model,0,{vo::Kind::idle,0,0,pose.body.health,false},0};
    const auto equipment=managed_weapon_visual::sample(actor,pose);
    if(!equipment)return {}; // unknown or mismatched ownership is not an equipped visual
    if(!equipment->held)return row;
    if(equipment->private_pm){
        // Same exact actual private slot and installed model only. The stock
        // private PM is idle: no fire/reload clips, aim or gameplay claims.
        if(equipment->held->state.phase!=stock_weapon_animation::Phase::idle||!equipment->held->visible||equipment->held->state.zoom)return {};
        row.held=equipment->held->held;row.stock={vo::Kind::idle,0,equipment->held->model,pose.body.health,false};
        row.addons=equipment->held->addons;row.native_item=equipment->held->native_item;
        return row;
    }
    const auto observed=vo::observe(actor,{1,model,0,0,pose.body.position,pose.body.yaw},true);
    if(!observed||!observed->actual||observed->actual->health!=pose.body.health||
       observed->held!=equipment->held->held||observed->actual->held_model!=equipment->held->model||
       observed->addons!=equipment->held->addons||!observed->addons_known)return {};
    row.held=observed->held;row.stock=*observed->actual;row.addons=observed->addons;row.native_item=equipment->held->native_item;
    return row;
}
#endif
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
inline void publish_remote_party(Endpoint& endpoint,const CActor& host,const std::string& nickname)noexcept{
    namespace rp=remote_live_scene::party;namespace nc=native_combat;namespace vo=visual_overlay;
    npc_community_native::clear_party();
    try{
        const bool broadcast=endpoint.capture_checkpoint_native_party();
        const bool map_host=g_pGameLevel && &host==g_actor&&Level().CurrentEntity()==&host&&
            host.getReady()&&!host.getDestroy()&&host.g_Alive();
        if(!map_host)resident::pending_residents().withdraw_authenticated_visuals();
        if(!broadcast&&!map_host)return;
        std::vector<observer_control::Presentation> host_render_rows;
        std::vector<nc::ManagedSample> host_render_gear;
        host_checkpoint_map::Frame marks;bool map_ok=map_host;
        const auto community_catalogue=npc_community_native::installed_catalogue();
        std::vector<npc_community_native::PartyCommunity> party_communities;
        const auto actual_model=[&](const shared_str& name){
            const auto path=npc_scene::host_model(name.c_str()?name.c_str():"");string_path file;
            return !path.empty()&&FS.path_exist("$game_meshes$")&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan)&&
                FS.exist(file,"$game_meshes$",(path+".ogf").c_str())?model_id(path):std::uint64_t{};
        };
        std::uint64_t host_model=0;
        if(broadcast && &host==g_actor&&host.getReady()&&!host.getDestroy()&&host.g_Alive()&&host.Visual())
            host_model=actual_model(host.inventory().ItemFromSlot(OUTFIT_SLOT)?host.cNameVisual():host.GetDefaultVisualOutfit());
        const auto host_community=host_model&&community_catalogue?npc_community_native::capture_actor(host,*community_catalogue):0;
        std::vector<rp::Source> rows;
        const bool current=native_guest_host_runtime::remote_pending::native_owner().visit_visuals(
            [&](const CActor& actor,const observer_control::Lease& lease,const personal::Binding& member,const lifetime::Mark& role,
                const native_guest_role::Frame& acknowledged,const native_guest_actor::Observation& pose,
                const native_solved_body::NativeSample& initial,const guest_motion::SolvedBody& solved,Direction direction,bool gear_admitted,
                const std::optional<native_pm_presentation::Sample>& paid,const party_gadget::Mount& detector,
                const std::optional<managed_avatar::Frame>& rig){
                // Real installed stock visual only. No fallback to the
                // original host's outfit or a peer's model declaration.
                if(!actor.Visual()||!actor.g_Alive()||actor.ID()!=pose.id)return;
                const auto community=community_catalogue?npc_community_native::capture_actor(actor,*community_catalogue):0;
                if(community)party_communities.emplace_back(lease,role,solved.step,community);
                // The host can see admitted CActors on its map even if no guest
                // has subscribed to gear/animation visuals, or a mesh is
                // unavailable. This draft cannot escape a failed final visit.
                if(map_ok){
                    const auto slot=endpoint.checkpoint_native_member_slot(lease,member);
                    if(!slot||!host_checkpoint_map::add(marks,*slot,pose.body.position,
                        lease.control_lifetime(),lease.body_lifetime(),role,remote_live_scene::Clock::now()))map_ok=false;
                }
                const auto model=actual_model(actor.cNameVisual());if(!model)return;
                auto gear=observe(actor,lease,pose,solved,gear_admitted);
                if(!gear) {
                    // A read-only body can still prove its real idle held
                    // prop without granting gameplay or inventing a firing
                    // animation. Unknown item custody leaves the gear absent.
                    if(const auto actual=managed_weapon_visual::sample(actor,pose)){
                        nc::ManagedSample visual{lease,pose,solved.step,model,0,{vo::Kind::idle,0,0,pose.body.health,false},0};
                        if(actual->held){visual.held=actual->held->held;visual.stock.held_model=actual->held->model;
                            visual.addons=actual->held->addons;visual.native_item=actual->held->native_item;}
                        gear=std::move(visual);
                    }
                }
                native_pm_presentation::Cue cue;std::optional<vo::ReloadPhase> reload_phase;
                if(paid&&gear&&gear->held==native_pm_presentation::held_section(paid->cue)&&gear->stock.held_model==paid->cue.held_model&&
                   native_pm_presentation::matches_visual_addons(paid->cue,gear->addons)){
                    cue=paid->cue;
                    if(paid->clip){
                        // A late viewer must never restart a managed reload
                        // at zero merely because its clip name is known.
                        const bool reload=cue.kind==native_pm_presentation::Kind::reload;
                        if(!reload||(paid->reload_phase&&native_pm_presentation::valid_reload_phase(cue,paid->clip,paid->reload_phase))){
                            gear->stock.kind=cue.kind==native_pm_presentation::Kind::fire?vo::Kind::fire:vo::Kind::reload;gear->stock.clip=paid->clip;
                            if(reload)reload_phase=paid->reload_phase;
                        }
                    }
                }
                // The authenticated owner has no ordinary Ready proxy. Use
                // its already-calculated exact native rig in a separate
                // local render slot even before network display subscription.
                if(map_host&&rig&&rig->bones.model==model&&rig->step==solved.step&&rig->bones.id==pose.id){
                    observer_control::Presentation local{lease,pose.body,solved.moving,direction,rig,role};local.frame_local=true;
                    if(gear&&managed_avatar::matches_held(*rig,gear->native_item,gear->held,gear->stock.held_model,gear->addons)){
                        host_render_gear.push_back(*gear);
                        if(!gear->held&&party_gadget::detector(detector))local.detector=detector;
                    }
                    local.nickname=endpoint.checkpoint_native_member_nickname(lease,member);
                    if(local.nickname.empty())if(const auto slot=endpoint.checkpoint_native_member_slot(lease,member))local.nickname="P"+std::to_string(*slot);
                    host_render_rows.push_back(std::move(local));
                }
                if(!broadcast)return;
                auto gait=party_gait::Gait::unknown;
                if(auto* anim=actor.Visual()->dcast_PKinematicsAnimated())
                    if(auto* bones=actor.Visual()->dcast_PKinematics())
                        gait=stock_party_gait::observe(*anim,*bones,initial.sample,direction);
                party_gait::Torso torso{};
                // Reborrow actual exact native custody after the paid action
                // overlay was selected. No guessed weapon group or posture.
                if(gear&&gear->stock.kind==nc::Kind::idle&&!gear->stock.clip&&!gear->stock.zoom)
                    if(const auto actual=managed_weapon_visual::sample(actor,pose)){
                        const bool empty=!actual->held&&!gear->held&&!gear->native_item;
                        const bool held=actual->held&&actual->held->held==gear->held&&actual->held->model==gear->stock.held_model&&
                            actual->held->addons==gear->addons&&actual->held->native_item==gear->native_item;
                        if(empty||held)if(auto* anim=actor.Visual()->dcast_PKinematicsAnimated())
                            if(auto* bones=actor.Visual()->dcast_PKinematics())
                                torso=stock_party_gait::observe_torso(*anim,*bones,initial.sample,
                                    held?std::optional<stock_weapon_animation::State>(actual->held->state):std::nullopt);
                    }
                rp::Source source{lease,member,role,acknowledged,pose,initial,model,direction,std::move(gear),remote_live_scene::Clock::now(),cue,gait,torso};
                source.reload_phase=std::move(reload_phase);source.community=community;
                if(source.gear&&!source.gear->held&&party_gadget::detector(detector))source.detector=detector;
                if(rp::valid(source))rows.push_back(std::move(source));
            });
        if(!current)rows.clear();
        else npc_community_native::publish_party(std::move(party_communities));
        // Never publish from inside a Registry visitor, or after a failed
        // final owner check. This contains no native actor pointers.
        if(current&&map_host)resident::pending_residents().publish_authenticated_visuals(host,host_render_rows,host_render_gear);
        else resident::pending_residents().withdraw_authenticated_visuals();
        if(current&&map_ok){
            const auto level_name=Level().name();
            if(level_name.c_str())host_checkpoint_map::publish(std::move(marks),level_name.c_str(),Device.dwFrame);
        }
        if(broadcast)endpoint.publish_checkpoint_native_party(current,rows,host_model,nickname,host_community);
    }catch(...){npc_community_native::clear_party();resident::pending_residents().withdraw_authenticated_visuals();
        try{endpoint.publish_checkpoint_native_party(false,{},0,{});}catch(...){}}
}
#endif
inline void update()noexcept{
    try{
        if(!native::is_host()||!native::shared_campaign())return;
        std::vector<native_combat::ManagedSample> rows;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        const auto collect=[&](const CActor& actor,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool admitted){
            if(auto actual=observe(actor,lease,pose,solved,admitted))rows.push_back(std::move(*actual));
        };
        // Complete current endpoint ACK cohort + actual native body receipts
        // for every managed owner. Do not retain partial results on a failed
        // final cohort check. The legacy fallback is exact-single-row only.
        bool current=native_guest_host_runtime::visit_managed_sensory_party([&](const CActor& actor,const CSE_ALifeCreatureActor&,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool admitted){
            collect(actor,lease,pose,solved,admitted);
        });
        if(!current){rows.clear();current=native_guest_host_runtime::visit_managed_solved(collect);}
        if(!current)rows.clear();
#endif
        resident::pending_residents().apply_native_combat(rows); // host local existing proxy even without another native recipient
        if(native::capture_native_combat())native::publish_native_managed_combat(rows);
    }catch(...){try{resident::pending_residents().apply_native_combat({});native::publish_native_managed_combat({});}catch(...){}}
}
}
