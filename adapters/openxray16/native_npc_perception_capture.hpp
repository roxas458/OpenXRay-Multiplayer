#pragma once
#include "oxrmp/ranked_prefix.hpp"
#include "oxrmp/native_npc_perception.hpp"
#include "campaign_native.hpp"
#include "native_creature_cycle.hpp"
#include "native_stalker_sight.hpp"
#include "native_guest_host_runtime.hpp"
#include "ai/stalker/ai_stalker.h"
#include "stalker_animation_manager.h"
#include "ai/monsters/basemonster/base_monster.h"
#include "memory_manager.h"
#include "enemy_manager.h"
#include "visual_memory_manager.h"
#include <typeinfo>

namespace oxrmp::native_npc_perception_capture {
// Stock CStalkerAnimationManager owns distinct actual ordinary pairs.
// Borrow the actual currently selected accruing base blend, never call a
// manager update nor infer a torso/head cycle from aim, weapon or movement.
inline std::optional<native_npc_perception::CreatureCycle> observe_stalker_pair(const CStalkerAnimationPair& pair,
    IKinematicsAnimated& anim,visual_overlay::PartMask all){
    if(!all||pair.global_animation()||!pair.actual()||!pair.animation().valid()||!pair.blend())return {};
    const auto motion=pair.animation();
    if(motion.slot>=anim.LL_MotionsSlotCount())return {};
    const auto token=native_creature_cycle::observed_token(anim,motion);if(!token)return {};
    const auto* def=anim.LL_GetMotionDef(motion);if(!def||def->bone_or_part>=MAX_PARTS)return {};
    const auto part=def->bone_or_part;if(!(all&(1u<<part)))return {};
    const auto* b=native_creature_cycle::selected_live(anim,part);
    // Compare the pair's raw identity only to a currently borrowed actual
    // renderer blend. Never dereference a stale manager blend pointer.
    if(!b||b!=pair.blend()||b->motionID!=motion)return {};
    return native_npc_perception::capture_cycle(token,b->timeCurrent,b->timeTotal,b->speed,b->stop_at_end,std::uint8_t(part+1));
}
struct StalkerParts {std::optional<native_npc_perception::CreatureCycle> legs;native_npc_perception::ExtraCycles extra;};
// Exact actual original play_global_animation mask and first callback
// owner. A stock script/global selector is never executed by this observer.
inline StalkerParts observe_stalker_global(const CStalkerAnimationPair& pair,const CStalkerAnimationPair& head,
    IKinematicsAnimated& anim,IKinematics& bones,visual_overlay::PartMask all,const CAI_Stalker& stalker){
    namespace np=native_npc_perception;
    if(!pair.global_animation()||!pair.actual()||!pair.animation().valid()||!pair.blend())return {};
    const auto motion=pair.animation();
    const auto body=native_creature_cycle::global_parts(anim,bones);if(!body)return {};
    const auto token=native_creature_cycle::observed_token(anim,motion);if(!token)return {};
    // The local asset must be authored as a real stock unpartitioned
    // animation, not an ordinary torso clip replayed on arbitrary bones.
    const auto* def=anim.LL_GetMotionDef(motion);if(!def||def->bone_or_part!=BI_NONE)return {};
    StalkerParts out;
    for(u16 part=0;part<MAX_PARTS;++part)if(body&(1u<<part)){
        const auto* b=native_creature_cycle::selected_live(anim,part);if(!b||b->motionID!=motion)return {};
        if(!out.legs){if(b!=pair.blend()||!b->Callback||b->CallbackParam!=&stalker)return {};}
        else if(b->Callback||b->CallbackParam)return {};
        const auto actual=np::capture_cycle(token,b->timeCurrent,b->timeTotal,b->speed,b->stop_at_end,std::uint8_t(part+1),true);
        if(!actual)return {};
        if(!out.legs)out.legs=actual;else out.extra.push_back(*actual);
    }
    const auto h=observe_stalker_pair(head,anim,all);
    if(!h||visual_overlay::PartMask(1u<<(h->part-1))!=visual_overlay::PartMask(all&~body))return {};
    out.extra.push_back(*h);
    std::sort(out.extra.begin(),out.extra.end(),[](const auto& a,const auto& b){return a.part<b.part;});
    return np::valid_cycles(out.legs,out.extra)?out:StalkerParts{};
}
inline StalkerParts observe_stalker_parts(CAI_Stalker& stalker,IKinematicsAnimated& anim,IKinematics& bones){
    namespace np=native_npc_perception;
    const auto all=native_creature_cycle::full_parts(anim,bones);if(!all)return {};
    auto& manager=stalker.animation();
    // Stock script selection has priority over the global selector. Only
    // one actual selected owner may be observed; no ordinary fallback from
    // a partially retired global/script animation.
    if(manager.global().animation().valid()&&manager.script().animation().valid())return {};
    if(manager.global().animation().valid())
        return observe_stalker_global(manager.global(),manager.head(),anim,bones,all,stalker);
    if(manager.script().animation().valid())
        return observe_stalker_global(manager.script(),manager.head(),anim,bones,all,stalker);
    StalkerParts out;out.legs=observe_stalker_pair(manager.legs(),anim,all);
    if(auto torso=observe_stalker_pair(manager.torso(),anim,all))out.extra.push_back(*torso);
    if(auto head=observe_stalker_pair(manager.head(),anim,all))out.extra.push_back(*head);
    std::sort(out.extra.begin(),out.extra.end(),[](const auto& a,const auto& b){return a.part<b.part;});
    // A real native part collision or ambiguous model cannot authorize a
    // second pair. Preserve the established exact leg projection only.
    if(!np::valid_cycles(out.legs,out.extra))out.extra.clear();
    return out;
}
// This pass runs on the stock host's game-owner thread, after its complete
// A-Life census. Enemy and visual memory managers are READ ONLY. Never store
// their raw pointers beyond this pass or call methods on an unproven target.
inline void update(CActor& actor)noexcept{
    namespace np=native_npc_perception;
    try{
        if(!native::is_host()||!native::shared_campaign()||!native::capture_native_npc_perception())return;
        static np::Clock::time_point next{};const auto now=np::Clock::now();if(now<next)return;next=now+std::chrono::milliseconds(200);
        std::map<const CEntityAlive*,np::HostRow> known;
        std::vector<corpse_pose::Position> sight_interests;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        // A selected private actor can only be recognized if the actual
        // current role visitor proves its solved body and admission. No local
        // replica or coincident position is an identity.
        std::map<const CEntityAlive*,np::HostRow> managed;
        const auto collect=[&](const CActor& guest,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool admitted){
            if(admitted&&lease.alive()&&solved.step&&pose.body==solved.body&&guest.ID()==pose.id&&guest.g_Alive()){
                managed.emplace(static_cast<const CEntityAlive*>(&guest),np::HostRow{0,0,np::Target::managed,false,native_guest_actor::game_identity(pose)});
                if(sight_interests.size()<bootstrap::max_managed_guests&&corpse_pose::valid_position(pose.body.position))
                    sight_interests.push_back(pose.body.position);
            }
        };
        bool current=native_guest_host_runtime::visit_managed_sensory_party_ai([&](const CActor& guest,const CSE_ALifeCreatureActor&,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool admitted){
            collect(guest,lease,pose,solved,admitted);
        });
        if(!current){managed.clear();sight_interests.clear();
            if(!native_guest_host_runtime::remote_ai_owner())current=native_guest_host_runtime::visit_managed_solved(collect);}
        if(current)known.insert(managed.begin(),managed.end());else sight_interests.clear();
#endif
        // The authenticated LAN lane supplies only independently solved
        // physical body interests. It does not expose a remote target pointer.
        for(const auto& center:native::checkpoint_native_scene_interests())
            if(sight_interests.size()<bootstrap::max_managed_guests&&
               std::find(sight_interests.begin(),sight_interests.end(),center)==sight_interests.end())
                sight_interests.push_back(center);
        // The visitor may retire its native role. Only after it returns
        // borrow the current stock game/pointers for the read-only census.
        const auto world=native::ground_generation();const auto& scan=campaign_native::state();
        if(!g_pGameLevel||g_actor!=&actor||!world||!scan.local_scan_complete){native::publish_native_npc_perception(world,{});return;}
        const auto source=campaign_native::HostAgentSource::bind(actor);
        if(!source){native::publish_native_npc_perception(world,{});return;}
        struct Subject {CGameObject* object;CEntityAlive* living;const AgentState* incarnation;std::uint64_t model;};
        std::vector<Subject> subjects;
        const auto* story=dynamic_cast<const CSE_ALifeCreatureActor*>(source->host.ID_to_entity(actor.ID()));
        if(actor.g_Alive()&&story&&story->owner==&source->local&&source->sim.objects().object(actor.ID(),true)==story)
            known.emplace(static_cast<const CEntityAlive*>(&actor),np::HostRow{0,0,np::Target::story,false,{}});
        for(const auto& [id,a]:scan.agents.slots){
            if(a.life!=AgentLife::alive||a.level!=scan.level)continue;
            auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(id));
            if(!obj||!obj->getReady()||obj->getDestroy()||!obj->Visual()||!obj->cNameSect().c_str()||
               section_id(obj->cNameSect().c_str())!=a.section||obj->story_id()!=a.story)continue;
            const auto birth=source->birth(*obj,a.kind==AgentKind::stalker);
            if(!birth||!scan.agents.same_birth(id,birth))continue;
            auto* living=obj->cast_entity_alive();if(!living||!living->g_Alive())continue;
            known.emplace(living,np::HostRow{0,0,np::Target::other,false,{}});
            const auto visual=obj->cNameVisual();const auto model=model_id(npc_scene::model(visual.c_str()?visual.c_str():""));
            if(model&&campaign_native::visible_model(*obj))subjects.push_back({obj,living,&a,model});
        }

        // A complete bind-rig fingerprint is bounded to actual nearby
        // canonical stalkers around admitted native recipients. Do not
        // re-index every NPC rig in the whole map every perception tick.
        std::set<std::uint64_t> sight_candidates;
        for(const auto& center:sight_interests){
            std::vector<std::pair<double,std::uint64_t>> ranked;
            for(const auto& npc:subjects)if(npc.incarnation->kind==AgentKind::stalker){
                const auto distance=corpse_pose::distance_cm2(center,npc.incarnation->position);
                if(distance<=corpse_pose::relevance_cm*corpse_pose::relevance_cm)ranked.emplace_back(distance,npc.incarnation->id);
            }
            ranked_prefix(ranked,16);
            for(std::size_t i=0;i<ranked.size()&&i<16;++i)sight_candidates.insert(ranked[i].second);
        }
        np::HostRows rows;rows.reserve(subjects.size());
        for(const auto& npc:subjects){
            const CEntityAlive* enemy=nullptr;const CVisualMemoryManager* visual=nullptr;
            if(auto* stalker=npc.object->cast_stalker()){
                enemy=stalker->memory().enemy().selected();visual=&stalker->memory().visual();
            }else if(auto* mutant=npc.object->cast_base_monster()){
                enemy=mutant->EnemyMan.get_enemy();visual=&mutant->memory().visual();
            }else continue;
            std::optional<np::CreatureCycle> cycle;np::ExtraCycles extra;std::optional<np::SightPose> sight;
            if(npc.incarnation->kind==AgentKind::mutant&&npc.object->cast_base_monster()){
                const auto mesh=npc.object->cNameVisual();
                if(npc_scene::model(mesh.c_str()?mesh.c_str():"").compare(0,9,"monsters\\")==0){
                    auto* anim=npc.object->Visual()->dcast_PKinematicsAnimated();auto* bones=npc.object->Visual()->dcast_PKinematics();
                    if(anim&&bones)cycle=native_creature_cycle::observe(*anim,*bones);
                }
            }
            if(npc.incarnation->kind==AgentKind::stalker)if(auto* stalker=npc.object->cast_stalker()){
                const auto mesh=npc.object->cNameVisual();
                if(npc_scene::model(mesh.c_str()?mesh.c_str():"").compare(0,7,"actors\\")==0){
                    auto* anim=npc.object->Visual()->dcast_PKinematicsAnimated();auto* bones=npc.object->Visual()->dcast_PKinematics();
                    if(anim&&bones){
                        auto actual=observe_stalker_parts(*stalker,*anim,*bones);cycle=std::move(actual.legs);extra=std::move(actual.extra);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
                        if(typeid(*stalker)==typeid(CAI_Stalker)&&sight_candidates.count(npc.incarnation->id)&&(!cycle||!cycle->grouped)){
                            std::array<u16,3> ids{};std::array<Fmatrix,3> rotations;
                            if(stalker->animation().OXRMP_ObserveOrdinarySight(*bones,ids,rotations))
                                sight=native_stalker_sight::capture(*bones,ids,rotations);
                        }
#endif
                    }
                }
            }
            if(!visual&&!np::has_cycles(cycle,extra)&&!sight)continue;
            auto row=visual?np::observe_target(npc.incarnation->id,npc.model,npc.living,enemy,known,
                [&](const CEntityAlive* proven){return visual->visible_right_now(proven);}):std::nullopt;
            if(row){row->cycle=cycle;row->extra=std::move(extra);row->sight=std::move(sight);rows.push_back(std::move(*row));}
            else if(np::has_cycles(cycle,extra)||sight){
                // The selected enemy wasn't proven. Keep only the real
                // native animation, never claim that the NPC has no target.
                rows.push_back({npc.incarnation->id,npc.model,np::Target::unknown,false,{},cycle,std::move(extra),std::move(sight)});
            }
        }
        std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.id<b.id;});
        native::publish_native_npc_perception(world,rows);
    }catch(...){try{native::publish_native_npc_perception(native::ground_generation(),{});}catch(...){}}
}
}
