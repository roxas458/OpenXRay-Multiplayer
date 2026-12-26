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
#include "ai/monsters/control_animation_base.h"
#include "ai/monsters/controlled_entity.h"
#include "xrServerEntities/clsid_game.h"
#include <typeinfo>

namespace oxrmp::managed_projectile_native::mutant_species {
// Closed original CoP factory classes. Flesh, the ordinary blind dog,
// Fracture, Tushkano and ordinary Snork/Pseudodog inherit the same native CBaseMonster
// Hit/HitSignal/PHHit/condition path as the boar. Exact CSE and life require separate
// owner/census/native collision/condition verification at every use.
enum class Species {none,boar,flesh,dog,fracture,tushkano,snork,pseudodog};
inline Species exact(CBaseMonster& body)noexcept{
    if(typeid(body)==typeid(CAI_Boar)&&body.GetClassId()==CLSID_AI_BOAR)return Species::boar;
    if(typeid(body)==typeid(CAI_Flesh)&&body.GetClassId()==CLSID_AI_FLESH)return Species::flesh;
    if(typeid(body)==typeid(CAI_Dog)&&body.GetClassId()==CLSID_AI_DOG_RED)return Species::dog;
    if(typeid(body)==typeid(CFracture)&&body.GetClassId()==CLSID_AI_FRACTURE)return Species::fracture;
    if(typeid(body)==typeid(CTushkano)&&body.GetClassId()==CLSID_AI_TUSHKANO)return Species::tushkano;
    if(typeid(body)==typeid(CSnork)&&body.GetClassId()==CLSID_AI_SNORK)return Species::snork;
    if(typeid(body)==typeid(CAI_PseudoDog)&&body.GetClassId()==CLSID_AI_DOG_BLACK)return Species::pseudodog;
    return Species::none; // no derived/scripted special species or unmatched native class
}
inline bool terminal(CBaseMonster& body)noexcept{
    // The seven original classes inherit CBaseMonster::Die, its original
    // state-manager critical_finalize and the same ordinary native CSE.
    // The target receiver still has to prove the actual corpse lifecycle.
    const auto species=exact(body);
    return species==Species::boar||species==Species::flesh||species==Species::dog||
        species==Species::fracture||species==Species::tushkano||species==Species::snork||species==Species::pseudodog;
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
        species==Species::pseudodog&&typeid(*body.StateMan)==typeid(CStateManagerPseudodog);
    if(!native_manager)return false;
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
    if(species==Species::snork||species==Species::pseudodog){
        if(body.anim().has_override_animation()||body.animation_movement_controlled()||
           (body.m_controlled&&body.m_controlled->is_under_control()))return false;
        return ordinary_special_state(body,species);
    }
    auto& dog=static_cast<CAI_Dog&>(body);
    return !dog.is_under_control()&&!dog.get_custom_anim_state();
}
inline bool ready(CBaseMonster& body){
    return body.g_Alive()&&body.getReady()&&!body.getDestroy()&&ordinary_controls(body);
}
}
