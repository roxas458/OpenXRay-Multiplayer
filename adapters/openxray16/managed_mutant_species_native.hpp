#pragma once
#include "ai/monsters/boar/boar.h"
#include "ai/monsters/flesh/flesh.h"
#include "ai/monsters/dog/dog.h"
#include "ai/monsters/fracture/fracture.h"
#include "ai/monsters/tushkano/tushkano.h"
#include "ai/monsters/snork/snork.h"
#include "ai/monsters/snork/snork_state_manager.h"
#include "ai/monsters/pseudodog/pseudodog.h"
#include "ai/monsters/pseudodog/pseudodog_state_manager.h"
#include "ai/monsters/chimera/chimera.h"
#include "ai/monsters/chimera/chimera_state_manager.h"
#include "ai/monsters/pseudogigant/pseudo_gigant.h"
#include "ai/monsters/pseudogigant/pseudogigant_state_manager.h"
#include "object_factory.h"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrPhysics/PHCharacter.h"
#include "xrEngine/IGame_Persistent.h"
#include "ai/monsters/control_animation_base.h"
#include "ai/monsters/controlled_entity.h"
#include "xrServerEntities/clsid_game.h"
#include <typeinfo>

namespace oxrmp::managed_projectile_native::mutant_species {
// Closed original CoP factory classes. Flesh, the ordinary blind dog,
// Fracture, Tushkano and ordinary Snork/Pseudodog inherit the same native CBaseMonster
// Hit/HitSignal/PHHit/condition path as the boar. Exact CSE and life require separate
// owner/census/native collision/condition verification at every use.
enum class Species {none,boar,flesh,dog,fracture,tushkano,snork,pseudodog,chimera,gigant};
inline Species direct(CBaseMonster& body)noexcept{
    if(typeid(body)==typeid(CAI_Boar)&&body.GetClassId()==CLSID_AI_BOAR)return Species::boar;
    if(typeid(body)==typeid(CAI_Flesh)&&body.GetClassId()==CLSID_AI_FLESH)return Species::flesh;
    if(typeid(body)==typeid(CAI_Dog)&&body.GetClassId()==CLSID_AI_DOG_RED)return Species::dog;
    if(typeid(body)==typeid(CFracture)&&body.GetClassId()==CLSID_AI_FRACTURE)return Species::fracture;
    if(typeid(body)==typeid(CTushkano)&&body.GetClassId()==CLSID_AI_TUSHKANO)return Species::tushkano;
    if(typeid(body)==typeid(CSnork)&&body.GetClassId()==CLSID_AI_SNORK)return Species::snork;
    if(typeid(body)==typeid(CAI_PseudoDog)&&body.GetClassId()==CLSID_AI_DOG_BLACK)return Species::pseudodog;
    if(typeid(body)==typeid(CChimera)&&body.GetClassId()==CLSID_AI_CHIMERA)return Species::chimera;
    if(typeid(body)==typeid(CPseudoGigant)&&body.GetClassId()==CLSID_AI_GIANT)return Species::gigant;
    return Species::none; // no derived/scripted special species or unmatched native class
}
// Exact installed CoP constructor aliases. A scripted target can only
// enter a separate nonterminal callback-free native condition lane;
// no native terminal alias, generic Lua callback, or CSE death bypass.
inline bool pair(CBaseMonster& body,CLASS_ID cls,LPCSTR client,LPCSTR script_id){
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
    const auto section=body.cNameSect();const auto* sect=section.c_str();
    if(body.GetClassId()!=cls||!sect||!pSettings||!pSettings->section_exist(sect)||!pSettings->line_exist(sect,"class"))return false;
    const auto* raw=pSettings->r_string(sect,"class");
    return raw&&*raw&&xr_strlen(raw)<=8&&pSettings->r_clsid(sect,"class")==cls&&g_object_factory&&
        g_object_factory->OXRMP_MatchesScriptPair(cls,client,"se_monster.se_monster",script_id);
#else
    (void)body;(void)cls;(void)client;(void)script_id;return false;
#endif
}
inline Species scripted_species(CBaseMonster& body)noexcept{
    try{
        if(typeid(body)==typeid(CAI_Boar)&&pair(body,xray::make_clsid("SM_BOARW"),"CAI_Boar","boar_s"))return Species::boar;
        if(typeid(body)==typeid(CAI_Flesh)&&pair(body,xray::make_clsid("SM_FLESH"),"CAI_Flesh","flesh_s"))return Species::flesh;
        if(typeid(body)==typeid(CAI_Dog)&&pair(body,xray::make_clsid("SM_DOG_S"),"CAI_Dog","dog_s"))return Species::dog;
        if(typeid(body)==typeid(CFracture)&&pair(body,xray::make_clsid("SM_IZLOM"),"CFracture","fracture_s"))return Species::fracture;
        if(typeid(body)==typeid(CTushkano)&&pair(body,xray::make_clsid("SM_TUSHK"),"CTushkano","tushkano_s"))return Species::tushkano;
        if(typeid(body)==typeid(CSnork)&&pair(body,xray::make_clsid("SM_SNORK"),"CSnork","snork_s"))return Species::snork;
        if(typeid(body)==typeid(CAI_PseudoDog)&&pair(body,xray::make_clsid("SM_P_DOG"),"CAI_PseudoDog","pseudodog_s"))return Species::pseudodog;
        if(typeid(body)==typeid(CChimera)&&pair(body,xray::make_clsid("SM_CHIMS"),"CChimera","chimera_s"))return Species::chimera;
        if(typeid(body)==typeid(CPseudoGigant)&&pair(body,xray::make_clsid("SM_GIANT"),"CPseudoGigant","gigant_s"))return Species::gigant;
    }catch(...){}
    return Species::none;
}
inline Species exact(CBaseMonster& body)noexcept{
    const auto native=direct(body);
    return native!=Species::none?native:scripted_species(body);
}
inline bool scripted(CBaseMonster& body)noexcept{
    return direct(body)==Species::none&&scripted_species(body)!=Species::none;
}
inline bool scripted_contact_ready(CBaseMonster& body){
    if(!scripted(body)||!body.g_Alive()||!body.getReady()||body.getDestroy()||body.H_Parent()||body.PPhysicsShell()||
       body.GetScriptControl()||body.animation_movement_controlled()||body.anim().has_override_animation()||
       body.control().is_captured_pure()||body.com_man().ta_is_active()||body.com_man().is_jumping()||
       (body.m_controlled&&body.m_controlled->is_under_control())||!body.getVisible()||!body.Visual()||!body.GetCForm()||
       !g_pGamePersistent)return false;
    auto* support=body.character_physics_support();
    auto* physics=support&&support->movement()?support->movement()->PHCharacter():nullptr;
    if(!physics||physics->PhysicsRefObject()!=&body||!physics->CastAICharacter()||!physics->b_exist||!physics->get_body()||
       !physics->dSpace()||physics->IsFreezed()||physics->RestrictionType()!=rtMonsterMedium)return false;
    const auto& spatial=physics->GetSpatialData();
    return spatial.space==&g_pGamePersistent->SpatialSpacePhysic&&spatial.node_ptr&&
        (spatial.type&~u32(STYPEFLAG_INVALIDSECTOR))==STYPE_PHYSIC;
}
inline bool scripted_body_ready(CBaseMonster& body){
    return scripted_contact_ready(body)&&body.OXRMP_NoCombatCallbacks();
}
inline bool terminal(CBaseMonster& body)noexcept{
    // Only the direct native factory's exact inherited physical death.
    // Lua-derived se_monster overrides death; its callback contract has
    // independent work left. Never call it through this sanitized lane.
    const auto species=exact(body);
    if(direct(body)!=species||species==Species::none)return false;
    return species==Species::boar||species==Species::flesh||species==Species::dog||
        species==Species::fracture||species==Species::tushkano||species==Species::snork||species==Species::pseudodog||
        species==Species::chimera||species==Species::gigant;
}
// These two original classes have additional stock special animations
// and controllers; normal inherited Hit/Die is not permission to
// interrupt those. Only a current exact ordinary native state manager,
// actual locomotion/ordinary stationary attack, and no armed Snork
// threaten request can use the existing private projectile condition lane.
inline bool ordinary_special_state(CBaseMonster& body,Species species){
    if(!body.StateMan)return false;
    const bool native_manager=species==Species::snork?
        typeid(*body.StateMan)==typeid(CStateManagerSnork)&&!static_cast<CSnork&>(body).start_threaten:
        species==Species::pseudodog?typeid(*body.StateMan)==typeid(CStateManagerPseudodog):
        species==Species::chimera?typeid(*body.StateMan)==typeid(CStateManagerChimera):
        species==Species::gigant&&typeid(*body.StateMan)==typeid(CStateManagerGigant);
    if(!native_manager)return false;
    // Chimera's custom attack controller has its own critical_finalize and
    // jump prediction state. Do not interrupt it, even when the last
    // selected animation happens to be ordinary. Its inherited rest/panic
    // substate alone can use this existing stock condition/death lane.
    if(species==Species::chimera)switch(body.StateMan->get_state_type()){
    case eStateRest_Idle:case eStateRest_WalkGraphPoint:case eStateRest_LookOpenPlace:
    case eStateRest_MoveToHomePoint:case eStateRest_WalkToCover:
    case eStatePanic_Run:case eStatePanic_MoveToHomePoint:break;
    default:return false;
    }
    switch(body.StateMan->get_state_type()){
    case eStateRest_Idle:case eStateRest_WalkGraphPoint:case eStateRest_LookOpenPlace:
    case eStateRest_MoveToHomePoint:case eStateRest_WalkToCover:
    case eStateAttack_Run:case eStateAttack_Melee:case eStateAttack_RunAway:
    case eStatePanic_Run:case eStatePanic_MoveToHomePoint:
    case eStateHitted_Hide:case eStateHitted_MoveOut:case eStateHitted_Home:
        break;
    default:return false;
    }
    switch(body.anim().GetCurAnim()){
    case eAnimStandIdle:case eAnimStandDamaged:case eAnimStandTurnLeft:case eAnimStandTurnRight:
    case eAnimWalkFwd:case eAnimWalkDamaged:case eAnimRun:case eAnimRunDamaged:case eAnimAttack:
        return true;
    default:return false;
    }
}
inline bool ordinary_controls(CBaseMonster& body){
    const auto species=exact(body);
    if(species==Species::none||body.GetScriptControl())return false;
    if(species==Species::boar)return !static_cast<CAI_Boar&>(body).is_under_control();
    // Additional classes admit only ordinary independently running stock
    // controls. Do not interrupt a seized animation, special leap, custom
    // dog animation or controlled creature with a closed condition call.
    if(body.control().is_captured_pure()||body.com_man().ta_is_active()||body.com_man().is_jumping())return false;
    if(species==Species::flesh)return !static_cast<CAI_Flesh&>(body).is_under_control();
    if(species==Species::fracture||species==Species::tushkano){
        // Fracture can start a stock corpse-check sequencer (which captures
        // pure controls); Tushkano can join a controller. Require the exact
        // ordinary native path with no scripted override or controller-owned
        // movement animation. Keep this same proof for the terminal inverse.
        if(body.anim().has_override_animation()||body.animation_movement_controlled()||
           (body.m_controlled&&body.m_controlled->is_under_control()))return false;
        return species==Species::fracture||!static_cast<CTushkano&>(body).is_under_control();
    }
    if(species==Species::snork||species==Species::pseudodog||species==Species::chimera||species==Species::gigant){
        if(body.anim().has_override_animation()||body.animation_movement_controlled()||
           (body.m_controlled&&body.m_controlled->is_under_control()))return false;
        if(species==Species::gigant&&static_cast<CPseudoGigant&>(body).is_under_control())return false;
        return ordinary_special_state(body,species);
    }
    auto& dog=static_cast<CAI_Dog&>(body);
    return !dog.is_under_control()&&!dog.get_custom_anim_state();
}
// Physical stock material contact and perception can be observed
// independently of the stricter native condition/terminal callback gate.
inline bool contact_ready(CBaseMonster& body){
    return body.g_Alive()&&body.getReady()&&!body.getDestroy()&&ordinary_controls(body)&&
        (direct(body)!=Species::none||scripted_contact_ready(body));
}
inline bool ready(CBaseMonster& body){
    return contact_ready(body)&&(direct(body)!=Species::none||scripted_body_ready(body));
}
}
