#pragma once
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "ai/monsters/pseudogigant/pseudo_gigant.h"
#include "ai/monsters/pseudogigant/pseudogigant_state_manager.h"
#include "ai/monsters/control_threaten.h"
#include "object_factory.h"
#include "host_agent_source.hpp"
#include "campaign_native.hpp"
#include "bridge.hpp"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrPhysics/PHCharacter.h"
#include <cmath>
#include <cstdint>
#include <optional>
#include <typeinfo>
namespace oxrmp::managed_gigant_stomp {
// An immutable, owner-local observation of the original stand_kick_0 marker.
// Pointers are stored only as identity numbers; no borrowed object survives
// the native event. A queued receipt can only be reborrowed in this frame.
struct Source {
    u16 id{};std::uintptr_t object{},entity{};u64 epoch{},birth{},marker{};u32 frame{};
    Fvector point{};float kick{},range{};
    bool same(const Source& b)const noexcept{return id==b.id&&object==b.object&&entity==b.entity&&epoch==b.epoch&&
        birth==b.birth&&marker==b.marker&&frame==b.frame&&point.x==b.point.x&&point.y==b.point.y&&point.z==b.point.z&&kick==b.kick&&range==b.range;}
};
// Original CPseudoGigant::on_threaten_execute falloff. The stock attack's
// own radius/weak outer boundary is not replaced with the prop-shell radius.
inline std::optional<float> power(float kick,float range,float distance,bool jumping)noexcept{
    if(jumping||!std::isfinite(kick)||kick<=0.f||kick>1000.f||!std::isfinite(range)||range<=0.f||range>1000.f||
       !std::isfinite(distance)||distance<0.f||distance>=range)return {};
    float hit=kick-kick*distance/range;clamp(hit,0.f,1.f);
    return std::isfinite(hit)&&hit>0.f?std::optional<float>(hit):std::nullopt;
}
struct Origin {u64 epoch{},birth{};std::uintptr_t entity{};};
inline std::optional<Origin> canonical(CPseudoGigant& giant){
    if(!g_actor||!g_pGameLevel||!g_pGamePersistent||!native::is_host()||!native::shared_campaign()||!OnServer()||
       !IsGameTypeSingle()||!giant.g_Alive()||!giant.getReady()||giant.getDestroy()||giant.H_Parent()||giant.GetScriptControl()||
       giant.is_under_control()||!giant.StateMan||typeid(giant)!=typeid(CPseudoGigant)||typeid(*giant.StateMan)!=typeid(CStateManagerGigant)||
       giant.PPhysicsShell()||!giant.Visual()||!giant.GetCForm()||!_valid(giant.Position()))return {};
    const auto host=campaign_native::HostAgentSource::bind(*g_actor);
    const auto epoch=native::connection_epoch();const auto& scan=campaign_native::state();
    if(!host||!epoch||!scan.local_scan_complete||scan.epoch!=epoch||scan.level!=native::campaign_level())return {};
    const auto cls=giant.GetClassId();const auto birth=host->birth(giant,false);const auto row=scan.agents.slots.find(giant.ID());
    if(!birth||!scan.agents.same_birth(giant.ID(),birth)||row==scan.agents.slots.end()||!row->second.id||
       row->second.kind!=AgentKind::mutant||row->second.life!=AgentLife::alive||row->second.level!=scan.level||
       row->second.story!=giant.story_id()||!giant.cNameSect().c_str()||row->second.section!=section_id(giant.cNameSect().c_str()))return {};
    const auto* cse=dynamic_cast<const CSE_ALifeMonsterBase*>(host->host.ID_to_entity(giant.ID()));
    if(!cse||!cse->m_bALifeControl||!cse->m_bOnline||!cse->g_Alive()||cse->m_tClassID!=cls)return {};
    if(cls==CLSID_AI_GIANT){if(!host->owns(giant,false)||!campaign_native::HostAgentSource::stock_entity(*cse,AgentKind::mutant))return {};}
    else if(cls==xray::make_clsid("SM_GIANT")){
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
        const auto* section=giant.cNameSect().c_str();
        if(!section||!pSettings||!pSettings->section_exist(section)||!pSettings->line_exist(section,"class"))return {};
        const auto* raw=pSettings->r_string(section,"class");
        if(!raw||!*raw||xr_strlen(raw)>8||pSettings->r_clsid(section,"class")!=cls||!g_object_factory||
           !g_object_factory->OXRMP_MatchesScriptPair(cls,"CPseudoGigant","se_monster.se_monster","gigant_s")||
           !campaign_native::HostAgentSource::census_entity(*cse,AgentKind::mutant))return {};
#else
        return {};
#endif
    }else return {};
    auto* support=giant.character_physics_support();auto* body=support&&support->movement()?support->movement()->PHCharacter():nullptr;
    if(!body||body->PhysicsRefObject()!=&giant||!body->CastAICharacter()||!body->b_exist||!body->get_body()||!body->dSpace()||body->IsFreezed()||
       body->RestrictionType()!=rtMonsterMedium)return {};
    const auto& spatial=body->GetSpatialData();
    if(spatial.space!=&g_pGamePersistent->SpatialSpacePhysic||!spatial.node_ptr||
       (spatial.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC)return {};
    return Origin{epoch,row->second.id,reinterpret_cast<std::uintptr_t>(cse)};
}
inline std::optional<Source> proof(CPseudoGigant& giant){
    const auto origin=canonical(giant);if(!origin)return {};
    u64 marker{};u32 frame{};float kick{},range{};
    if(!giant.OXRMP_ManagedStompWitness(marker,frame,kick,range)||frame!=Device.dwFrame||!power(kick,range,0.f,false))return {};
    // The marker is produced by the actual captured global Threaten control,
    // not an arbitrary call to the original virtual attack method.
    auto* controller=dynamic_cast<CControlThreaten*>(giant.control().get_capturer(ControlCom::eControlAnimation));
    if(!controller||!controller->is_active()||!giant.control().check_capturer(controller,ControlCom::eControlDir))return {};
    return Source{giant.ID(),reinterpret_cast<std::uintptr_t>(&giant),origin->entity,origin->epoch,origin->birth,marker,frame,giant.Position(),kick,range};
}
inline std::optional<Source> current(const Source& expected){
    if(!g_pGameLevel||expected.frame!=Device.dwFrame||expected.epoch!=native::connection_epoch())return {};
    auto* giant=dynamic_cast<CPseudoGigant*>(Level().Objects.net_Find(expected.id));
    if(!giant||reinterpret_cast<std::uintptr_t>(giant)!=expected.object)return {};
    auto actual=proof(*giant);return actual&&expected.same(*actual)?actual:std::nullopt;
}
}
#endif
