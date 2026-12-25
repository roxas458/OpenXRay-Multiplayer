#pragma once
#include "managed_ai_attention_hooks.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "oxrmp/managed_ai_attention.hpp"
#include "native_guest_host_runtime.hpp"
#include "host_agent_source.hpp"
#include "managed_relation_native.hpp"
#include "runtime_api.hpp"
#include "checkpoint_hooks.hpp"
#include "ai/stalker/ai_stalker.h"
#include "stalker_decision_space.h"
#include "stalker_planner.h"
#include "stalker_alife_planner.h"
#include "stalker_movement_manager_smart_cover.h"
#include "stalker_alife_actions.h"
#include "memory_manager.h"
#include "enemy_manager.h"
#include "visual_memory_manager.h"
#include "relation_registry.h"
#include "xrEngine/xr_collide_form.h"
#include <chrono>
#include <string>
#endif

namespace oxrmp::managed_ai_attention_native {
namespace {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace policy=managed_ai_attention;
using Clock=std::chrono::steady_clock;
struct Frame {native_guest_actor::Observation actor;std::string profile,specific;int community,rank,reputation;
    std::uint64_t epoch;const void* level;const void* settings;Clock::time_point at;};
// Only the real Level owner-frame can populate this thread-local hint. AI
// worker threads have no hint and do not touch the native runtime/Endpoint.
// This hint contains NO game object pointer and grants no live ownership.
thread_local std::optional<Frame> hint;
policy::Vec vec(const Fvector& v){return {v.x,v.y,v.z};}
Fvector vector(const policy::Vec& v){return Fvector().set(float(v[0]),float(v[1]),float(v[2]));}
bool allowed_world(){return native::is_host()&&native::shared_campaign()&&g_pGameLevel&&Level().Server&&Level().bReady&&g_actor&&g_actor->g_Alive()&&
    g_actor->getReady()&&!g_actor->getDestroy()&&Level().CurrentEntity()==g_actor&&Level().CurrentControlEntity()==g_actor&&!Device.Paused()&&!g_bRendering&&!runtime::campaign_actions_blocked()&&!checkpoints::travel_active()&&!native::ordinary_host_pending();}
bool idle(CAI_Stalker& npc){
    if(!npc.g_Alive()||!npc.getReady()||npc.getDestroy()||npc.H_Parent()||npc.GetScriptControl()||npc.IsTalking()||npc.IsTrading()||npc.GetTalkPartner()||npc.wounded()||
       npc.movement().mental_state()!=MonsterSpace::eMentalStateFree||npc.memory().enemy().selected())return false;
    auto& brain=npc.brain();
    if(!brain.initialized()||brain.current_action_id()!=StalkerDecisionSpace::eWorldOperatorALifePlanner)return false;
    auto* alife=dynamic_cast<CStalkerALifePlanner*>(&brain.current_action());
    return alife&&alife->initialized()&&alife->current_action_id()==StalkerDecisionSpace::eWorldOperatorALifeEmulation&&
        dynamic_cast<CStalkerActionNoALife*>(&alife->current_action());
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
std::optional<policy::Vec> attention(CAI_Stalker& npc,const CActor& guest,const CSE_ALifeCreatureActor& entity,
    const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,const Frame& frame){
    if(!native_guest_actor::same_identity(frame.actor,pose)||guest.ID()!=pose.id||entity.ID!=pose.id||&guest==g_actor||!guest.g_Alive()||
       pose.body.health==0||!solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||!guest.Visual()||!guest.GetCForm()||
       guest.spatial.node_ptr||!relation_current(guest,entity,frame)||!idle(npc))return {};
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    if(!source||!source->owns(npc,true))return {};
    // A prepared private native ID may have been used by some earlier
    // stock entity. Do not inherit its personal or per-character faction
    // goodwill; non-neutral historical ID data is an unresolved relation.
    if(npc.Community()==NO_COMMUNITY_INDEX||guest.Community()==NO_COMMUNITY_INDEX||npc.Rank()==NO_RANK||npc.Reputation()==NO_REPUTATION)return {};
    const RELATION_REGISTRY relations;
    if(relations.GetGoodwill(npc.ID(),guest.ID())!=NEUTRAL_GOODWILL||
       relations.GetCommunityGoodwill(npc.Community(),guest.ID())!=NEUTRAL_GOODWILL||
       relations.GetCommunityRelation(npc.Community(),guest.Community())>=NEUTRAL_GOODWILL)return {};
    // Exactly that companion's fixed native relation, never global Actor().
    const auto rel=npc.tfGetRelationType(&guest);
    if(rel!=ALife::eRelationTypeEnemy&&rel!=ALife::eRelationTypeWorstEnemy)return {};
    auto* form=dynamic_cast<CCF_Skeleton*>(guest.GetCForm());if(!form)return {};
    Fvector center{};guest.Center(center);const auto radius=guest.Radius();
    const auto& eye=npc.eye_matrix;const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
    if(!_valid(center)||!_valid(eye.c)||!_valid(eye.k)||!bounds.contains(center)||!bounds.contains(eye.c))return {};
    const auto range=double(npc.ffGetRange())*npc.memory().visual().current_state().m_max_view_distance;
    const policy::View view{vec(eye.c),vec(eye.k),npc.ffGetFov(),range};
    const policy::IdleFacts facts{allowed_world(),source->owns(npc,true),idle(npc),!npc.memory().enemy().selected(),!npc.GetScriptControl(),
        !npc.IsTalking()&&!npc.IsTrading()&&!npc.GetTalkPartner(),rel==ALife::eRelationTypeEnemy||rel==ALife::eRelationTypeWorstEnemy,
        native_guest_actor::same_identity(frame.actor,pose)&&guest.g_Alive()&&solved.step&&pose.body==solved.body};
    // The protected actor is intentionally absent from the ordinary spatial
    // index. Its actual stock skeleton CForm is intersected explicitly; this
    // never enrolls it in generic collision, enemy, or script memory lists.
    return policy::observe(facts,view,vec(center),radius,[&](const policy::Ray& ray)->std::optional<double>{
        collide::rq_results hits;const collide::ray_defs request(vector(ray.origin),vector(ray.direction),float(ray.range),CDB::OPT_ONLYNEAREST,collide::rqtObject);
        if(!form->_RayQuery(request,hits)||hits.r_count()!=1)return {};
        const auto& hit=*hits.r_begin();if(hit.O!=static_cast<const IGameObject*>(&guest)||hit.element<0)return {};
        return hit.range;
    },[&](const policy::Ray& ray,double distance){
        collide::rq_result obstruction{};
        return Level().ObjectSpace.RayPick(vector(ray.origin),vector(ray.direction),float(distance),
            collide::rq_target(collide::rqtStatic|collide::rqtObject|collide::rqtObstacle),obstruction,&npc);
    });
}
#endif
}
void clear() noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    hint.reset();
#endif
}
void refresh_owner_frame() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    clear();try{
        if(!allowed_world())return;
        std::optional<Frame> observed;
        const bool current=native_guest_host_runtime::visit_managed_attention([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease&,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(!solved.step||!(pose.body==solved.body)||!guest.g_Alive()||pose.body.health==0)return;
            const auto seed=managed_relation::source(entity);if(!seed||!managed_relation::matches(guest,*seed))return;
            observed=Frame{pose,seed->profile.c_str(),seed->specific.c_str(),seed->community,seed->rank,seed->reputation,
                native::connection_epoch(),g_pGameLevel,pSettings,Clock::now()};
        });
        if(current&&observed)hint=std::move(observed);
    }catch(...){clear();}
#endif
}
bool look(CAI_Stalker& npc,Fvector& point) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        const auto now=Clock::now();if(!hint||now<hint->at||now-hint->at>=std::chrono::milliseconds(250))return false;
        // Same owner thread, actual live world. No foreign thread reads.
        if(!allowed_world()||hint->epoch!=native::connection_epoch()||hint->level!=g_pGameLevel||hint->settings!=pSettings||!idle(npc))return false;
        const auto& p=hint->actor.body.position;
        const auto approx=Fvector().set(p[0]*.01f,p[1]*.01f,p[2]*.01f);
        if(npc.Position().distance_to_sqr(approx)>26.f*26.f)return false; // optimization only, not perception
        const auto frame=*hint;std::optional<policy::Vec> hit;
        const bool current=native_guest_host_runtime::visit_managed_attention([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease&,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){hit=attention(npc,guest,entity,pose,solved,frame);});
        if(!current||!hit||!allowed_world()||!idle(npc))return false;
        point=vector(*hit);return _valid(point);
    }catch(...){return false;}
#else
    (void)npc;(void)point;return false;
#endif
}
}
