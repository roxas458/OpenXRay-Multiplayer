// Actual stock character/controller and material/step/empty sound resource
// constructors only, on the one existing Prepared CActor from Actor.cpp.
#include "prepared_guest_game_context.hpp"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "PHSoundPlayer.h"
namespace oxrmp::guest_actor {
bool Prepared::physics_intact()const noexcept {
    if(!actor_||!physics_||!game_.alive()||physics_world())return false;
    auto& a=*actor_;
    auto* support=a.character_physics_support();
    auto* movement=support?support->movement():nullptr;
    return support&&support->Type()==CCharacterPhysicsSupport::etActor&&movement&&movement->prepared_dormant_single(&a)&&
        a.prepared_material_intact()&&a.CStepManager::prepared_for(&a)&&a.m_phSoundPlayer&&
        a.m_phSoundPlayer->prepared_empty_for(&a)&&support->ph_sound_player()!=a.m_phSoundPlayer&&
        support->ph_sound_player()->prepared_empty_for(&a)&&!a.IsSheduled()&&!a.m_pPhysicsShell;
}
bool Prepared::prepare_physics(const guest_game::Prepared& game,const guest_game::Seed& seed){
    if(thread_!=std::this_thread::get_id()||!unregistered())return false;
    const auto witness=game.witness(seed);
    if(!witness||seed.clock.paused){invalidate();return false;}
    if(physics_){
        if(!game_.same(*witness))invalidate();
        return false; // No duplicate ctor; a different Game may not relabel this actor.
    }
    // The existing condition/camera is not reconstructed. All these real
    // subordinate resources belong to the same CActor and remain unregistered.
    auto& a=*actor_;
    auto reject=[this](){clear();return false;};
    try{
        a.m_pPhysics_support=CCharacterPhysicsSupport::prepare_detached_single(&a);
        if(!a.m_pPhysics_support||!a.prepare_detached_material())return reject();
        a.CPhysicsShellHolder::init(); // empty helper, no actual sound source
        if(a.CStepManager::_construct()!=static_cast<IFactoryObject*>(&a))return reject();
        game_=*witness;physics_=true;
#if defined(OXRMP_PREPARED_GUEST_BODY)
        physics_seed_=seed;
#endif
        const auto current=game.witness(seed);
        if(!current||!game_.same(*current)||!unregistered())return reject();
        return true;
    }catch(...){
        // No native world's net_Destroy or processing path exists; destroy the
        // private true C++ resource, including any completed stock components.
        return reject();
    }
}
bool Prepared::physics_prepared()const noexcept{return physics_&&unregistered();}
}
