#include "managed_zone_damage_native.hpp"
namespace oxrmp::native_guest {
bool HostParticipant::prepare_zone_damage(){
    if(!actor_||!g_actor||(wound_clock_bound_&&!damage_wound_owner())||!actor_->conditions().OXRMP_ZoneDamageReady(actor_,wound_clock_bound_)||!prepare_damage_bones())return false;
    // Stock LightBurn deliberately uses the same immunity as Burn. Require
    // exact current local difficulty coefficients, not a zone's guessed HP.
    for(auto type:{ALife::eHitTypeBurn,ALife::eHitTypeShock,ALife::eHitTypeChemicalBurn})
        if(actor_->conditions().GetHitImmunity(type)!=g_actor->conditions().GetHitImmunity(type))return false;
    return true;
}
bool HostParticipant::apply_zone_damage(const managed_zone_damage::Impact& hit){
    if(!managed_zone_damage::valid(hit)||!prepare_zone_damage())return false;
    const auto type=managed_zone_damage::stock_type(hit.type);if(!type||!projectile_bones_)return false;
    // Actual stock CMosquitoBald passes bone 0. Read back that managed
    // actor's genuine loaded native scale; never a radius-based HP guess.
    float hp{},wound{};actor_->CDamageManager::HitScale(0,hp,wound,false);
    if(hp!=projectile_health_[0]||wound!=projectile_wound_[0])return false;
    if(GodMode())return true;
    return actor_->conditions().OXRMP_ApplyZoneDamage(actor_,*type,hit.power,Fvector().set(hit.direction[0],hit.direction[1],hit.direction[2]),wound_clock_bound_,hit.secondary);
}
}
bool CActorCondition::OXRMP_ZoneDamageReady(const CActor* owner,bool durable_wounds)const noexcept{
    return OXRMP_ProjectileDamageReady(owner,durable_wounds)&&m_fBoostBurnImmunity==0.f&&m_fBoostShockImmunity==0.f&&
        m_fBoostChemicalBurnImmunity==0.f&&m_fBoostChemicalBurnProtection==0.f;
}
bool CActorCondition::OXRMP_ApplyZoneDamage(CActor* owner,ALife::EHitType type,float power,const Fvector& dir,bool durable_wounds,bool secondary) noexcept{
    if(!OXRMP_ZoneDamageReady(owner,durable_wounds)||!oxrmp::managed_zone_damage::from_stock(type)||!std::isfinite(power)||power<=(secondary?0.f:.01f)||power>1000.f||!_valid(dir))return false;
    if(!CanBeHarmed())return true;
    auto* k=owner->Visual()?owner->Visual()->dcast_PKinematics():nullptr;if(!k||!k->LL_BoneCount())return false;
    float scale{},wound{};owner->CDamageManager::HitScale(0,scale,wound,false);
    if(!std::isfinite(scale)||scale<0.f||scale>1000.f||!std::isfinite(wound)||wound<0.f||wound>1000.f)return false;
    const auto before_h=m_fHitBoneScale,before_w=m_fWoundBoneScale;m_fHitBoneScale=scale;m_fWoundBoneScale=wound;
    Fvector actual_direction=dir;
    SHit hit(power,actual_direction,nullptr,0,Fvector().set(0,0,0),0.f,type,0.f,false);
    hit.add_wound=false;
    CEntityCondition::ConditionHit(&hit); // actual stock no-wound zone HP/power and correct immunity/bone branch
    OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;
    return std::isfinite(GetHealth())&&std::isfinite(GetPower());
}
