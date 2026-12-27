#pragma once
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "oxrmp/managed_melee.hpp"
#include "ai/monsters/boar/boar.h"
#include "ai/monsters/dog/dog.h"
#include "ai/monsters/zombie/zombie.h"
#include "ai/monsters/snork/snork.h"
#include "ai/monsters/pseudodog/pseudodog.h"
#include "ai/monsters/fracture/fracture.h"
#include "ai/monsters/flesh/flesh.h"
#include "ai/monsters/tushkano/tushkano.h"
#include "ai/monsters/pseudogigant/pseudo_gigant.h"
#include "ai/monsters/pseudogigant/pseudogigant_state_manager.h"
#include "object_factory.h"
#include "ai/monsters/controlled_entity.h"
#include "ai/monsters/monster_home.h"
#include "ai/monsters/ai_monster_squad_manager.h"
#include "ai/monsters/ai_monster_squad.h"
#include "xrServerEntities/clsid_game.h"
#include "native_host_contact_classes.hpp"
#include "host_agent_source.hpp"
#include "campaign_native.hpp"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrPhysics/PHCharacter.h"
#include "ai/monsters/control_animation_base.h"
#include <optional>
#include <typeinfo>
#include <cmath>
namespace oxrmp::managed_melee_species_native {
using Species=managed_ai_attention_native::MeleeSpecies;
// Exact original factory classes and unclaimed stock base animation/path
// controls. Never admit a derived psy species, special leap, custom clip,
// controlled actor, or a zombie's still-living fake-death triple animation.
inline std::optional<Species> ready(CBaseMonster& monster){
    if(monster.GetScriptControl()||!monster.g_Alive()||!monster.getReady()||monster.getDestroy())return {};
    const auto cls=monster.GetClassId();
    if(typeid(monster)==typeid(CAI_Boar)&&host_contact_class(OXRMPHostContactKind::boar).matches(cls)){
        if(static_cast<CAI_Boar&>(monster).is_under_control())return {};
        return Species::boar; // preserve the existing proven normal bite path
    }
    if(monster.control().is_captured_pure()||monster.com_man().ta_is_active())return {};
    if(typeid(monster)==typeid(CAI_Dog)&&host_contact_class(OXRMPHostContactKind::blind_dog).matches(cls)){
        auto& dog=static_cast<CAI_Dog&>(monster);
        if(dog.is_under_control()||dog.get_custom_anim_state()||!dog.Home)return {};
        return Species::blind_dog;
    }
    if(typeid(monster)==typeid(CZombie)&&host_contact_class(OXRMPHostContactKind::zombie).matches(cls)){
        auto& zombie=static_cast<CZombie&>(monster);
        if(zombie.is_under_control()||zombie.time_dead_start!=0)return {};
        return Species::zombie;
    }
    // These ordinary exact factory classes can use the original base
    // stationary eAnimAttack, but not a seized jump/threaten/psy or
    // attack-on-move controller. Never substitute a derived class.
    std::optional<Species> kind;
    if(typeid(monster)==typeid(CSnork)&&host_contact_class(OXRMPHostContactKind::snork).matches(cls)){
        if(static_cast<CSnork&>(monster).start_threaten)return {};
        kind=Species::snork;
    }
    else if(typeid(monster)==typeid(CAI_PseudoDog)&&host_contact_class(OXRMPHostContactKind::pseudodog).matches(cls))kind=Species::pseudodog;
    else if(typeid(monster)==typeid(CFracture)&&host_contact_class(OXRMPHostContactKind::fracture).matches(cls))kind=Species::fracture;
    else if(typeid(monster)==typeid(CAI_Flesh)&&host_contact_class(OXRMPHostContactKind::flesh).matches(cls))kind=Species::flesh;
    else if(typeid(monster)==typeid(CTushkano)&&host_contact_class(OXRMPHostContactKind::tushkano).matches(cls))kind=Species::tushkano;
    else if(typeid(monster)==typeid(CPseudoGigant)&&(cls==CLSID_AI_GIANT||cls==xray::make_clsid("SM_GIANT"))){
        // Native eAnimAttack is stand_attack_, distinct from the original
        // stand_kick_0 eControlThreaten, rotation-jump and run attack.
        // Never start/rebind any special controller or its actor0 effect.
        if(static_cast<CPseudoGigant&>(monster).is_under_control()||!monster.StateMan||
           typeid(*monster.StateMan)!=typeid(CStateManagerGigant)||monster.animation_movement_controlled()||
           monster.anim().has_override_animation())return {};
        kind=Species::gigant;
    }
    if(!kind||(monster.m_controlled&&monster.m_controlled->is_under_control())||
       monster.com_man().is_jumping()||monster.can_attack_on_move()||!monster.Home)return {};
    return kind;
}
inline HostContactClass source_class(Species kind)noexcept{
    switch(kind){
    case Species::boar:return host_contact_class(OXRMPHostContactKind::boar);
    case Species::blind_dog:return host_contact_class(OXRMPHostContactKind::blind_dog);
    case Species::zombie:return host_contact_class(OXRMPHostContactKind::zombie);
    case Species::snork:return host_contact_class(OXRMPHostContactKind::snork);
    case Species::pseudodog:return host_contact_class(OXRMPHostContactKind::pseudodog);
    case Species::fracture:return host_contact_class(OXRMPHostContactKind::fracture);
    case Species::flesh:return host_contact_class(OXRMPHostContactKind::flesh);
    case Species::tushkano:return host_contact_class(OXRMPHostContactKind::tushkano);
    case Species::gigant:return {CLSID_AI_GIANT,xray::make_clsid("SM_GIANT")}; // source only, not a new physics contact class
    default:return {};
    }
}
// Only the existing point-only/stationary melee provider and its private
// wound receipt may borrow this source. Stock script-factory aliases do
// not gain general native CSE mutation, projectile or quest authority.
// Reborrow the same actual C++ species, canonical CSE/ALife birth and current
// real ordinary character body for an alias at each owner-frame decision and marker.
inline std::uint64_t source_incarnation(CBaseMonster& monster,Species expected,
    const campaign_native::HostAgentSource& source,std::uint64_t epoch,std::uint64_t level){
    const auto actual=ready(monster);if(!actual||*actual!=expected||monster.H_Parent()||monster.PPhysicsShell()||!monster.Visual()||!monster.GetCForm())return 0;
    const auto& scan=campaign_native::state();
    if(!epoch||!level||!scan.local_scan_complete||scan.epoch!=epoch||scan.level!=level)return 0;
    const auto birth=source.birth(monster,false);const auto row=scan.agents.slots.find(monster.ID());
    if(!birth||!scan.agents.same_birth(monster.ID(),birth)||row==scan.agents.slots.end()||!row->second.id||
       row->second.kind!=AgentKind::mutant||row->second.life!=AgentLife::alive||row->second.level!=scan.level||
       row->second.story!=monster.story_id()||!monster.cNameSect().c_str()||row->second.section!=section_id(monster.cNameSect().c_str()))return 0;
    const auto cls=monster.GetClassId();const auto pair=source_class(expected);
    if(!pair.matches(cls))return 0;
    const auto* cse=dynamic_cast<const CSE_ALifeMonsterBase*>(source.host.ID_to_entity(monster.ID()));
    if(!cse||cse->m_tClassID!=cls||!cse->m_bALifeControl||!cse->m_bOnline||!cse->g_Alive())return 0;
    if(cls==pair.stock){
        // Preserve the original stronger direct CSE factory check.
        if(!source.owns(monster,false)||!campaign_native::HostAgentSource::stock_entity(*cse,AgentKind::mutant))return 0;
        return row->second.id;
    }
    // A real alias can have its native-derived script server class, but
    // this proof never calls its Lua callbacks or directly writes its CSE/body.
    // Only the original exact C++ source's ordinary registered contact
    // controller can start/continue the existing managed melee action.
    if(expected==Species::gigant){
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
        const auto* sect=monster.cNameSect().c_str();
        if(!sect||!pSettings||!pSettings->section_exist(sect)||!pSettings->line_exist(sect,"class"))return 0;
        const auto* raw=pSettings->r_string(sect,"class");
        if(!raw||!*raw||xr_strlen(raw)>8||pSettings->r_clsid(sect,"class")!=cls||!g_object_factory||
           !g_object_factory->OXRMP_MatchesScriptPair(cls,"CPseudoGigant","se_monster.se_monster","gigant_s"))return 0;
#else
        return 0;
#endif
    }
    if(!campaign_native::HostAgentSource::census_entity(*cse,AgentKind::mutant)||
       monster.control().is_captured_pure()||monster.com_man().ta_is_active()||monster.com_man().is_jumping()||
       (monster.m_controlled&&monster.m_controlled->is_under_control())||monster.anim().has_override_animation()||
       !monster.getVisible()||!g_pGamePersistent)return 0;
    auto* support=monster.character_physics_support();
    auto* body=support&&support->movement()?support->movement()->PHCharacter():nullptr;
    if(!body||body->PhysicsRefObject()!=&monster||!body->CastAICharacter()||!body->b_exist||!body->get_body()||
       !body->dSpace()||body->IsFreezed()||body->RestrictionType()!=rtMonsterMedium)return 0;
    const auto& data=body->GetSpatialData();
    if(data.space!=&g_pGamePersistent->SpatialSpacePhysic||!data.node_ptr||
       (data.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC)return 0;
    return row->second.id;
}
inline bool engage(CBaseMonster& monster,Species expected,const Fvector& actual_target){
    const auto kind=ready(monster);if(!kind||*kind!=expected||!_valid(actual_target))return false;
    if(*kind==Species::boar||*kind==Species::zombie)return true; // existing closed native paths
    if(*kind!=Species::blind_dog){
        // CStateManagerSnork/Pseudodog/Fracture/Tushkano/Gigant and Flesh choose
        // ordinary eStateAttack for eWeak (Flesh only panics for an unhit
        // eStrong enemy). The original dwfChooseAction zero
        // threshold branch returns 0 (eWeak) before touching global EF.
        // No guessed odds, temporarily substituted actor, or raw squad target.
        const auto threshold=monster.panic_threshold();
        return std::isfinite(threshold)&&threshold>=0.f&&threshold<=1.f&&fis_zero(threshold)&&
            monster.at_home()&&monster.Home->at_home()&&monster.Home->at_home(actual_target)&&!monster.Morale.is_despondent();
    }
    auto& dog=static_cast<CAI_Dog&>(monster);
    // Dog's original state manager uses this real home test and squad
    // danger decision. We cannot insert the private actor in global EF or
    // squad memory, so admit only cases where either possible stock danger
    // result still chooses attack, without a new home-in-danger mutation.
    if(!dog.Home->at_mid_home(actual_target))return false;
    auto* squad=monster_squad().get_squad(&dog);if(!squad)return false;
    const auto threshold=dog.panic_threshold();
    return std::isfinite(threshold)&&threshold>=0.f&&threshold<=1.f&&
        (fis_zero(threshold)||squad->squad_alife_count()>2);
}
}
#endif
