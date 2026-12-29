#pragma once
#include "managed_ai_attention_hooks.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "oxrmp/managed_ai_attention.hpp"
#include "native_guest_host_runtime.hpp"
#include "host_agent_source.hpp"
#include "managed_alife_switch_native.hpp"
#include "managed_artifact_stock_native.hpp"
#include "managed_relation_native.hpp"
#include "managed_melee_species_native.hpp"
#include "managed_gigant_stomp_native.hpp"
#include "managed_npc_fire_stock.hpp"
#include "managed_guest_contact_threat.hpp"
#include "managed_projectile.hpp"
#include "runtime_api.hpp"
#include "campaign_native.hpp"
#include "Inventory.h"
#include "WeaponPM.h"
#include "WeaponFORT.h"
#include "WeaponHPSA.h"
#include "WeaponWalther.h"
#include "WeaponUSP45.h"
#include "WeaponLR300.h"
#include "WeaponVal.h"
#include "WeaponVintorez.h"
#include "xrMaterialSystem/GameMtlLib.h"
#include <algorithm>
#include "xrServerEntities/clsid_game.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "Include/xrRender/Kinematics.h"
#include <typeinfo>
#include "checkpoint_hooks.hpp"
#include "ai/stalker/ai_stalker.h"
#include "ai/monsters/boar/boar.h"
#include "ai/monsters/flesh/flesh.h"
#include "ai/monsters/state_manager.h"
#include "ai/monsters/control_animation_base.h"
#include "ai/monsters/control_manager.h"
#include "ai/monsters/control_path_builder.h"
#include "ai/monsters/controlled_entity.h"
#include "sound_player.h"
#include "xrAICore/Navigation/ai_object_location.h"
#include "xrAICore/Navigation/level_graph.h"
#include "stalker_decision_space.h"
#include "stalker_planner.h"
#include "stalker_alife_planner.h"
#include "stalker_movement_manager_smart_cover.h"
#include "stalker_alife_actions.h"
#include "stalker_alife_task_actions.h"
#include "ai/monsters/chimera/chimera.h"
#include "ai/monsters/burer/burer.h"
#include "ai/monsters/controller/controller.h"
#include "ai/monsters/bloodsucker/bloodsucker.h"
#include "ai/monsters/bloodsucker/bloodsucker_state_manager.h"
#include "ai/monsters/pseudodog/psy_dog.h"

#include "memory_manager.h"
#include "enemy_manager.h"
#include "visual_memory_manager.h"
#include "relation_registry.h"
#include "xrEngine/xr_collide_form.h"
#include <chrono>
#include <string>
#include <vector>
#endif

namespace oxrmp::managed_ai_attention_native {
namespace {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace policy=managed_ai_attention;
using Clock=std::chrono::steady_clock;
struct Frame {native_guest_actor::Observation actor;std::string profile,specific;int community,rank,reputation;
    std::uint64_t epoch,step;const void* level;const void* settings;Clock::time_point at;};
// Only the real Level owner-frame can populate this thread-local hint. AI
// worker threads have no hint and do not touch the native runtime/Endpoint.
// This hint contains NO game object pointer and grants no live ownership.
thread_local std::vector<Frame> sensory_hints;
policy::Vec vec(const Fvector& v){return {v.x,v.y,v.z};}
Fvector vector(const policy::Vec& v){return Fvector().set(float(v[0]),float(v[1]),float(v[2]));}
bool allowed_world(){return native::is_host()&&native::shared_campaign()&&g_pGameLevel&&g_pGamePersistent&&Level().Server&&Level().bReady&&g_actor&&g_actor->g_Alive()&&
    g_actor->getReady()&&!g_actor->getDestroy()&&Level().CurrentEntity()==g_actor&&Level().CurrentControlEntity()==g_actor&&!Device.Paused()&&!g_bRendering&&!runtime::campaign_actions_blocked()&&!checkpoints::travel_active()&&!native::ordinary_host_pending();}
// Read actual stock host weather/optic range and the currently enabled
// visual-memory parameters. The direct private observation is a conservative
// cone and opaque obstruction check, not a surrogate for stock visibility
// history (whose full evaluation can invoke new Lua/ordinary memory links).
std::optional<policy::View> stock_view(CCustomMonster& npc,double cap){
    if(!npc.memory().visual().enabled()||!g_pGamePersistent||!npc.Visual())return {};
    const auto initial_range=npc.ffGetRange(),initial_fov=npc.ffGetFov();
    if(!std::isfinite(initial_range)||initial_range<=0.f||!std::isfinite(initial_fov)||initial_fov<=0.f||initial_fov>=180.f)return {};
    float range{},fov{};
    // Same native distance/fov adjustment used by eye_pp_s1 and the stock
    // visual memory; CAI_Stalker also applies actual held optics in zoom.
    npc.update_range_fov(range,fov,initial_range,initial_fov);
    const auto& params=npc.memory().visual().current_state();
    if(!std::isfinite(range)||range<=0||!std::isfinite(fov)||fov<=0.f||fov>=180.f||
       !std::isfinite(params.m_min_view_distance)||params.m_min_view_distance<0||
       !std::isfinite(params.m_max_view_distance)||params.m_max_view_distance<=0||params.m_min_view_distance>params.m_max_view_distance)return {};
    return policy::View{vec(npc.eye_matrix.c),vec(npc.eye_matrix.k),fov,double(range)*params.m_max_view_distance,
        double(range)*params.m_min_view_distance,cap};
}
std::optional<policy::Vec> direct_guest_view(CCustomMonster& npc,const CActor& guest,const policy::IdleFacts& facts,double cap,policy::Purpose purpose=policy::Purpose::hostile_action){
    // The protected actor has no ordinary spatial enrollment. Borrow the
    // exact current skeleton and test actual geometry plus the stock world.
    auto* form=dynamic_cast<CCF_Skeleton*>(guest.GetCForm());
    auto* rig=guest.Visual()?guest.Visual()->dcast_PKinematics():nullptr;
    if(!form||!rig||form->Owner()!=static_cast<const IGameObject*>(&guest))return {};
    Fvector center{};guest.Center(center);const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
    if(!_valid(center)||!_valid(npc.eye_matrix.c)||!_valid(npc.eye_matrix.k)||!bounds.contains(center)||!bounds.contains(npc.eye_matrix.c))return {};
    const auto view=stock_view(npc,cap);if(!view)return {};
    return policy::observe(facts,*view,vec(center),guest.Radius(),[&](const policy::Ray& ray)->std::optional<double>{
        collide::rq_results hits;const collide::ray_defs request(vector(ray.origin),vector(ray.direction),float(ray.range),CDB::OPT_ONLYNEAREST,collide::rqtObject);
        if(!form->_RayQuery(request,hits)||hits.r_count()!=1)return {};
        const auto& hit=*hits.r_begin();
        if(hit.O!=static_cast<const IGameObject*>(&guest)||hit.element<0||std::uint32_t(hit.element)>=rig->LL_BoneCount()||!rig->LL_GetBoneVisible(u16(hit.element)))return {};
        return hit.range;
    },[&](const policy::Ray& ray,double distance){collide::rq_result obstruction{};return Level().ObjectSpace.RayPick(vector(ray.origin),vector(ray.direction),float(distance),
        collide::rq_target(collide::rqtStatic|collide::rqtObject|collide::rqtObstacle),obstruction,&npc);},purpose);
}
// Observation identity alone is not a native gameplay mutation gate.
std::uint64_t canonical_incarnation(CGameObject& obj,bool stalker,const campaign_native::HostAgentSource& source,std::uint64_t observed_epoch=0){
    const auto epoch=observed_epoch?observed_epoch:(!sensory_hints.empty()?native::connection_epoch():0);
    if(!epoch||epoch!=native::connection_epoch())return 0;
    const auto& scan=campaign_native::state();const auto row=scan.agents.slots.find(obj.ID());
    const auto witness=source.birth(obj,stalker);
    if(!scan.local_scan_complete||scan.epoch!=epoch||scan.level!=native::campaign_level()||
       !witness||!scan.agents.same_birth(obj.ID(),witness)||
       row==scan.agents.slots.end()||row->second.life!=AgentLife::alive||row->second.kind!=(stalker?AgentKind::stalker:AgentKind::mutant)||
       row->second.level!=scan.level||row->second.story!=obj.story_id()||!obj.cNameSect().c_str()||row->second.section!=section_id(obj.cNameSect().c_str()))return 0;
    return row->second.id;
}
std::uint64_t current_incarnation(CGameObject& obj,bool stalker,const campaign_native::HostAgentSource& source,std::uint64_t observed_epoch=0){
    if((sensory_hints.empty()&&!observed_epoch)||!source.owns(obj,stalker))return 0; // mutation remains exact direct stock factory only
    return canonical_incarnation(obj,stalker,source,observed_epoch);
}
CStalkerActionNoALife* idle_action(CAI_Stalker& npc){
    if(!npc.g_Alive()||!npc.getReady()||npc.getDestroy())return nullptr;
    auto& brain=npc.brain();
    if(!brain.initialized()||brain.current_action_id()!=StalkerDecisionSpace::eWorldOperatorALifePlanner)return nullptr;
    auto* alife=dynamic_cast<CStalkerALifePlanner*>(&brain.current_action());
    return alife&&alife->initialized()&&alife->current_action_id()==StalkerDecisionSpace::eWorldOperatorALifeEmulation?
        dynamic_cast<CStalkerActionNoALife*>(&alife->current_action()):nullptr;
}
// Original ALife stock fallback movement and weapon loop, not an
// arbitrary scripted action. SmartTerrain movement is head-only; its
// task destination, original path and stock weapon goal remain untouched.
bool stock_alife_action(CAI_Stalker& npc,bool sight_only,bool smart_only=false){
    if(!npc.g_Alive()||!npc.getReady()||npc.getDestroy())return false;
    if(!smart_only&&idle_action(npc))return true;
    auto& brain=npc.brain();
    if(!brain.initialized()||brain.current_action_id()!=StalkerDecisionSpace::eWorldOperatorALifePlanner)return false;
    auto* alife=dynamic_cast<CStalkerALifePlanner*>(&brain.current_action());
    if(!alife||!alife->initialized())return false;
    if(sight_only&&alife->current_action_id()==StalkerDecisionSpace::eWorldOperatorSmartTerrainTask)
        return typeid(alife->current_action())==typeid(CStalkerActionSmartTerrain);
    if(smart_only)return false;
    return alife->current_action_id()==StalkerDecisionSpace::eWorldOperatorSolveZonePuzzle&&
        typeid(alife->current_action())==typeid(CStalkerActionSolveZonePuzzle);
}
bool idle(CAI_Stalker& npc,policy::Purpose purpose=policy::Purpose::hostile_action){
    if(!npc.g_Alive()||!npc.getReady()||npc.getDestroy()||npc.H_Parent()||npc.GetScriptControl()||npc.IsTalking()||npc.IsTrading()||npc.GetTalkPartner()||npc.wounded()||
       npc.movement().mental_state()!=MonsterSpace::eMentalStateFree||npc.memory().enemy().selected())return false;
    return stock_alife_action(npc,purpose==policy::Purpose::stock_sight);
}
// This pinned stock script-factory alias may own a Lua-derived server CSE.
// Friendly head-only sight retains its original read-only gate. Hostile
// stock magazine fire has its separate stricter installed factory/body
// provenance; neither gives a script entity generic mutation authority.
std::uint64_t stalker_sight_incarnation(CAI_Stalker& npc,const campaign_native::HostAgentSource& source,policy::Purpose purpose,std::uint64_t observed_epoch=0){
    // Identical stock primary priority for the direct factory and Lua
    // alias, including read-only hostile head sight. Do this before the
    // direct incarnation early return (and again in the final reborrow).
    if(!npc.memory().visual().enabled()||npc.memory().visual().visible_right_now(g_actor))return 0;
    if(purpose==policy::Purpose::stock_sight&&
       (npc.animation_movement_controlled()||!npc.getVisible()||!npc.Visual()||!npc.GetCForm()))return 0;
    if(const auto direct=current_incarnation(npc,true,source,observed_epoch))return direct;
    if(purpose==policy::Purpose::hostile_action){
        // Keep the stock ordinary actor already visible to this NPC in
        // priority. This extension never creates an ordinary enemy link.
        if(!idle(npc))return 0;
        return managed_npc_fire_stock::source_incarnation(npc,source,
            observed_epoch?observed_epoch:native::connection_epoch(),native::campaign_level());
    }
    if(purpose!=policy::Purpose::stock_sight||typeid(npc)!=typeid(CAI_Stalker)||
       npc.GetClassId()!=xray::make_clsid("AI_STL_S")||!idle(npc,purpose))return 0;
    const auto* entity=dynamic_cast<const CSE_ALifeHumanStalker*>(source.host.ID_to_entity(npc.ID()));
    if(!entity||entity->m_tClassID!=npc.GetClassId()||entity->owner!=&source.local||
       !entity->m_bALifeControl||!entity->m_bOnline||!entity->g_Alive()||
       source.sim.objects().object(npc.ID(),true)!=entity||
       !campaign_native::HostAgentSource::census_entity(*entity,AgentKind::stalker))return 0;
    // The common stock actor already visible in this ordinary native
    // NPC's real visual memory has priority. No new memory link, Lua
    // call, torso/fire look, selected or squad target is created.
    return canonical_incarnation(npc,true,source,observed_epoch);
}
bool relation_current(const CActor& guest,const CSE_ALifeCreatureActor& entity,const Frame& frame){
    const auto& info=guest.CharacterInfo();const auto profile=info.Profile(),specific=info.OXRMP_SpecificCharacterId();
    return frame.settings==pSettings&&profile.c_str()&&specific.c_str()&&entity.m_sCharacterProfile.c_str()&&
        frame.profile==profile.c_str()&&frame.profile==entity.m_sCharacterProfile.c_str()&&frame.specific==specific.c_str()&&
        guest.Community()==frame.community&&guest.Rank()==frame.rank&&guest.Reputation()==frame.reputation&&
        (!entity.m_SpecificCharacter.size()||frame.specific==entity.m_SpecificCharacter.c_str())&&
        (entity.m_community_index==NO_COMMUNITY_INDEX||entity.m_community_index==frame.community)&&
        (entity.m_rank==NO_RANK||entity.m_rank==frame.rank)&&(entity.m_reputation==NO_REPUTATION||entity.m_reputation==frame.reputation);
}
bool exact_frame_body(const CActor& guest,const CSE_ALifeCreatureActor& entity,const native_guest_actor::Observation& pose,
    const guest_motion::SolvedBody& solved,const Frame& frame){
    // Body geometry belongs to the exact native solve captured/refreshed by
    // this owner's hint, not just its persistent member/ID across motion.
    return frame.step&&solved.step==frame.step&&native_guest_actor::same_identity(frame.actor,pose)&&
        frame.actor.body==pose.body&&frame.actor.pitch==pose.pitch&&guest.ID()==pose.id&&entity.ID==pose.id&&&guest!=g_actor&&guest.g_Alive()&&
        pose.body.health&&(pose.body==solved.body)&&pose.pitch==solved.pitch&&guest.Visual()&&guest.GetCForm()&&
        !guest.spatial.node_ptr&&!Level().Objects.net_Find(guest.ID());
}
std::optional<policy::Vec> attention(CAI_Stalker& npc,const CActor& guest,const CSE_ALifeCreatureActor& entity,
    const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,const Frame& frame,
    policy::Purpose purpose=policy::Purpose::hostile_action,bool* noticed_hostile=nullptr){
    if(!exact_frame_body(guest,entity,pose,solved,frame)||!relation_current(guest,entity,frame)||!idle(npc,purpose))return {};
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    const auto incarnation=source?stalker_sight_incarnation(npc,*source,purpose,frame.epoch):0;if(!incarnation)return {};
    // A prepared private native ID may have been used by some earlier
    // stock entity. Do not inherit its personal or per-character faction
    // goodwill; non-neutral historical ID data is an unresolved relation.
    const auto count=CHARACTER_COMMUNITY::OXRMP_IndexCount();
    if(!count||count>8192||npc.Community()<0||guest.Community()<0||std::size_t(npc.Community())>=count||std::size_t(guest.Community())>=count||
       npc.Rank()==NO_RANK||npc.Reputation()==NO_REPUTATION)return {};
    const RELATION_REGISTRY relations;
    if(relations.GetGoodwill(npc.ID(),guest.ID())!=NEUTRAL_GOODWILL||
       relations.GetCommunityGoodwill(npc.Community(),guest.ID())!=NEUTRAL_GOODWILL)return {};
    const auto community=relations.GetCommunityRelation(npc.Community(),guest.Community());if(community==NO_GOODWILL)return {};
    // Exactly that companion's fixed native relation, never global Actor().
    const auto rel=npc.tfGetRelationType(&guest);
    const bool hostile=community<NEUTRAL_GOODWILL&&(rel==ALife::eRelationTypeEnemy||rel==ALife::eRelationTypeWorstEnemy);
    const bool nonhostile=purpose==policy::Purpose::stock_sight&&community>=NEUTRAL_GOODWILL&&
        (rel==ALife::eRelationTypeFriend||rel==ALife::eRelationTypeNeutral);
    if(!hostile&&!nonhostile)return {};
    // For either guest relation, preserve a primary actor already
    // visible in this NPC's actual stock memory. No new memory link or
    // competing dialogue is created, and no friendly weapon goal is legal.
    if(nonhostile&&(!npc.getVisible()||!npc.memory().visual().enabled()))return {};
    const bool primary_visible=npc.memory().visual().visible_right_now(g_actor);
    const policy::IdleFacts facts{allowed_world(),incarnation!=0,idle(npc,purpose),!npc.memory().enemy().selected(),!npc.GetScriptControl(),
        !npc.IsTalking()&&!npc.IsTrading()&&!npc.GetTalkPartner(),hostile,exact_frame_body(guest,entity,pose,solved,frame),nonhostile,primary_visible};
    const auto hit=direct_guest_view(npc,guest,facts,hostile?24.:8.,purpose);
    if(hit&&noticed_hostile)*noticed_hostile=hostile;
    return hit;
}
bool owned_threat(CAI_Stalker& npc){return npc.OXRMP_ManagedWeaponThreat()&&!sensory_hints.empty()&&idle(npc);}
std::uint64_t source_incarnation(CAI_Stalker& npc){
    if(sensory_hints.empty()||!g_actor)return 0;
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    return source?managed_npc_fire_stock::source_incarnation(npc,*source,native::connection_epoch(),native::campaign_level()):0;
}
CWeaponMagazined* stock_managed_weapon(CAI_Stalker& npc,CInventoryItem* item){
    if(!item||!allowed_world()||!idle(npc)||item!=npc.best_weapon()||item->m_pInventory!=&npc.inventory())return nullptr;
    auto* weapon=smart_cast<CWeaponMagazined*>(item);if(!weapon||weapon->H_Parent()!=&npc||!weapon->getReady()||weapon->getDestroy()||
       weapon->ID()==UINT16_MAX||Level().Objects.net_Find(weapon->ID())!=weapon)return nullptr;
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    if(!source||!source_incarnation(npc)||!managed_npc_fire_stock::weapon_source(npc,*weapon,*source))return nullptr;
    return weapon;
}
// Only an actual loaded ordinary stock cartridge in this native gun can
// authorize the real stock trigger. Special/explosive/beam/multi-projectile
// cartridges have no equivalent private guest condition receiver here.
bool ordinary_cartridge(const CWeaponMagazined& weapon){
    const auto count=weapon.GetAmmoElapsed();
    if(count<=0||count>weapon.GetAmmoMagSize()||weapon.m_magazine.size()!=std::size_t(count))return false;
    const auto& round=weapon.m_magazine.back();const auto index=round.m_LocalAmmoType;
    if(index>=weapon.m_ammoTypes.size()||!round.m_ammoSect.c_str()||!weapon.m_ammoTypes[index].c_str()||
       std::strcmp(round.m_ammoSect.c_str(),weapon.m_ammoTypes[index].c_str())||
       round.m_flags.test(CCartridge::cfExplosive)||round.m_flags.test(CCartridge::cfMagneticBeam)||
       round.bullet_material_idx==UINT16_MAX||round.bullet_material_idx>=GMLib.CountMaterial()||!GMLib.GetMaterialByIdx(round.bullet_material_idx))return false;
    return round.param_s.buckShot==1;
}
bool stock_ready(CAI_Stalker& npc,CWeaponMagazined& weapon){
    const auto& inv=npc.inventory();const auto slot=inv.GetActiveSlot();
    const auto cls=managed_npc_fire_stock::weapon_class(weapon);
    return cls&&managed_npc_fire_stock::ordinary_mode(weapon,*cls)&&inv.GetOwner()==&npc&&slot!=NO_ACTIVE_SLOT&&slot<=inv.LastSlot()&&
        inv.ActiveItem()==static_cast<CInventoryItem*>(&weapon)&&weapon.m_pInventory==&inv&&
        weapon.CurrSlot()==slot&&weapon.CurrPlace()==eItemPlaceSlot&&
        std::count(inv.m_all.begin(),inv.m_all.end(),static_cast<CInventoryItem*>(&weapon))==1&&
        weapon.ready_to_kill()&&ordinary_cartridge(weapon);
}
bool sensory_current(const Frame&);
bool sensory_near(const CCustomMonster&);
struct StockRayHit {float range{};u16 bone{};};
bool stock_ray_geometry(const CActor& guest,const Fvector& origin,const Fvector& direction,std::optional<StockRayHit>& hit){
    hit.reset();auto* form=dynamic_cast<CCF_Skeleton*>(guest.GetCForm());auto* rig=smart_cast<IKinematics*>(guest.Visual());
    if(!form||!rig||form->Owner()!=static_cast<const IGameObject*>(&guest))return false;
    collide::rq_results hits;
    const collide::ray_defs ray(origin,direction,26.f,CDB::OPT_ONLYNEAREST,collide::rqtObject);
    if(!form->_RayQuery(ray,hits))return !hits.r_count();
    if(hits.r_count()!=1)return false;
    const auto& first=*hits.r_begin();
    if(first.O!=static_cast<const IGameObject*>(&guest)||first.element<0||std::uint32_t(first.element)>=rig->LL_BoneCount()||
       !rig->LL_GetBoneVisible(u16(first.element))||!std::isfinite(first.range)||first.range<=EPS_L||first.range>ray.range)return false;
    const auto material=rig->LL_GetData(u16(first.element)).game_mtl_idx;
    if(material==UINT16_MAX||material>=GMLib.CountMaterial()||!GMLib.GetMaterialByIdx(material))return false;
    hit=StockRayHit{first.range,u16(first.element)};return true;
}
std::optional<ShotPermit> actual_ray(CAI_Stalker& npc,CWeaponMagazined& weapon,const Fvector& origin,const Fvector& direction){
    if(!sensory_near(npc)||!_valid(origin)||!_valid(direction)||!fsimilar(direction.square_magnitude(),1.f,EPS_L)||
       !Level().ObjectSpace.GetBoundingVolume().contains(origin))return {};
    const auto incarnation=source_incarnation(npc);if(!incarnation)return {};
    const auto source_id=npc.ID();const auto weapon_id=weapon.ID();
    // Work on the exact native stock fire ray -- not an invented aim or
    // target pointer. Collect every actual private intersection BEFORE
    // applying the existing hostile/equipment receiver readiness gate.
    struct RayCandidate{observer_control::Lease lease;Frame frame;StockRayHit hit;bool hostile{};};
    const auto frames=sensory_hints;std::array<bool,bootstrap::max_managed_guests> seen{};
    std::vector<RayCandidate> found;found.reserve(frames.size());bool malformed=false;
    const bool current=native_guest_host_runtime::visit_managed_sensory_party_ai([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
        const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
        std::size_t n=0;while(n<frames.size()&&!native_guest_actor::same_identity(frames[n].actor,pose))++n;
        if(n==frames.size()||seen[n]||!sensory_current(frames[n])||!exact_frame_body(guest,entity,pose,solved,frames[n])){malformed=true;return;}
        std::optional<StockRayHit> hit;
        if(!stock_ray_geometry(guest,origin,direction,hit)){malformed=true;return;}
        seen[n]=true;
        if(hit)found.push_back({lease,frames[n],*hit,attention(npc,guest,entity,pose,solved,frames[n]).has_value()});
    });
    if(!current||malformed||found.empty()||sensory_hints.size()!=frames.size()||!allowed_world()||
       Level().Objects.net_Find(source_id)!=&npc||Level().Objects.net_Find(weapon_id)!=&weapon||!idle(npc)||source_incarnation(npc)!=incarnation)return {};
    for(std::size_t n=0;n<frames.size();++n)if(!seen[n]||!sensory_current(sensory_hints[n])||sensory_hints[n].step!=frames[n].step||
       sensory_hints[n].at!=frames[n].at||!native_guest_actor::same_identity(sensory_hints[n].actor,frames[n].actor))return {};
    const auto best=std::min_element(found.begin(),found.end(),[](const auto& a,const auto& b){return a.hit.range<b.hit.range;});
    for(auto i=found.begin();i!=found.end();++i)if(i!=best&&i->hit.range<=best->hit.range+.001f)return {};
    if(!best->hostile)return {}; // a different nearer private body blocks this original stock ray
    collide::rq_result obstruction{};
    if(Level().ObjectSpace.RayPick(origin,direction,best->hit.range+.001f,
        collide::rq_target(collide::rqtStatic|collide::rqtObject|collide::rqtObstacle),obstruction,&npc))return {};
    std::optional<ShotPermit> captured;
    const bool exact=native_guest_host_runtime::with_managed_projectile_member(best->lease,[&](auto& registry,const CActor& guest,
        const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
        const auto& frame=best->frame;std::optional<StockRayHit> hit;
        if(!lease.same_lifetime(best->lease)||!sensory_current(frame)||!exact_frame_body(guest,entity,pose,solved,frame)||
           !stock_ray_geometry(guest,origin,direction,hit)||!hit||hit->range!=best->hit.range||hit->bone!=best->hit.bone||
           !attention(npc,guest,entity,pose,solved,frame)||!registry.managed_projectile_ready(guest,pose,solved.step))return;
        captured=ShotPermit{frame.epoch,pose.birth,incarnation,Device.dwTimeGlobal,pose.native_client,pose.id,npc.ID(),weapon.ID()};
    });
    if(!exact||!captured||!allowed_world()||!idle(npc)||Level().Objects.net_Find(source_id)!=&npc||
       Level().Objects.net_Find(weapon_id)!=&weapon||native::connection_epoch()!=captured->epoch||source_incarnation(npc)!=incarnation)return {};
    return captured;
}
std::optional<ShotPermit> fire_parameter_proof(CAI_Stalker& npc,CWeaponMagazined& weapon){
    if(!stock_ready(npc,weapon))return {};
    Fvector origin{},direction{};npc.g_fireParams(&weapon,origin,direction);
    return actual_ray(npc,weapon,origin,direction);
}
#endif
}
float schedule_scale(const CCustomMonster& npc,float stock) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    // The pinned CGameObject scheduler uses camera distance / 200. Keep its
    // exact result unless a closer verified guest is near this living
    // native NPC. Private CActors never enter CCustomMonster's override.
    const auto view=managed_alife_proximity::availability_owner_view;
    if(!view||!std::isfinite(stock)||stock<=0.f)return stock;
    try{
        const auto generation=managed_alife_proximity::availability_era().load(std::memory_order_acquire);
        if(view->availability_generation!=generation||!view->fresh(view->scope,Clock::now())||
           !npc.Local()||!npc.g_Alive()||!npc.getReady()||npc.getDestroy()||!npc.is_spawned()||!_valid(npc.Position()))return stock;
        float best=stock;
        for(std::size_t n=0;n<view->count;++n){
            const auto value=npc.Position().distance_to(view->positions[n])/200.f;
            if(value<best)best=value;
        }
        // No registry work for an NPC whose actual next interval cannot
        // change: stock scales >= 1 already clamp to the scheduler maximum.
        if(best>=stock||best>=1.f||!allowed_world())return stock;
        const auto source=campaign_native::HostAgentSource::bind(*g_actor);
        if(!source||!(view->scope==managed_alife_proximity::scope(source->sim)))return stock;
        auto* live=smart_cast<CCustomMonster*>(Level().Objects.net_Find(npc.ID()));
        if(live!=&npc)return stock;
        const auto* row=source->sim.objects().object(npc.ID(),true);
        if(!row||!row->m_bALifeControl||!row->m_bOnline||source->host.ID_to_entity(npc.ID())!=row||
           !managed_alife_proximity::creature(*row)||!source->birth(*live,live->cast_stalker()!=nullptr))return stock;
        if(view->availability_generation==managed_alife_proximity::availability_era().load(std::memory_order_acquire)&&view->fresh(view->scope,Clock::now()))return best;
    }catch(...){}
#else
    (void)npc;
#endif
    return stock;
}
void clear() noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    sensory_hints.clear();
#endif
}
void refresh_owner_frame() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    clear();try{
        if(!allowed_world()){managed_alife_proximity::clear();return;}
        // A complete actual native body cohort feeds both the read-only
        // sights and independently reborrowed stock firearm/melee receipts.
        // No singular first-owner attack hint remains.
        std::vector<Frame> collected;bool malformed=false;
        managed_alife_proximity::Frame proximity{};
        static_assert(managed_alife_proximity::capacity==bootstrap::max_managed_guests,"actual CoP cohort size");
        if(const auto source=campaign_native::HostAgentSource::bind(*g_actor)){
            const auto* story=source->sim.graph().actor();
            if(story&&story->ID==g_actor->ID()&&story->owner==&source->local&&story->m_bOnline&&story->m_bALifeControl&&
               source->sim.objects().object(story->ID,true)==story){
                proximity.scope=managed_alife_proximity::scope(source->sim);proximity.at=Clock::now();
            }
        }

        const bool complete=native_guest_host_runtime::visit_managed_sensory_party_ai([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease&,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
            const auto seed=managed_relation::source(entity);
            if(!seed||!managed_relation::matches(guest,*seed)||collected.size()>=bootstrap::max_managed_guests){malformed=true;return;}
            const Frame frame{pose,seed->profile.c_str(),seed->specific.c_str(),seed->community,seed->rank,seed->reputation,
                native::connection_epoch(),solved.step,g_pGameLevel,pSettings,Clock::now()};
            if(!exact_frame_body(guest,entity,pose,solved,frame)){malformed=true;return;}
            const auto& foot=guest.Position();
            if(proximity.scope.valid()&&_valid(foot)&&std::abs(foot.x)<=100000.f&&std::abs(foot.y)<=100000.f&&std::abs(foot.z)<=100000.f&&
               Level().ObjectSpace.GetBoundingVolume().contains(foot)&&
               pose.body.position==std::array<std::int32_t,3>{std::int32_t(std::lround(foot.x*100.f)),
                   std::int32_t(std::lround(foot.y*100.f)),std::int32_t(std::lround(foot.z*100.f))}&&
               proximity.count<proximity.positions.size())proximity.positions[proximity.count++]=foot;

            auto* form=dynamic_cast<CCF_Skeleton*>(guest.GetCForm());
            if(!form||form->Owner()!=static_cast<const IGameObject*>(&guest)||!guest.Visual()->dcast_PKinematics()){malformed=true;return;}
            form->OXRMP_RefreshManagedProjectile(pose.birth,solved.step,Device.dwFrame);
            collected.push_back(frame);
        });
        if(complete&&!malformed&&proximity.count==collected.size()&&proximity.count&&
           allowed_world()&&proximity.scope==managed_alife_proximity::scope(ai().alife())){
            proximity.world_classes=managed_alife_proximity::capture_world_types();
            proximity.retail_artifact_keep=managed_artifact_stock::retail_source_current();
            managed_alife_proximity::publish(proximity); // actual same-native cohort; no stock state mutation
        }else{
            // The complete-census proof is revoked before any subsequent
            // source-script/AI geometry consumer in this owner frame. A
            // different partly admitted member cannot erase another
            // authenticated body's positive stock streaming distance.
            managed_alife_proximity::clear_complete();
            managed_alife_proximity::Frame present{};
            present.scope=proximity.scope;present.at=Clock::now();
            std::array<u16,bootstrap::max_managed_guests> ids{};
            bool duplicate=false;
            const bool read=present.scope.valid()&&allowed_world()&&native_guest_host_runtime::visit_remote_alife_presence(
                [&](const CActor& guest,const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,
                    const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
                    if(!lease.alive()||present.count>=present.positions.size()||
                       std::find(ids.begin(),ids.begin()+present.count,pose.id)!=ids.begin()+present.count){
                        duplicate=true;return;
                    }
                    const auto seed=managed_relation::source(entity);
                    if(!seed||!managed_relation::matches(guest,*seed))return;
                    const Frame frame{pose,seed->profile.c_str(),seed->specific.c_str(),seed->community,seed->rank,seed->reputation,
                        native::connection_epoch(),solved.step,g_pGameLevel,pSettings,Clock::now()};
                    if(!exact_frame_body(guest,entity,pose,solved,frame))return;
                    const auto& foot=guest.Position();
                    if(!_valid(foot)||std::abs(foot.x)>100000.f||std::abs(foot.y)>100000.f||std::abs(foot.z)>100000.f||
                       !Level().ObjectSpace.GetBoundingVolume().contains(foot)||
                       !(pose.body.position==std::array<std::int32_t,3>{std::int32_t(std::lround(foot.x*100.f)),
                           std::int32_t(std::lround(foot.y*100.f)),std::int32_t(std::lround(foot.z*100.f))}))return;
                    ids[present.count]=pose.id;present.positions[present.count++]=foot;
                });
            if(read&&!duplicate&&present.count&&allowed_world()&&present.scope==managed_alife_proximity::scope(ai().alife())){
                present.world_classes=managed_alife_proximity::capture_world_types();
                present.retail_artifact_keep=managed_artifact_stock::retail_source_current();
                managed_alife_proximity::publish_availability(present); // no complete sensory grant or projectile refresh
            }else managed_alife_proximity::clear_availability();
        }
        if(complete&&!malformed&&!collected.empty())sensory_hints=std::move(collected);
    }catch(...){clear();managed_alife_proximity::clear();}
#endif
}
namespace {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
bool sensory_current(const Frame& f){
    const auto now=Clock::now();
    return now>=f.at&&now-f.at<std::chrono::milliseconds(250)&&allowed_world()&&f.epoch==native::connection_epoch()&&
        f.level==g_pGameLevel&&f.settings==pSettings;
}
bool sensory_near(const CCustomMonster& npc){
    if(sensory_hints.empty()||sensory_hints.size()>bootstrap::max_managed_guests||!_valid(npc.Position()))return false;
    bool nearby=false;
    for(const auto& f:sensory_hints){
        if(!sensory_current(f))return false;
        const auto& p=f.actor.body.position;const auto approx=Fvector().set(p[0]*.01f,p[1]*.01f,p[2]*.01f);
        if(npc.Position().distance_to_sqr(approx)<=26.f*26.f)nearby=true;
    }
    return nearby;
}
struct VisualCandidate{policy::SightRank rank;Fvector point;Fvector intersection;bool blocked{},focused{},provoked{};};
std::optional<VisualCandidate> candidate(const CCustomMonster& npc,const Frame& f,const policy::Vec& intersection,const Fvector& point,bool hostile){
    const auto hit=vector(intersection);
    if(!_valid(hit)||!_valid(point)||!_valid(npc.eye_matrix.c))return {};
    const policy::SightRank rank{f.actor.member,double(npc.eye_matrix.c.distance_to_sqr(hit)),hostile};
    if(!policy::valid(rank))return {};
    return VisualCandidate{rank,point,hit};
}
template<class Probe>std::optional<VisualCandidate> select_sensory_candidate(CCustomMonster& npc,Probe&& probe){
    if(!sensory_near(npc)||!_valid(npc.eye_matrix.c))return {};
    const auto frames=sensory_hints;const auto eye=npc.eye_matrix.c;
    const auto same_eye=[&]{return _valid(npc.eye_matrix.c)&&npc.eye_matrix.c.x==eye.x&&npc.eye_matrix.c.y==eye.y&&npc.eye_matrix.c.z==eye.z;};
    std::vector<VisualCandidate> candidates;
    // Every actual current body must be matched to the same captured frame,
    // even if its own relationship or visibility does not qualify.
    auto visit=[&](auto&& examine){
        std::array<bool,bootstrap::max_managed_guests> seen{};bool malformed=false;
        const bool complete=native_guest_host_runtime::visit_managed_sensory_party_ai([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
            std::size_t n=0;
            while(n<frames.size()&&!native_guest_actor::same_identity(frames[n].actor,pose))++n;
            if(n>=frames.size()||seen[n]||!same_eye()||!sensory_current(frames[n])||
               !exact_frame_body(guest,entity,pose,solved,frames[n])){malformed=true;return;}
            seen[n]=true;
            if(!examine(guest,entity,lease,pose,solved,frames[n]))malformed=true;
        });
        if(!complete||malformed||!same_eye()||sensory_hints.size()!=frames.size())return false;
        for(std::size_t i=0;i<frames.size();++i)if(!seen[i]||!sensory_current(sensory_hints[i])||
            !native_guest_actor::same_identity(sensory_hints[i].actor,frames[i].actor)||sensory_hints[i].step!=frames[i].step||
            sensory_hints[i].at!=frames[i].at)return false;
        return true;
    };
    if(!visit([&](const auto& guest,const auto& entity,const auto& lease,const auto& pose,const auto& solved,const Frame& f){
        const auto actual=probe(guest,entity,lease,pose,solved,f);if(actual)candidates.push_back(*actual);return true;
    })||candidates.empty())return {};
    // The ordinary world RayPick already checked public obstacles. Private
    // actors are deliberately absent from that space, so reject a candidate
    // ray covered by another exact private skeleton, rather than looking
    // through the nearer companion. No new spatial registration or target.
    if(frames.size()>1&&!visit([&](const CActor& guest,const auto&,const auto&,const auto& pose,const auto&,const Frame&){
        auto* form=dynamic_cast<CCF_Skeleton*>(guest.GetCForm());auto* rig=guest.Visual()?guest.Visual()->dcast_PKinematics():nullptr;
        if(!form||!rig||form->Owner()!=static_cast<const IGameObject*>(&guest))return false;
        for(auto& c:candidates){
            if(c.blocked||c.rank.member==pose.member)continue;
            Fvector direction;direction.sub(c.intersection,eye);const float distance=direction.magnitude();
            if(!_valid(direction)||!std::isfinite(distance)||distance<=EPS_L)return false;
            direction.mul(1.f/distance);
            collide::rq_results hits;
            const collide::ray_defs ray(eye,direction,distance,CDB::OPT_ONLYNEAREST,collide::rqtObject);
            if(!form->_RayQuery(ray,hits))continue;
            if(hits.r_count()!=1)return false;
            const auto& hit=*hits.r_begin();
            if(hit.O!=static_cast<const IGameObject*>(&guest)||hit.element<0||std::uint32_t(hit.element)>=rig->LL_BoneCount()||
               !rig->LL_GetBoneVisible(u16(hit.element))||!std::isfinite(hit.range)||hit.range<=0.f||hit.range>distance)return false;
            c.blocked=true;
        }
        return true;
    }))return {};
    const VisualCandidate* best=nullptr;
    for(const auto& c:candidates)if(!c.blocked&&(!best||
        (c.provoked!=best->provoked?c.provoked:(c.focused!=best->focused?c.focused:policy::better(c.rank,best->rank)))))best=&c;
    return best?std::optional<VisualCandidate>(*best):std::nullopt;
}
template<class Probe>std::optional<Fvector> select_sensory_point(CCustomMonster& npc,Probe&& probe){
    const auto selected=select_sensory_candidate(npc,[&](const auto& guest,const auto& entity,const auto&,const auto& pose,const auto& solved,const Frame& frame){
        return probe(guest,entity,pose,solved,frame);
    });
    return selected?std::optional<Fvector>(selected->point):std::nullopt;
}
bool cohort_stalker_sight(CAI_Stalker& npc,Fvector& point,policy::Purpose purpose=policy::Purpose::stock_sight){
    if(!sensory_near(npc)||!idle(npc,purpose))return false;
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    const auto epoch=native::connection_epoch();
    const auto incarnation=source?stalker_sight_incarnation(npc,*source,purpose,epoch):0;if(!incarnation)return false;
    const auto id=npc.ID();
    const auto result=select_sensory_point(npc,[&](const CActor& guest,const CSE_ALifeCreatureActor& entity,const auto& pose,const auto& solved,const Frame& frame){
        bool hostile=false;const auto hit=attention(npc,guest,entity,pose,solved,frame,purpose,&hostile);
        return hit?candidate(npc,frame,*hit,vector(*hit),hostile):std::optional<VisualCandidate>{};
    });
    if(!result||!allowed_world()||Level().Objects.net_Find(id)!=&npc||!idle(npc,purpose)||epoch!=native::connection_epoch())return false;
    const auto proof=campaign_native::HostAgentSource::bind(*g_actor);
    if(!proof||stalker_sight_incarnation(npc,*proof,purpose,epoch)!=incarnation)return false;
    point=*result;return _valid(point);
}
bool look_current(CAI_Stalker& npc,Fvector& point,policy::Purpose purpose) noexcept{
    try{
        if(purpose==policy::Purpose::stock_sight)return cohort_stalker_sight(npc,point);
        return cohort_stalker_sight(npc,point,purpose);
    }catch(...){return false;}
}
#endif
}
bool look(CAI_Stalker& npc,Fvector& point) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return look_current(npc,point,policy::Purpose::hostile_action);
#else
    (void)npc;(void)point;return false;
#endif
}
bool sight_look(CAI_Stalker& npc,Fvector& point) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return look_current(npc,point,policy::Purpose::stock_sight);
#else
    (void)npc;(void)point;return false;
#endif
}
bool patrol_sight_look(CAI_Stalker& npc,Fvector& point) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        const auto walking=[&]{return stock_alife_action(npc,true,true)&&
            npc.movement().movement_type()==MonsterSpace::eMovementTypeWalk&&
            !npc.movement().detail().path().empty()&&!npc.animation_movement_controlled();};
        if(!walking()||!look_current(npc,point,policy::Purpose::stock_sight))return false;
        return walking(); // stock exact task path must remain current
    }catch(...){return false;}
#else
    (void)npc;(void)point;return false;
#endif
}
WeaponGoal weapon_goal(CAI_Stalker& npc,CInventoryItem* item) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        Fvector point{};if(!look(npc,point))return WeaponGoal::none;
        auto* weapon=stock_managed_weapon(npc,item);if(!weapon)return WeaponGoal::none;
        if(fire_parameter_proof(npc,*weapon))return WeaponGoal::fire;
        return WeaponGoal::ready;
    }catch(...){return WeaponGoal::none;}
#else
    (void)npc;(void)item;return WeaponGoal::none;
#endif
}
bool permit_trigger(CAI_Stalker& npc,CInventoryItem* item) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        // A new ordinary stock action is allowed without OXRMP checks. It is
        // only called at the genuine stock CMD_START site, not during an old
        // pending managed shot. The stock member safety check still runs.
        if(!npc.OXRMP_ManagedWeaponThreat())return true;
        // A stock MT worker with no owner-frame hint must never access the
        // private role or write a managed weapon permit. The marked NPC's
        // next real UpdateCL runs this object handler synchronously.
        if(!owned_threat(npc))return false;
        Fvector point{};if(!look(npc,point))return false;
        auto* weapon=stock_managed_weapon(npc,item);if(!weapon)return false;
        const auto proof=fire_parameter_proof(npc,*weapon);if(!proof)return false;
        return weapon->OXRMP_ManagedFire(*proof);
    }catch(...){return false;}
#else
    (void)npc;(void)item;return true;
#endif
}
bool permit_stock_shot(CWeaponMagazined& weapon,const ShotPermit& permit,const Fvector& origin,const Fvector& direction) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!permit.active())return true; // ordinary solo and host gunfire unchanged
        if(permit.spent||u32(Device.dwTimeGlobal-permit.issued)>250||sensory_hints.empty()||native::connection_epoch()!=permit.epoch)return false;
        auto* npc=smart_cast<CAI_Stalker*>(weapon.H_Parent());
        if(!npc||npc->ID()!=permit.npc||weapon.ID()!=permit.weapon||!owned_threat(*npc))return false;
        Fvector point{};if(!look(*npc,point)||stock_managed_weapon(*npc,&weapon)!=&weapon||!stock_ready(*npc,weapon))return false;
        const auto live=actual_ray(*npc,weapon,origin,direction);
        return live&&live->same_source(permit)&&live->incarnation==permit.incarnation&&live->native_client==permit.native_client;
    }catch(...){return false;}
#else
    (void)weapon;(void)permit;(void)origin;(void)direction;return true;
#endif
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace {
std::uint64_t monster_incarnation(CBaseMonster& monster,MeleeSpecies kind,const campaign_native::HostAgentSource& source){
    const auto epoch=native::connection_epoch();
    return epoch?managed_melee_species_native::source_incarnation(monster,kind,source,epoch,native::campaign_level()):0;
}
std::uint64_t monster_incarnation(CBaseMonster& monster,MeleeSpecies kind){
    if(!g_actor)return 0;
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    return source?monster_incarnation(monster,kind,*source):0;
}
std::uint64_t notice_incarnation(CBaseMonster& monster,const campaign_native::HostAgentSource& source,std::uint64_t epoch){
    const auto cls=monster.GetClassId();
    // A real psydog and the transient phantom are distinct stock native
    // owners. Never create an independent canonical phantom target.
    if(typeid(monster)==typeid(CPsyDogPhantom)||cls==CLSID_AI_DOG_PSY_PHANTOM||cls==xray::make_clsid("SM_DOG_F"))return 0;
    if(typeid(monster)==typeid(CAI_Bloodsucker)){
        auto& b=static_cast<CAI_Bloodsucker&>(monster);
        if(!b.can_be_seen()||b.is_drag_anim_jump()||b.is_animated())return 0;
    }
    if(typeid(monster)==typeid(CController)&&static_cast<CController&>(monster).HasUnderControl())return 0;
    if(typeid(monster)==typeid(CBurer)&&!static_cast<CBurer&>(monster).need_shotmark())return 0;
    if(const auto direct=current_incarnation(monster,false,source,epoch))return direct;
    const auto kind=managed_melee_species_native::ready(monster);
    if(kind)if(const auto proof=managed_melee_species_native::source_incarnation(monster,*kind,source,epoch,native::campaign_level()))return proof;
    // These canonical CoP script-factory aliases have exact actual C++
    // source classes, but no ordinary managed melee admission. Only a
    // current visible idle stock look can reborrow their real CSE; no psy
    // attack, grab, leap, telekinesis, special animation or memory target.
    const bool native_alias=(typeid(monster)==typeid(CPseudoGigant)&&cls==xray::make_clsid("SM_GIANT"))||
        (typeid(monster)==typeid(CChimera)&&cls==xray::make_clsid("SM_CHIMS"))||
        (typeid(monster)==typeid(CBurer)&&cls==xray::make_clsid("SM_BURER"))||
        (typeid(monster)==typeid(CController)&&cls==xray::make_clsid("SM_CONTR"))||
        (typeid(monster)==typeid(CAI_Bloodsucker)&&cls==xray::make_clsid("SM_BLOOD"))||
        (typeid(monster)==typeid(CPsyDog)&&cls==xray::make_clsid("SM_DOG_P"));
    if(!native_alias||!managed_npc_fire_stock::configured_class(monster,cls))return 0;
    const auto* cse=dynamic_cast<const CSE_ALifeMonsterBase*>(source.host.ID_to_entity(monster.ID()));
    if(!cse||cse->m_tClassID!=cls||!cse->m_bALifeControl||!cse->m_bOnline||!cse->g_Alive()||
       cse->owner!=&source.local||source.sim.objects().object(monster.ID(),true)!=cse||
       !campaign_native::HostAgentSource::census_entity(*cse,AgentKind::mutant))return 0;
    return canonical_incarnation(monster,false,source,epoch); // read-only native birth
}
thread_local std::uint64_t melee_serial{};
}
#endif
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace {
// Transient numeric target + exact transport lease. No retained CActor or
// NPC pointer; every strike must independently reborrow its own native role.
struct SelectedThreat {
    observer_control::Lease lease;
    native_guest_actor::Observation pose;
    Frame frame;
    MonsterThreat threat;
};
// Read only the single real sanitized native record. An ordinary hit,
// cleared record, or any same-frame overwrite cannot inherit the receipt.
std::uint64_t owned_hit_revision(const CBaseMonster& monster)noexcept{
    const auto& memory=monster.HitMemory;
    return memory.is_hit()&&memory.get_num_hits()==1&&!memory.get_last_hit_object()?memory.OXRMP_ManagedHitRevision():0;
}
std::optional<SelectedThreat> select_monster_threat(CBaseMonster& monster){
    if(!sensory_near(monster))return {};
    if(!monster.g_Alive()||!monster.getReady()||monster.getDestroy()||monster.H_Parent()||monster.GetScriptControl()||
       !monster.StateMan||monster.EnemyMan.get_enemy()||monster.memory().enemy().selected()||
       monster.hear_dangerous_sound||monster.hear_interesting_sound||monster.PPhysicsShell()||!monster.Visual()||!monster.GetCForm())return {};
    const auto state=monster.StateMan->get_state_type();
    const bool rest=state==eStateRest_Idle||state==eStateRest_LookOpenPlace||state==eStateRest_WalkGraphPoint;
    // Real stock Hitted Hide/MoveOut is selected in lieu of an ordinary
    // enemy for sanitized null-attacker hits. Only the exact committed
    // private hit from a still visible hostile shooter may use the
    // existing ordinary point-only attack approach. Preserve Hitted_Home,
    // stock danger/special/other actual enemies and all scripted controls.
    const bool hit_reaction=state==eStateHitted_Hide||state==eStateHitted_MoveOut;
    if(!rest&&!hit_reaction)return {};
    const auto species=managed_melee_species_native::ready(monster);if(!species)return {};
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    const auto incarnation=source?monster_incarnation(monster,*species,*source):0;if(!incarnation)return {};
    const auto count=MONSTER_COMMUNITY::OXRMP_IndexCount();
    if(!count||!monster.monster_community||monster.monster_community->index()<0||std::size_t(monster.monster_community->index())>=count)return {};
    const auto source_id=monster.ID();const bool was_hit=monster.HitMemory.is_hit();
    const auto hit_revision=owned_hit_revision(monster);
    const auto provoked=managed_guest_contact_threat::current(native::connection_epoch(),native::campaign_level(),native::ground_generation(),source_id,incarnation,hit_revision);
    if(was_hit&&(!provoked||monster.HitMemory.get_num_hits()!=1||monster.HitMemory.get_last_hit_object()))return {};
    if(!policy::paid_hit_reaction(was_hit,hit_reaction,hit_revision,provoked?provoked->stock_hit_revision:0))return {};
    const auto same_hit_memory=[&](){
        if(monster.HitMemory.is_hit()!=was_hit||owned_hit_revision(monster)!=hit_revision||!monster.StateMan||monster.StateMan->get_state_type()!=state||
           monster.hear_dangerous_sound||monster.hear_interesting_sound||monster.memory().enemy().selected())return false;
        if(!was_hit)return true;
        const auto* current=managed_guest_contact_threat::current(native::connection_epoch(),native::campaign_level(),native::ground_generation(),source_id,incarnation,hit_revision);
        return current&&current->stock_hit_revision==hit_revision;
    };
    std::vector<SelectedThreat> candidates;
    // A complete read-only native cohort: direct stock view/geometry plus
    // occlusion by nearer private skeletons. Current exact path focus takes
    // priority over a nearby competing body, preventing per-frame retargets.
    const auto selected=select_sensory_candidate(monster,[&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
        const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,
        const Frame& frame)->std::optional<VisualCandidate>{
        if(!exact_frame_body(guest,entity,pose,solved,frame))return {};
        const auto seed=managed_relation::monster_source(entity);
        if(!seed||!managed_relation::monster_matches(guest,*seed)||!monster.EnemyMan.is_enemy(&guest))return {};
        if(!_valid(guest.Position()))return {};
        const policy::IdleFacts facts{true,true,true,true,true,true,true,true};
        const auto visible=direct_guest_view(monster,guest,facts,8.);if(!visible)return {};
        const auto kind=*species;const bool attack=managed_melee_species_native::engage(monster,kind,guest.Position());
        // Preserve the exact flesh retreat fallback; no invented danger score.
        const bool retreat=kind==MeleeSpecies::flesh&&!attack;
        if(!attack&&!retreat)return {};
        const bool paid_contact=managed_guest_contact_threat::preferred(frame.epoch,native::campaign_level(),pose.world,source_id,incarnation,lease,pose,hit_revision);
        // Never retarget an in-flight animation to a different shooter.
        // Uncertain or non-engageable Hitted paths stay with the stock FSM.
        const auto& previous=monster.OXRMP_MeleeIntent();
        if(was_hit&&(!paid_contact||retreat||(previous.active()&&(previous.key.birth!=pose.birth||previous.key.client!=pose.native_client||previous.key.guest!=pose.id))))return {};
        const auto vertex=guest.ai_location().level_vertex_id();const auto& graph=ai().level_graph();
        if(!graph.valid_vertex_id(vertex)||!graph.inside(vertex,guest.Position())||!monster.control().path_builder().accessible(vertex))return {};
        const bool focus=!retreat&&monster.OXRMP_ManagedAttackFocus(frame.epoch,pose.birth);
        const float distance=monster.Position().distance_to(guest.Position());
        const float range=focus?monster.MeleeChecker.get_min_distance():monster.MeleeChecker.OXRMP_ManagedInitialMin();
        const float maximum=focus?monster.MeleeChecker.get_max_distance():monster.MeleeChecker.OXRMP_ManagedInitialMax();
        if(!std::isfinite(distance)||distance>16.f||!range_valid(range,maximum))return {};
        auto ranked=candidate(monster,frame,*visible,guest.Position(),true);if(!ranked)return {};
        ranked->focused=focus;
        ranked->provoked=!previous.active()&&paid_contact;
        candidates.push_back({lease,pose,frame,{guest.Position(),vertex,retreat,distance<=range||
            (kind!=MeleeSpecies::blind_dog&&kind!=MeleeSpecies::zombie&&monster.ai_location().level_vertex_id()==vertex),{},distance,kind,frame.epoch,pose.birth,hit_revision}});
        return ranked;
    });
    if(!selected||!allowed_world()||Level().Objects.net_Find(source_id)!=&monster||monster.EnemyMan.get_enemy()||monster.GetScriptControl()||!same_hit_memory())return {};
    const auto selected_source=campaign_native::HostAgentSource::bind(*g_actor);
    if(!selected_source||monster_incarnation(monster,*species,*selected_source)!=incarnation)return {};
    std::optional<SelectedThreat> target;
    for(const auto& c:candidates)if(c.pose.member==selected->rank.member){if(target)return {};target=c;}
    if(!target)return {};
    // End the cohort's read-only owner borrow BEFORE entering the exact
    // selected receipt lane. No nested owner frame, no first-row fallback.
    bool resolved=false;
    const bool current=native_guest_host_runtime::with_managed_melee_member(target->lease,[&](auto& registry,const CActor& guest,
        const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,const native_guest_actor::Observation& pose,
        const guest_motion::SolvedBody& solved){
        const auto& frame=target->frame;
        if(!lease.same_lifetime(target->lease)||!exact_frame_body(guest,entity,pose,solved,frame)||
           !native_guest_actor::same_identity(target->pose,pose)||!(target->pose.body==pose.body)||target->pose.pitch!=pose.pitch||
           !sensory_current(frame)||monster.EnemyMan.get_enemy()||monster.GetScriptControl()||!same_hit_memory())return;
        if((was_hit||selected->provoked)&&!managed_guest_contact_threat::preferred(
           frame.epoch,native::campaign_level(),pose.world,source_id,incarnation,lease,pose,hit_revision))return;
        if(selected->provoked&&monster.OXRMP_MeleeIntent().active())return;
        auto& actual=target->threat;
        const auto seed=managed_relation::monster_source(entity);
        const auto& foot=guest.Position();
        const auto& graph=ai().level_graph();
        if(!seed||!managed_relation::monster_matches(guest,*seed)||!monster.EnemyMan.is_enemy(&guest)||
           !graph.valid_vertex_id(actual.vertex)||actual.vertex!=guest.ai_location().level_vertex_id()||
           !graph.inside(actual.vertex,foot)||!monster.control().path_builder().accessible(actual.vertex)||
           !_valid(foot)||foot.x!=actual.foot.x||foot.y!=actual.foot.y||foot.z!=actual.foot.z)return;
        const bool engage=managed_melee_species_native::engage(monster,*species,foot);
        const bool retreat_now=*species==MeleeSpecies::flesh&&!engage;
        if(retreat_now!=actual.retreat||(!engage&&!retreat_now))return;
        // Same AI vertex stops stock approach, never authorizes a strike.
        // Initial minimum and original adaptive maximum stay per exact focus.
        const bool focus=!actual.retreat&&monster.OXRMP_ManagedAttackFocus(frame.epoch,pose.birth);
        const float distance=monster.Position().distance_to(guest.Position());
        const float range=focus?monster.MeleeChecker.get_min_distance():monster.MeleeChecker.OXRMP_ManagedInitialMin();
        const float maximum=focus?monster.MeleeChecker.get_max_distance():monster.MeleeChecker.OXRMP_ManagedInitialMax();
        if(!std::isfinite(distance)||distance!=actual.distance||!range_valid(range,maximum)||focus!=selected->focused)return;
        const auto& previous=monster.OXRMP_MeleeIntent();
        if(!actual.retreat&&distance>EPS_L&&(distance<range||(focus&&previous.active()&&distance<=maximum))){
            u64 role{};
            if(registry.managed_melee_role(guest,pose,solved.step,role)){
                const MeleeKey key{frame.epoch,pose.birth,incarnation,role,pose.native_client,pose.id,monster.ID(),*species};
                const bool continuing=focus&&previous.active()&&previous.key.same(key);
                if(key.active()&&strike_reach(distance,range,maximum,continuing)){
                    actual.melee=key;actual.close=true;
                }
            }
        }
        resolved=true; // exact selected lease, pose and native solver sample
    });
    if(!current||!resolved||!allowed_world()||Level().Objects.net_Find(source_id)!=&monster||monster.EnemyMan.get_enemy()||monster.GetScriptControl()||!same_hit_memory())return {};
    const auto final_source=campaign_native::HostAgentSource::bind(*g_actor);
    if(!final_source||monster_incarnation(monster,*species,*final_source)!=incarnation)return {};
    return target;
}
}
#endif
bool monster_threat(CBaseMonster& monster,MonsterThreat& out) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        const auto selected=select_monster_threat(monster);if(!selected)return false;
        out=selected->threat;return true;
    }catch(...){return false;}
#else
    (void)monster;(void)out;return false;
#endif
}

// Original Pseudogigant special action has its own cooldown/range and
// actual global animation controller; no stock EnemyMan or fake Actor().
// Initial selection may choose one visible hostile private owner. An active
// clip may ONLY reborrow that same numeric role, never select another body.
bool gigant_stomp_target(CPseudoGigant& giant,const MeleeKey* expected,StompTarget& out) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        out={};
        if(!sensory_near(giant))return false;
        const auto origin=managed_gigant_stomp::canonical(giant);if(!origin)return false;
        const auto idle_source=[&](){
            if(!allowed_world()||!giant.g_Alive()||giant.getDestroy()||giant.GetScriptControl()||giant.is_under_control()||
               giant.EnemyMan.get_enemy()||giant.memory().enemy().selected()||giant.HitMemory.is_hit()||giant.hear_dangerous_sound||giant.hear_interesting_sound||
               giant.com_man().ta_is_active()||giant.com_man().is_jumping()||giant.anim().has_override_animation()||!giant.StateMan)return false;
            const auto state=giant.StateMan->get_state_type();
            if(state!=eStateRest_Idle&&state!=eStateRest_LookOpenPlace&&state!=eStateRest_WalkGraphPoint)return false;
            // This is the stock special Threaten controller, not the
            // ordinary eWeak melee FSM. Its own native StateMan ability,
            // cooldown, facing and loaded range govern activation. In
            // particular a nonzero stock panic threshold never forbids
            // Threaten; requiring zero made the original CoP class inert.
            if(!expected)return !giant.control().is_captured_pure()&&!giant.animation_movement_controlled();
            auto* control=dynamic_cast<CControlThreaten*>(giant.control().get_capturer(ControlCom::eControlAnimation));
            return expected->active()&&expected->species==MeleeSpecies::gigant&&expected->epoch==origin->epoch&&
                expected->incarnation==origin->birth&&expected->npc==giant.ID()&&control&&control->is_active()&&
                control->OXRMP_ManagedTarget(*expected)&&giant.control().check_capturer(control,ControlCom::eControlDir);
        };
        if(!idle_source())return false;
        const auto count=MONSTER_COMMUNITY::OXRMP_IndexCount();
        if(!count||!giant.monster_community||giant.monster_community->index()<0||std::size_t(giant.monster_community->index())>=count)return false;
        const auto matches=[&](const native_guest_actor::Observation& pose){return !expected||
            (pose.id==expected->guest&&pose.birth==expected->birth&&pose.native_client==expected->client);};
        const auto hostile=[&](const CActor& guest,const CSE_ALifeCreatureActor& entity){
            const auto relation=managed_relation::monster_source(entity);
            // Original check_start_conditions(eControlThreaten) does not
            // query EnemyMan danger or home. Require an actual hostile
            // visible guest and the exact installed special start range;
            // ordinary melee still uses its separate conservative eWeak gate.
            return relation&&managed_relation::monster_matches(guest,*relation)&&giant.EnemyMan.is_enemy(&guest)&&
                !guest.GetOutfit()&&_valid(guest.Position())&&
                (expected||giant.OXRMP_ManagedStompRange(guest.Position())); // start-only stock interval; marker computes real impact distance
        };
        struct Pick {observer_control::Lease lease;native_guest_actor::Observation pose;Frame frame;Fvector point;};
        std::vector<Pick> candidates;
        const auto best=select_sensory_candidate(giant,[&](const CActor& guest,const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,const Frame& frame)->std::optional<VisualCandidate>{
            if(!matches(pose)||!exact_frame_body(guest,entity,pose,solved,frame)||!hostile(guest,entity))return {};
            const policy::IdleFacts facts{true,true,true,true,true,true,true,true};
            const auto visible=direct_guest_view(giant,guest,facts,26.);if(!visible)return {};
            const auto ranked=candidate(giant,frame,*visible,guest.Position(),true);if(!ranked)return {};
            candidates.push_back({lease,pose,frame,guest.Position()});return ranked;
        });
        if(!best||!idle_source())return false;
        const Pick* pick=nullptr;
        for(const auto& candidate:candidates)if(candidate.pose.member==best->rank.member){if(pick)return false;pick=&candidate;}
        if(!pick)return false;
        // Separately borrow the real native Strike owner, after the entire
        // sensory/occlusion cohort has unwound; no readiness from visuals.
        bool verified=false;
        const bool current=native_guest_host_runtime::with_managed_zone_member(pick->lease,[&](auto& registry,const CActor& guest,
            const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            u64 role{};
            if(!lease.same_lifetime(pick->lease)||!matches(pose)||!sensory_current(pick->frame)||
               !exact_frame_body(guest,entity,pose,solved,pick->frame)||!native_guest_actor::same_identity(pick->pose,pose)||
               !(pick->pose.body==pose.body)||pick->pose.pitch!=pose.pitch||!idle_source()||!hostile(guest,entity)||
               guest.Position().x!=pick->point.x||guest.Position().y!=pick->point.y||guest.Position().z!=pick->point.z||
               !registry.managed_gigant_stomp_role(guest,pose,solved.step,role))return;
            const MeleeKey key{origin->epoch,pose.birth,origin->birth,role,pose.native_client,pose.id,giant.ID(),MeleeSpecies::gigant};
            if(!key.active()||(expected&&!expected->same(key)))return;
            out={key,guest.Position()};verified=true;
        });
        const auto after=managed_gigant_stomp::canonical(giant);
        if(!current||!verified||!after||after->epoch!=origin->epoch||after->birth!=origin->birth||after->entity!=origin->entity||!idle_source()){
            out={};return false;
        }
        return true;
    }catch(...){out={};return false;}
#else
    (void)giant;(void)expected;out={};return false;
#endif
}

// The previous visible-only notice proof cannot be reused here: a genuine
// stock partial/invisible bloodsucker remains a living canonical AI source.
// Its exact original model is replicated by the complete native OY census;
// no local guessed transparency or visibility timer is introduced.
bool bloodsucker_visibility_distance(CAI_Bloodsucker& blood,float& distance) noexcept {
    distance=0.f;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!sensory_near(blood))return false;
        const auto epoch=native::connection_epoch();const auto id=blood.ID();
        const auto origin=[&]()->u64{
            if(!allowed_world()||typeid(blood)!=typeid(CAI_Bloodsucker)||!blood.g_Alive()||!blood.getReady()||blood.getDestroy()||
               blood.H_Parent()||blood.GetScriptControl()||blood.is_controlling()||blood.is_drag_anim_jump()||blood.is_animated()||blood.is_collision_off()||
               !blood.StateMan||typeid(*blood.StateMan)!=typeid(CStateManagerBloodsucker)||blood.EnemyMan.get_enemy()||blood.memory().enemy().selected()||
               blood.HitMemory.is_hit()||blood.hear_dangerous_sound||blood.hear_interesting_sound||blood.PPhysicsShell()||!blood.Visual()||!blood.GetCForm()||
               blood.control().is_captured_pure()||blood.com_man().ta_is_active()||blood.com_man().is_jumping()||
               blood.anim().has_override_animation()||blood.animation_movement_controlled()||Level().Objects.net_Find(id)!=&blood)return 0;
            const auto state=blood.StateMan->get_state_type();
            if(state!=eStateRest_Idle&&state!=eStateRest_LookOpenPlace&&state!=eStateRest_WalkGraphPoint)return 0;
            const auto host=campaign_native::HostAgentSource::bind(*g_actor);
            if(!host||epoch!=native::connection_epoch())return 0;
            const auto* cse=dynamic_cast<const CSE_ALifeMonsterBase*>(host->host.ID_to_entity(id));
            const auto cls=blood.GetClassId();
            if(!cse||!cse->m_bALifeControl||!cse->m_bOnline||!cse->g_Alive()||cse->m_tClassID!=cls)return 0;
            if(cls==CLSID_AI_BLOODSUCKER){
                if(!host->owns(blood,false)||!campaign_native::HostAgentSource::stock_entity(*cse,AgentKind::mutant))return 0;
            }else if(cls==xray::make_clsid("SM_BLOOD")){
                if(!managed_npc_fire_stock::script_pair(blood,cls,"CAI_Bloodsucker","se_monster.se_monster","bloodsucker_s")||
                   !campaign_native::HostAgentSource::census_entity(*cse,AgentKind::mutant))return 0;
            }else return 0;
            auto* support=blood.character_physics_support();auto* body=support&&support->movement()?support->movement()->PHCharacter():nullptr;
            if(!body||body->PhysicsRefObject()!=&blood||!body->CastAICharacter()||!body->b_exist||!body->get_body()||!body->dSpace()||body->IsFreezed()||
               body->RestrictionType()!=rtMonsterMedium)return 0;
            const auto& spatial=body->GetSpatialData();
            if(spatial.space!=&g_pGamePersistent->SpatialSpacePhysic||!spatial.node_ptr||
               (spatial.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC)return 0;
            return canonical_incarnation(blood,false,*host,epoch); // no getVisible()/can_be_seen() gate
        };
        const auto birth=origin();if(!birth)return false;
        const auto count=MONSTER_COMMUNITY::OXRMP_IndexCount();
        if(!count||!blood.monster_community||blood.monster_community->index()<0||std::size_t(blood.monster_community->index())>=count)return false;
        const auto selected=select_sensory_candidate(blood,[&](const CActor& guest,const CSE_ALifeCreatureActor& entity,const observer_control::Lease&,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,const Frame& frame)->std::optional<VisualCandidate>{
            if(!exact_frame_body(guest,entity,pose,solved,frame))return {};
            const auto relation=managed_relation::monster_source(entity);
            if(!relation||!managed_relation::monster_matches(guest,*relation)||!blood.EnemyMan.is_enemy(&guest)||!_valid(guest.Position()))return {};
            const policy::IdleFacts facts{true,true,true,true,true,true,true,true};
            const auto visible=direct_guest_view(blood,guest,facts,26.);if(!visible)return {};
            auto ranked=candidate(blood,frame,*visible,guest.Position(),true);if(!ranked)return {};
            // All guests see one canonical stock predator state; use the
            // nearest actually visible hostile body by the same native foot
            // distance the original selected enemy uses (not eye-to-bone).
            ranked->rank.squared=double(blood.Position().distance_to_sqr(guest.Position()));
            return policy::valid(ranked->rank)?ranked:std::nullopt;
        });
        if(!selected||!allowed_world()||epoch!=native::connection_epoch()||origin()!=birth)return false;
        const float actual=blood.Position().distance_to(selected->point);
        if(!std::isfinite(actual)||actual<0.f||actual>26.f)return false;
        distance=actual;return true;
    }catch(...){distance=0.f;return false;}
#else
    (void)blood;return false;
#endif
}

bool monster_notice(CBaseMonster& monster,Fvector& out) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!sensory_near(monster))return false;
        const auto epoch=native::connection_epoch();const auto id=monster.ID();
        // This is the ordinary stock standing look action, not an attack
        // or a new state. Existing selected targets, special controllers,
        // scripted animation/movement and stock path decisions take priority.
        auto idle_look=[&](){
            if(!monster.g_Alive()||!monster.getReady()||monster.getDestroy()||monster.H_Parent()||monster.GetScriptControl()||
               !monster.StateMan||monster.EnemyMan.get_enemy()||monster.memory().enemy().selected()||monster.HitMemory.is_hit()||
               monster.hear_dangerous_sound||monster.hear_interesting_sound||monster.PPhysicsShell()||!monster.Visual()||!monster.GetCForm()||
               !monster.getVisible()||monster.control().is_captured_pure()||monster.com_man().ta_is_active()||monster.com_man().is_jumping()||
               (monster.m_controlled&&monster.m_controlled->is_under_control())||monster.anim().has_override_animation()||
               monster.anim().m_tAction!=ACT_STAND_IDLE)return false;
            const auto state=monster.StateMan->get_state_type();
            return state==eStateRest_Idle||state==eStateRest_LookOpenPlace;
        };
        if(!idle_look())return false;
        const auto source=campaign_native::HostAgentSource::bind(*g_actor);
        const auto incarnation=source?notice_incarnation(monster,*source,epoch):0;if(!incarnation)return false;
        const auto* row=dynamic_cast<const CSE_ALifeMonsterBase*>(source->host.ID_to_entity(monster.ID()));
        if(!row||row->m_tClassID!=monster.GetClassId()||!row->m_bALifeControl||!row->m_bOnline||!row->g_Alive())return false;
        const auto count=MONSTER_COMMUNITY::OXRMP_IndexCount();
        if(!count||!monster.monster_community||monster.monster_community->index()<0||std::size_t(monster.monster_community->index())>=count)return false;
        const auto point=select_sensory_point(monster,[&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,const Frame& frame)->std::optional<VisualCandidate>{
            if(!exact_frame_body(guest,entity,pose,solved,frame))return {};
            const auto seed=managed_relation::monster_source(entity);
            if(!seed||!managed_relation::monster_matches(guest,*seed)||!monster.EnemyMan.is_enemy(&guest))return {};
            if(!_valid(guest.Position()))return {};
            const policy::IdleFacts facts{true,true,true,true,true,true,true,true};
            const auto visible=direct_guest_view(monster,guest,facts,24.);if(!visible)return {};
            const auto& foot=guest.Position();const auto delta=Fvector().sub(foot,monster.Position());
            if(!_valid(delta)||fis_zero(delta.x*delta.x+delta.z*delta.z))return {};
            return candidate(monster,frame,*visible,foot,true);
        });
        if(!point||!allowed_world()||epoch!=native::connection_epoch()||Level().Objects.net_Find(id)!=&monster||!idle_look())return false;
        const auto proof=campaign_native::HostAgentSource::bind(*g_actor);
        if(!proof||notice_incarnation(monster,*proof,epoch)!=incarnation)return false;
        out=*point;return true;
    }catch(...){return false;}
#else
    (void)monster;(void)out;return false;
#endif
}

bool stock_melee_marker(CBaseMonster& monster,const MeleeIntent& intent,const SAAParam& params) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        // The real global stock eAnimationHit marker is already consumed by
        // its per-playback ordinal. Reborrow actual live source, current
        // visibility and exact same durable role; no stale target pointer.
        const auto species=managed_melee_species_native::ready(monster);
        if(!intent.active()||!intent.same(monster.OXRMP_MeleeIntent())||!species||*species!=intent.key.species||
           monster.EnemyMan.get_enemy()||monster.GetScriptControl()||
           !std::isfinite(params.time)||params.time<0.f||params.time>1.f||!std::isfinite(params.hit_power)||
           params.hit_power<=0.f||params.hit_power>1000.f||!managed_projectile::valid_melee_impulse(params.impulse)||!std::isfinite(params.dist)||params.dist<=0.f||params.dist>6.f||
           !_valid(params.impulse_dir)||!fsimilar(params.impulse_dir.square_magnitude(),1.f,EPS_L))return false;
        for(const auto a:{params.foh.from_yaw,params.foh.to_yaw,params.foh.from_pitch,params.foh.to_pitch})
            if(!std::isfinite(a)||std::abs(a)>=PI_DIV_2)return false;
        const auto target=select_monster_threat(monster);if(!target)return false;
        const auto current=target->threat;
        if(!current.melee.same(intent.key))return false;
        const auto frame=target->frame;
        bool attempted=false,queued=false;
        const bool observed=native_guest_host_runtime::with_managed_melee_member(target->lease,[&](auto& registry,const CActor& guest,
            const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,const native_guest_actor::Observation& pose,
            const guest_motion::SolvedBody& solved){
            const auto& key=intent.key;u64 role{};
            if(!lease.same_lifetime(target->lease)||!sensory_current(frame)||!exact_frame_body(guest,entity,pose,solved,frame)||pose.id!=key.guest||pose.birth!=key.birth||pose.native_client!=key.client||entity.ID!=pose.id||
               !registry.managed_melee_role(guest,pose,solved.step,role)||role!=key.role||
               !intent.same(monster.OXRMP_MeleeIntent())||monster_incarnation(monster,key.species)!=key.incarnation||!allowed_world()||
               !managed_melee_species_native::engage(monster,key.species,guest.Position())||
               (current.stock_hit_revision&&(owned_hit_revision(monster)!=current.stock_hit_revision||!managed_guest_contact_threat::preferred(
                   key.epoch,native::campaign_level(),pose.world,key.npc,key.incarnation,lease,pose,current.stock_hit_revision)))||
               (!current.stock_hit_revision&&monster.HitMemory.is_hit()))return;
            const auto relation=managed_relation::monster_source(entity);
            if(!relation||!managed_relation::monster_matches(guest,*relation)||!monster.EnemyMan.is_enemy(&guest))return;
            Fvector delta;delta.sub(guest.Position(),monster.Position());
            if(!_valid(delta)||fis_zero(delta.square_magnitude()))return;
            attempted=true;
            // Original stock CControlAnimationBase::check_hit distance/FOH
            // with the actual current accepted native body, not an RPC value.
            if(delta.magnitude()>params.dist)return;
            float my_h,my_p,h,p;monster.Direction().getHP(my_h,my_p);delta.getHP(h,p);
            if(!std::isfinite(my_h)||!std::isfinite(my_p)||!std::isfinite(h)||!std::isfinite(p))return;
            const auto hy=angle_normalize(my_h+params.foh.from_yaw),ty=angle_normalize(my_h+params.foh.to_yaw);
            const auto hp=angle_normalize(my_p+params.foh.from_pitch),tp=angle_normalize(my_p+params.foh.to_pitch);
            if(angle_difference(hy,ty)>=PI||angle_difference(hp,tp)>=PI||!is_angle_between(h,hy,ty)||!is_angle_between(p,hp,tp))return;
            auto* rig=guest.Visual()?guest.Visual()->dcast_PKinematics():nullptr;
            if(!rig)return;
            const auto bone=rig->LL_GetBoneRoot(); // same actual target bone as stock CBaseMonster::HitEntity
            if(bone>=rig->LL_BoneCount()||bone>=64)return;
            Fvector direction;monster.XFORM().transform_dir(direction,params.impulse_dir);
            if(!_valid(direction)||fis_zero(direction.square_magnitude()))return;
            direction.normalize();
            if(melee_serial==UINT64_MAX)return;
            queued=registry.record_managed_melee(guest,pose,solved.step,++melee_serial,monster,intent,bone,
                rig->LL_GetData(bone).game_mtl_idx,params.hit_power,params.impulse,direction);
        });
        if(observed&&attempted){monster.sound().play(MonsterSound::eMonsterSoundAttackHit);monster.MeleeChecker.on_hit_attempt(queued);}
        return observed&&queued;
    }catch(...){return false;}
#else
    (void)monster;(void)intent;(void)params;return false;
#endif
}

}
