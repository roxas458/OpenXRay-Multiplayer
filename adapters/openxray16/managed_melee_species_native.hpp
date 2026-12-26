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
#include "ai/monsters/controlled_entity.h"
#include "ai/monsters/monster_home.h"
#include "ai/monsters/ai_monster_squad_manager.h"
#include "ai/monsters/ai_monster_squad.h"
#include "xrServerEntities/clsid_game.h"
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
    if(typeid(monster)==typeid(CAI_Boar)&&monster.GetClassId()==CLSID_AI_BOAR){
        if(static_cast<CAI_Boar&>(monster).is_under_control())return {};
        return Species::boar; // preserve the existing proven normal bite path
    }
    if(monster.control().is_captured_pure()||monster.com_man().ta_is_active())return {};
    if(typeid(monster)==typeid(CAI_Dog)&&monster.GetClassId()==CLSID_AI_DOG_RED){
        auto& dog=static_cast<CAI_Dog&>(monster);
        if(dog.is_under_control()||dog.get_custom_anim_state()||!dog.Home)return {};
        return Species::blind_dog;
    }
    if(typeid(monster)==typeid(CZombie)&&monster.GetClassId()==CLSID_AI_ZOMBIE){
        auto& zombie=static_cast<CZombie&>(monster);
        if(zombie.is_under_control()||zombie.time_dead_start!=0)return {};
        return Species::zombie;
    }
    // These ordinary exact factory classes can use the original base
    // stationary eAnimAttack, but not a seized jump/threaten/psy or
    // attack-on-move controller. Never substitute a derived class.
    std::optional<Species> kind;
    if(typeid(monster)==typeid(CSnork)&&monster.GetClassId()==CLSID_AI_SNORK){
        if(static_cast<CSnork&>(monster).start_threaten)return {};
        kind=Species::snork;
    }
    else if(typeid(monster)==typeid(CAI_PseudoDog)&&monster.GetClassId()==CLSID_AI_DOG_BLACK)kind=Species::pseudodog;
    else if(typeid(monster)==typeid(CFracture)&&monster.GetClassId()==CLSID_AI_FRACTURE)kind=Species::fracture;
    else if(typeid(monster)==typeid(CAI_Flesh)&&monster.GetClassId()==CLSID_AI_FLESH)kind=Species::flesh;
    else if(typeid(monster)==typeid(CTushkano)&&monster.GetClassId()==CLSID_AI_TUSHKANO)kind=Species::tushkano;
    if(!kind||(monster.m_controlled&&monster.m_controlled->is_under_control())||
       monster.com_man().is_jumping()||monster.can_attack_on_move()||!monster.Home)return {};
    return kind;
}
inline bool engage(CBaseMonster& monster,Species expected,const Fvector& actual_target){
    const auto kind=ready(monster);if(!kind||*kind!=expected||!_valid(actual_target))return false;
    if(*kind==Species::boar||*kind==Species::zombie)return true; // existing closed native paths
    if(*kind!=Species::blind_dog){
        // CStateManagerSnork/Pseudodog/Fracture/Tushkano and Flesh choose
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
