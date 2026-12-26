#include "managed_zone_damage_native.hpp"
namespace oxrmp::native_guest {
bool HostParticipant::prepare_zone_damage(ALife::EHitType type){
    if(!actor_||!g_actor||(wound_clock_bound_&&!damage_wound_owner())||!prepare_damage_bones()||
       !actor_->conditions().OXRMP_ZoneDamageReady(actor_,type,wound_clock_bound_,metabolism_clock_bound_))return false;
    if(type==ALife::eHitTypeRadiation){
        u64 step{};
        if(!metabolism_clock_bound_||!damage_wound_owner()||!body_native_exact(step)||!capture_metabolism(step)||
           actor_->conditions().GetHitImmunity(type)!=g_actor->conditions().GetHitImmunity(type))return false;
        return true;
    }
    // Stock LightBurn deliberately uses the same immunity as Burn. Require
    // exact current local difficulty coefficients, not a zone's guessed HP.
    for(auto immunity_type:{ALife::eHitTypeBurn,ALife::eHitTypeShock,ALife::eHitTypeChemicalBurn})
        if(actor_->conditions().GetHitImmunity(immunity_type)!=g_actor->conditions().GetHitImmunity(immunity_type))return false;
    return true;
}
bool HostParticipant::apply_zone_damage(const managed_zone_damage::Impact& hit){
    if(!managed_zone_damage::valid(hit))return false;
    const auto type=managed_zone_damage::stock_type(hit.type);if(!type||!prepare_zone_damage(*type)||!projectile_bones_)return false;
    // Actual stock CMosquitoBald passes bone 0. Read back that managed
    // actor's genuine loaded native scale; never a radius-based HP guess.
    float hp{},wound{};actor_->CDamageManager::HitScale(hit.bone,hp,wound,false);
    // Native radioactive field uses BI_NONE: the stock default damage
    // factors are read too, though Radiation itself never multiplies HP.
    if(hit.field){if(!std::isfinite(hp)||hp<0.f||hp>1000.f||!std::isfinite(wound)||wound<0.f||wound>1000.f)return false;}
    else if(hp!=projectile_health_[0]||wound!=projectile_wound_[0])return false;
    if(GodMode())return true;
    return actor_->conditions().OXRMP_ApplyZoneDamage(actor_,*type,hit.bone,hit.power,Fvector().set(hit.direction[0],hit.direction[1],hit.direction[2]),wound_clock_bound_,metabolism_clock_bound_,hit.secondary,hit.count);
}
}
bool CActorCondition::OXRMP_ZoneDamageReady(const CActor* owner,ALife::EHitType type,bool durable_wounds,bool durable_metabolism)const noexcept{
    if(!OXRMP_ProjectileDamageReady(owner,durable_wounds)||!oxrmp::managed_zone_damage::from_stock(type))return false;
    if(type==ALife::eHitTypeRadiation){
        const auto immunity=GetHitImmunity(type);
        return durable_wounds&&durable_metabolism&&OXRMP_MetabolismClockReady(owner)&&
            m_fBoostRadiationProtection==0.f&&m_fBoostRadiationImmunity==0.f&&
            std::isfinite(immunity)&&immunity>=0.f&&immunity<=1000.f;
    }
    return m_fBoostBurnImmunity==0.f&&m_fBoostShockImmunity==0.f&&m_fBoostChemicalBurnImmunity==0.f&&m_fBoostChemicalBurnProtection==0.f;
}
bool CActorCondition::OXRMP_ApplyZoneDamage(CActor* owner,ALife::EHitType type,u16 bone,float power,const Fvector& dir,bool durable_wounds,bool durable_metabolism,bool secondary,u8 count) noexcept{
    const bool field=bone==BI_NONE;
    if(!OXRMP_ZoneDamageReady(owner,type,durable_wounds,durable_metabolism)||!std::isfinite(power)||power>1000.f||!_valid(dir)||
       (field?(type!=ALife::eHitTypeRadiation||secondary||count<1||count>3||power<=0.f||dir.x!=0.f||dir.y!=0.f||dir.z!=0.f):
        (count!=1||bone!=0||power<=(secondary?0.f:.01f))))return false;
    // Stock radiation changes dose even when CanBeHarmed() suppresses HP
    // damage. Only actual GodMode (handled in the owner) suppresses dose.
    if(type!=ALife::eHitTypeRadiation&&!CanBeHarmed())return true;
    auto* k=owner->Visual()?owner->Visual()->dcast_PKinematics():nullptr;if(!k||!k->LL_BoneCount())return false;
    float scale{},wound{};owner->CDamageManager::HitScale(bone,scale,wound,false);
    if(!std::isfinite(scale)||scale<0.f||scale>1000.f||!std::isfinite(wound)||wound<0.f||wound>1000.f)return false;
    const auto before_h=m_fHitBoneScale,before_w=m_fWoundBoneScale;m_fHitBoneScale=scale;m_fWoundBoneScale=wound;
    Fvector actual_direction=dir;
    SHit hit(power,actual_direction,nullptr,bone,Fvector().set(0,0,0),0.f,type,0.f,false);
    hit.add_wound=false;
    if(type==ALife::eHitTypeRadiation){
        namespace mw=oxrmp::managed_wound;
        const auto before=OXRMP_CaptureMetabolism(owner);const auto wounds=OXRMP_CaptureWounds(owner);
        const auto hp=GetHealth();
        const float one_delta=power*GetHitImmunity(type);float delta=0.f;
        for(u8 i=0;i<count;++i)delta+=one_delta;
        if(!before||!wounds||!std::isfinite(delta)){
            m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;return false;
        }
        auto expected=*before;float dose=mw::value(expected.radiation_bits)+delta;clamp(dose,0.f,m_fRadiationMax);
        expected.radiation_bits=mw::bits(dose);
        // The real stock Radiation case does not change HP, power or wounds.
        // It returns immediately after accumulation in m_fDeltaRadiation.
        bool no_wound=true;
        for(u8 i=0;i<count;++i)if(CEntityCondition::ConditionHit(&hit))no_wound=false;
        const bool stock_delta=no_wound&&m_fDeltaRadiation==delta&&m_fDeltaHealth==0.f&&m_fDeltaPower==0.f&&m_fDeltaPsyHealth==0.f;
        m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;
        if(!stock_delta){m_fDeltaRadiation=0.f;return false;}
        m_fRadiation+=m_fDeltaRadiation;m_fDeltaRadiation=0.f;clamp(m_fRadiation,0.f,m_fRadiationMax);
        const auto actual=OXRMP_CaptureMetabolism(owner);const auto actual_wounds=OXRMP_CaptureWounds(owner);
        return actual&&*actual==expected&&GetHealth()==hp&&actual_wounds&&*actual_wounds==*wounds;
    }
    CEntityCondition::ConditionHit(&hit); // actual stock no-wound zone HP/power and correct immunity/bone branch
    OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;
    return std::isfinite(GetHealth())&&std::isfinite(GetPower());
}
