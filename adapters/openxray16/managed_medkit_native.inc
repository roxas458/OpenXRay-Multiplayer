#include "managed_medkit_native.hpp"
#include "managed_stock_pm.hpp"
namespace oxrmp::native_guest {
bool HostParticipant::medkit_condition(bool continuation,const CCustomOutfit* armor)const noexcept{
    auto* level=anchor();if(!level||!level->game||!OnServer()||GameID()!=eGameIDSingle||!active_body_intact()||!actor_)return false;
    if(armor&&(!continuation||committed_jacket()!=armor||!ruck_||actor_->GetOutfit()!=armor||
       !actor_->inventory().m_belt.empty()||ruck_->medusa_delta_pending()||!active_role_.alive()||GodMode()))return false;
    if(wound_medicine_.active()&&(worn_medicine_armor_!=armor||(armor&&(!worn_medicine_role_.same(active_role_)||worn_medicine_radiation_paid_!=wound_medicine_.radiation_active()))))return false;
    return (!continuation||!wound_clock_bound_||damage_wound_owner(armor))&&
        actor_->conditions().OXRMP_MedkitCondition(actor_,continuation&&wound_clock_bound_,armor);
}
bool HostParticipant::medkit_treatment_ready(const managed_medkit::Recipe& r,const CCustomOutfit* armor)const noexcept{
    auto staged=wound_medicine_;
    return (!armor||r.radiation_rate==0.f)&&staged.apply_stock(r)&&damage_wound_owner(armor)&&medkit_condition(true,armor)&&
        actor_->conditions().OXRMP_MedkitWoundReady(actor_,r.wounds,r.bleeding_rate,r.rate,armor);
}
bool HostParticipant::apply_medkit_treatment(const managed_medkit::Recipe& r,const CCustomOutfit* armor){
    if(!medkit_treatment_ready(r,armor))return false;
    auto next=wound_medicine_;if(!next.apply_stock(r))return false;
    if(!actor_->conditions().OXRMP_CommitMedkitWounds(actor_,r.immediate,r.wounds,r.bleeding_rate,r.rate,armor))return false;
    wound_medicine_=next;
    worn_medicine_armor_=armor&&next.active()?armor:nullptr;
    worn_medicine_role_=worn_medicine_armor_?active_role_:lifetime::Mark{};
    worn_medicine_belt_=0;
    worn_medicine_radiation_paid_=worn_medicine_armor_&&next.radiation_active();
    return true;
}
bool HostParticipant::apply_managed_medkit_health(float amount,bool continuation){
    return medkit_condition(continuation)&&actor_->conditions().OXRMP_CommitMedkitHealth(actor_,amount,continuation&&wound_clock_bound_);
}
}
namespace {
// Stock CInventory::Eat and CEatableItem::UseBy require actual ownership
// but do not require a holstered weapon. The durable managed provider has
// already proved the exact complete LocalPM/CSE bag and body on this step.
// Also restrict the condition-only primitive to its own steady idle PM:
// an arbitrary active slot, foreign weapon or transition cannot enter.
bool medicine_slot_ready(const CActor& owner,bool durable)noexcept{
    const auto& inv=owner.inventory();const auto active=inv.GetActiveSlot();
    if(active==NO_ACTIVE_SLOT)return true; // also the validated native Echo slot
    if(!durable||(active!=INV_SLOT_2&&active!=INV_SLOT_3)||inv.GetNextActiveSlot()!=active||inv.GetPrevActiveSlot()!=NO_ACTIVE_SLOT)return false;
    const auto* pm=dynamic_cast<const oxrmp::managed_supply::LocalPM*>(inv.ActiveItem());
    if(!pm||pm->native_weapon_slot()!=active)return false;const auto& weapon=pm->stock_weapon();
    return weapon.m_pInventory==&inv&&weapon.H_Parent()==&owner&&weapon.CurrPlace()==eItemPlaceSlot&&weapon.CurrSlot()==active&&weapon.BaseSlot()==active&&
        weapon.GetState()==CHUDState::eIdle&&weapon.GetNextState()==CHUDState::eIdle&&!weapon.IsPending()&&!weapon.IsWorking()&&!weapon.IsZoomed();
}
}
// Do NOT call CActor::Hit/Die/UpdateCondition or stock item UseBy. Only the
// exact native owner may apply its paid positive health delta. Every pending
// other effect is rejected, so an unrelated damage queue is never consumed.
bool CActorCondition::OXRMP_MedkitCondition(const CActor* owner,bool durable_wounds,const CCustomOutfit* armor) noexcept{
    return owner&&owner==m_object&&owner!=g_actor&&owner->g_Alive()&&OXRMP_MotionConditionLoaded(owner)&&
        owner->inventory().GetOwner()==static_cast<const CInventoryOwner*>(owner)&&
        medicine_slot_ready(*owner,durable_wounds)&&owner->GetOutfit()==armor&&(!armor?!owner->inventory().ItemFromSlot(OUTFIT_SLOT):
        (durable_wounds&&owner->inventory().m_belt.empty()&&OXRMP_WoundOwnerReady(owner,armor)))&&
        !owner->inventory().ItemFromSlot(HELMET_SLOT)&&(durable_wounds?OXRMP_CaptureWounds(owner,armor).has_value():m_WoundVector.empty()&&!m_bIsBleeding)&&m_booster_influences.empty()&&
        !m_curr_medicine_influence.InProcess()&&GetMaxHealth()==1.f&&std::isfinite(GetHealth())&&GetHealth()>0.f&&GetHealth()<=1.f&&
        std::isfinite(GetPower())&&std::isfinite(GetMaxPower())&&GetPower()>=0.f&&GetPower()<=GetMaxPower()&&GetMaxPower()<=1.f&&
        m_fDeltaHealth==0.f&&m_fDeltaPower==0.f&&m_fDeltaRadiation==0.f&&m_fDeltaPsyHealth==0.f&&
        std::isfinite(m_fInvulnerableTime)&&std::isfinite(Device.fTimeGlobal)&&Device.fTimeGlobal>m_fInvulnerableTime;
}
bool CActorCondition::OXRMP_CommitMedkitHealth(CActor* owner,float amount,bool durable_wounds) noexcept{
    if(!OXRMP_MedkitCondition(owner,durable_wounds)||!std::isfinite(amount)||amount<0.f)return false;
    const auto before=GetHealth();
    ChangeHealth(amount); // same local delta as CEntityCondition::ApplyInfluence or stock health restore
    OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    const auto expected=(std::min)(1.f,before+amount);
    return std::isfinite(GetHealth())&&GetHealth()>0.f&&std::abs(GetHealth()-expected)<.00001f;
}
