#include "CustomOutfit.h"
#include "managed_stock_medusa.hpp"
// Actual stock per-movement local power operation, no UpdateCondition (it
// touches story tutorials, satiety, camera effects, damage callbacks, etc.).
bool CActorCondition::OXRMP_ManagedStamina(CActor* owner,float seconds,float weight) noexcept{
    if(!owner||owner!=m_object||owner==g_actor||!owner->g_Alive()||!OXRMP_MotionConditionLoaded(owner)||
       !std::isfinite(seconds)||seconds<=0.f||seconds>5.f||!std::isfinite(weight)||weight<0.f||weight>1000.f||
       !std::isfinite(GetPower())||!std::isfinite(GetMaxPower())||GetPower()<0.f||GetPower()>GetMaxPower()||GetMaxPower()>1.f||
       owner->inventory().GetOwner()!=static_cast<CInventoryOwner*>(owner)||
       !m_booster_influences.empty()||m_fDeltaPower!=0.f)return false;
    // The calling authenticated native motion witness already excludes
    // transient/uncommitted skin borrows. Stock ConditionWalk uses the
    // real GetOutfit()->GetPowerLoss(); no guessed inertia multiplier.
    if(const auto* outfit=owner->GetOutfit()){
        const auto section=outfit->object().cNameSect();
        if(owner->inventory().ItemFromSlot(OUTFIT_SLOT)!=outfit||
           outfit->object().H_Parent()!=owner||
           (section!=shared_str("novice_outfit")&&section!=shared_str("stalker_outfit"))||
           !std::isfinite(outfit->GetPowerLoss())||outfit->GetPowerLoss()<0.f||outfit->GetPowerLoss()>1000.f||
           !oxrmp::managed_supply::private_medusa_belt_rate(owner)||owner->inventory().ItemFromSlot(HELMET_SLOT))return false;
    }else if(owner->inventory().ItemFromSlot(OUTFIT_SLOT))return false;
    for(auto v:{m_fStandPower,m_fWalkPower,m_fWalkWeightPower,m_fOverweightWalkK,m_fAccelK,m_fSprintK})
        if(!std::isfinite(v)||std::abs(v)>1000.f)return false;
    // The protected condition isn't scheduled through stock UpdateCondition.
    // Set just its owned scratch delta-time; no uninitialized prior read.
    SetConditionDeltaTime(seconds);
    const auto flags=owner->MovingState();
    if(flags&mcAnyMove)ConditionWalk(weight,isActorAccelerated(flags,owner->IsZoomAimingMode()),(flags&mcSprint)!=0);
    else ConditionStand(weight);
    SetPower(GetPower()); // real native clamp to this actor's actual max
    SetConditionDeltaTime(0.f);
    return std::isfinite(GetPower());
}
