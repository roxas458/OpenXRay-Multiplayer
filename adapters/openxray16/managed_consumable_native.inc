#include "managed_consumable_native.hpp"

std::optional<oxrmp::managed_metabolism::SupplyEffect> CActorCondition::OXRMP_PreviewMetabolismSupply(
    const CActor* owner,const SMedicineInfluenceValues& value,float hp_restore,float rad_restore)const noexcept{
    namespace meta=oxrmp::managed_metabolism;namespace mw=oxrmp::managed_wound;
    try{
        const auto before=OXRMP_CaptureMetabolism(owner);auto wounds=OXRMP_CaptureWounds(owner);
        if(!std::isfinite(hp_restore)||hp_restore<0.f||hp_restore>1.f||!std::isfinite(rad_restore)||rad_restore<0.f||rad_restore>1.f||
           !std::isfinite(m_change_v.m_fV_HealthRestore+hp_restore)||std::abs(m_change_v.m_fV_HealthRestore+hp_restore)>100.f||
           !std::isfinite(m_change_v.m_fV_Radiation+rad_restore)||m_change_v.m_fV_Radiation+rad_restore>100.f||
           !before||!wounds||!OXRMP_MetabolismClockReady(owner)||!oxrmp::managed_consumable::instant(value)||
           GodMode()||m_fAlcohol!=0.f||m_fDeltaCircumspection!=0.f||m_fDeltaEntityMorale!=0.f||
           !std::isfinite(Device.fTimeGlobal)||!std::isfinite(m_fInvulnerableTime)||Device.fTimeGlobal<=m_fInvulnerableTime)return {};
        // Actual stock ApplyInfluence performs these calculations before the
        // stock UpdateCondition's commit and clamp. Even ChangeBleeding(0)
        // may clear sub-threshold CWounds, so predict every real row.
        float satiety=mw::value(before->satiety_bits)+value.fSatiety;clamp(satiety,0.f,1.f);
        float radiation=mw::value(before->radiation_bits)+value.fRadiation;clamp(radiation,0.f,1.f);
        float maximum=mw::value(before->max_power_bits)+value.fMaxPowerUp;clamp(maximum,.1f,1.f);
        float power=mw::value(before->power_bits)+value.fPower;clamp(power,0.f,maximum);
        float hp=GetHealth()+value.fHealth;clamp(hp,0.f,GetMaxHealth());
        const auto metabolism=meta::capture(satiety,radiation,power,maximum);if(!metabolism||hp<=0.f)return {};
        for(auto& row:wounds->rows){
            float total=0.f;for(auto word:row.size_bits)total+=mw::value(word);
            if(fis_zero(total)){row.size_bits.fill(0);continue;}
            for(auto& word:row.size_bits){const float size=mw::value(word)-value.fWoundsHeal;
                word=size<m_fMinWoundSize?0:mw::bits(size);}
        }
        wounds->rows.erase(std::remove_if(wounds->rows.begin(),wounds->rows.end(),[](const auto& row){
            return std::all_of(row.size_bits.begin(),row.size_bits.end(),[](auto word){return word==0;});}),wounds->rows.end());
        if(!mw::valid(*wounds))return {};
        return meta::SupplyEffect{*metabolism,std::move(*wounds),mw::bits(hp)};
    }catch(...){return {};}
}
bool CActorCondition::OXRMP_CommitMetabolismSupply(CActor* owner,const SMedicineInfluenceValues& v,const shared_str& section,
    const oxrmp::managed_metabolism::SupplyEffect& expected)noexcept{
    namespace mw=oxrmp::managed_wound;
    const auto preview=OXRMP_PreviewMetabolismSupply(owner,v);
    if(!preview||!(*preview==expected))return false;
    // Execute the actual pinned local stock effect. Qualified base call
    // intentionally excludes the derived timed medicine/sound path; the
    // original recipe, exact owner and absent script hook were proven.
    if(!CEntityCondition::ApplyInfluence(v,section))return false;
    CEntityCondition::UpdateWounds();
    OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    m_fRadiation+=m_fDeltaRadiation;m_fDeltaRadiation=0.f;clamp(m_fRadiation,0.f,m_fRadiationMax);
    const auto metabolism=OXRMP_CaptureMetabolism(owner);const auto wounds=OXRMP_CaptureWounds(owner);
    return metabolism&&wounds&&*metabolism==expected.metabolism&&*wounds==expected.wounds&&
        mw::bits(GetHealth())==expected.health_bits&&m_fAlcohol==0.f;
}
namespace oxrmp::native_guest {
std::optional<managed_metabolism::SupplyEffect> HostParticipant::preview_metabolism_supply(u64 step,
    const managed_consumable::Recipe& r)const noexcept{
    auto* level=anchor();u64 actual{};
    if(!level||!level->game||!OnServer()||GameID()!=eGameIDSingle||!actor_||!ruck_||!metabolism_clock_bound_||
       !body_native_exact(actual)||actual!=step||!wound_clock_current(step))return {};
    auto staged=wound_medicine_;
    if(r.timed&&!staged.apply_stock(*r.timed))return {};
    return actor_->conditions().OXRMP_PreviewMetabolismSupply(actor_,r.values,
        r.timed?r.timed->rate:0.f,r.timed?r.timed->radiation_rate:0.f);
}
bool HostParticipant::apply_metabolism_supply(u64 step,const managed_consumable::Recipe& r,
    const managed_metabolism::SupplyEffect& expected)noexcept{
    const auto preview=preview_metabolism_supply(step,r);
    if(!preview||!(*preview==expected))return false;
    auto paid=wound_medicine_;
    if(r.timed&&!paid.apply_stock(*r.timed))return false;
    if(!actor_->conditions().OXRMP_CommitMetabolismSupply(actor_,r.values,r.section,expected))return false;
    // The exact count is already debited. Install this exact real owner's
    // paid timer only after its full instantaneous native readback succeeds.
    if(r.timed)wound_medicine_=paid;
    return true;
}
}
