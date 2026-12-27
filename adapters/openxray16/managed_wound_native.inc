// Actual private native CWound ownership. No wire source, stock Actor::Hit,
// arbitrary health-only substitute, global callbacks or stock condition tick.
#include "oxrmp/managed_wound.hpp"
#include "managed_stock_ruck.hpp"
#include "Wound.h"
#include "Include/xrRender/Kinematics.h"
#include <cmath>
#include <algorithm>
namespace {
static_assert(ALife::eHitTypeMax==oxrmp::managed_wound::hit_types,"exact pinned stock wound domain");
}
bool CActorCondition::OXRMP_WoundOwnerReady(const CActor* owner,const CCustomOutfit* armor)const noexcept{
    if(!owner||owner!=m_object||owner==g_actor||!owner->g_Alive()||!OXRMP_MotionConditionLoaded(owner)||
       owner->inventory().GetOwner()!=static_cast<const CInventoryOwner*>(owner)||!m_booster_influences.empty()||
       !oxrmp::managed_supply::private_medusa_belt_rate(owner)||owner->GetOutfit()!=armor||(!armor&&owner->inventory().ItemFromSlot(OUTFIT_SLOT))||owner->inventory().ItemFromSlot(HELMET_SLOT)||
       m_fDeltaHealth!=0.f||m_fDeltaPower!=0.f||m_fDeltaRadiation!=0.f||m_fDeltaPsyHealth!=0.f||
       GetMaxHealth()!=1.f||!std::isfinite(GetHealth())||GetHealth()<=0.f||GetHealth()>1.f||!std::isfinite(GetPower())||
       !std::isfinite(GetMaxPower())||GetPower()<0.f||GetPower()>GetMaxPower()||GetMaxPower()>1.f||
       !std::isfinite(m_fMinWoundSize)||m_fMinWoundSize<=0.f||m_fMinWoundSize>10.f||
       !std::isfinite(m_change_v.m_fV_Bleeding)||m_change_v.m_fV_Bleeding<0.f||m_change_v.m_fV_Bleeding>100.f||
       !std::isfinite(m_change_v.m_fV_WoundIncarnation)||m_change_v.m_fV_WoundIncarnation<0.f||m_change_v.m_fV_WoundIncarnation>100.f||
       !std::isfinite(m_change_v.m_fV_HealthRestore)||std::abs(m_change_v.m_fV_HealthRestore)>100.f)return false;
    auto* rig=owner->Visual()?owner->Visual()->dcast_PKinematics():nullptr;
    return rig&&rig->LL_BoneCount()>0&&rig->LL_BoneCount()<=oxrmp::managed_wound::max_bones;
}
std::optional<oxrmp::managed_wound::Snapshot> CActorCondition::OXRMP_CaptureWounds(const CActor* owner,const CCustomOutfit* armor)const noexcept{
    namespace mw=oxrmp::managed_wound;
    try{
        if(!OXRMP_WoundOwnerReady(owner,armor)||m_WoundVector.size()>mw::max_rows)return {};
        auto* rig=owner->Visual()->dcast_PKinematics();mw::Snapshot snapshot;snapshot.bleeding=m_bIsBleeding;
        snapshot.rows.reserve(m_WoundVector.size());
        // Preserve the actual stock vector order: BleedingSpeed sums TotalSize
        // in that order. Do not q8-quantize away small live bleeding wounds.
        for(auto* wound:m_WoundVector){
            if(!wound||wound->GetDestroy()||wound->GetBoneNum()>=rig->LL_BoneCount()||wound->GetBoneNum()>=mw::max_bones||
               wound->GetParticleBoneNum()!=BI_NONE||wound->GetParticleName().size()||wound->m_fDropTime!=0.f)return {};
            mw::Row row;row.bone=u8(wound->GetBoneNum());
            for(u32 type=0;type<mw::hit_types;++type)row.size_bits[type]=mw::bits(wound->TypeSize(static_cast<ALife::EHitType>(type)));
            snapshot.rows.push_back(row);
        }
        if(!mw::valid(snapshot))return {};
        return snapshot;
    }catch(...){return {};}
}
bool CActorCondition::OXRMP_RestoreWounds(CActor* owner,const oxrmp::managed_wound::Snapshot& snapshot)noexcept{
    namespace mw=oxrmp::managed_wound;
    try{
        if(!OXRMP_WoundOwnerReady(owner)||!m_WoundVector.empty()||m_bIsBleeding||!mw::valid(snapshot))return false;
        auto* rig=owner->Visual()->dcast_PKinematics();WOUND_VECTOR staged;
        struct Cleanup{WOUND_VECTOR& rows;~Cleanup(){for(auto*& w:rows)xr_delete(w);}}cleanup{staged};
        staged.reserve(snapshot.rows.size());
        for(const auto& row:snapshot.rows){
            if(row.bone>=rig->LL_BoneCount())return false;
            auto* wound=xr_new<CWound>(u16(row.bone));if(!wound)return false;staged.push_back(wound);
            for(u32 type=0;type<mw::hit_types;++type){
                // The live stock CWound accepts exact stored size. Its stock
                // CEntityCondition::AddWound would apply a random hit-size
                // multiplier, which must NEVER be repeated during restore.
                const auto kind=static_cast<ALife::EHitType>(type);
                wound->AddHit(mw::value(row.size_bits[type]),kind);
                if(mw::bits(wound->TypeSize(kind))!=row.size_bits[type])return false;
            }
        }
        m_WoundVector.swap(staged);m_bIsBleeding=snapshot.bleeding;
        const auto readback=OXRMP_CaptureWounds(owner);
        if(!readback||!(*readback==snapshot)){
            m_WoundVector.swap(staged);m_bIsBleeding=false;return false;
        }
        return true;
    }catch(...){return false;}
}
bool CActorCondition::OXRMP_MedkitWoundReady(const CActor* owner,float heal,float boost,float health_restore,const CCustomOutfit* armor,bool belt_medicine)noexcept{
    const auto rate=m_change_v.m_fV_WoundIncarnation;
    return (!belt_medicine||(heal==0.f&&boost>0.f))&&OXRMP_MedkitCondition(owner,true,armor,belt_medicine)&&OXRMP_CaptureWounds(owner,armor)&&std::isfinite(heal)&&heal>=0.f&&heal<=1.f&&
        std::isfinite(boost)&&boost>=0.f&&boost<=100.f&&std::isfinite(rate+boost)&&rate+boost<=100.f&&
        std::isfinite(health_restore)&&health_restore>=0.f&&health_restore<=1.f&&std::abs(m_change_v.m_fV_HealthRestore+health_restore)<=100.f;
}
bool CActorCondition::OXRMP_CommitMedkitWounds(CActor* owner,float hp,float heal,float boost,float health_restore,const CCustomOutfit* armor,bool belt_medicine)noexcept{
    namespace mw=oxrmp::managed_wound;
    if((belt_medicine&&hp!=0.f)||!OXRMP_MedkitWoundReady(owner,heal,boost,health_restore,armor,belt_medicine)||!std::isfinite(hp)||hp<0.f||hp>1.f)return false;
    auto expected=OXRMP_CaptureWounds(owner,armor);if(!expected)return false;
    // Exact pinned CWound::Incarnation prediction of the real stock
    // operation below. Keep surviving native insertion order and the
    // existing stock bleeding flag until the next real condition tick.
    for(auto& row:expected->rows){
        float total=0.f;for(auto word:row.size_bits)total+=mw::value(word);
        if(fis_zero(total)){row.size_bits.fill(0);continue;}
        for(auto& word:row.size_bits){const float value=mw::value(word)-heal;
            word=value<m_fMinWoundSize?0:mw::bits(value);}
    }
    expected->rows.erase(std::remove_if(expected->rows.begin(),expected->rows.end(),[](const auto& row){
        return std::all_of(row.size_bits.begin(),row.size_bits.end(),[](auto word){return word==0;});}),expected->rows.end());
    if(!mw::valid(*expected))return false;
    // These are the exact local portions of stock ApplyInfluence; no actor0
    // sound/UI, generic UseBy or other unrepresented medicine stats.
    const auto before_hp=GetHealth();ChangeHealth(hp);
    CEntityCondition::ChangeBleeding(heal);
    CEntityCondition::UpdateWounds();
    OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    const auto actual=OXRMP_CaptureWounds(owner,armor);
    return actual&&*actual==*expected&&std::abs(GetHealth()-(std::min)(1.f,before_hp+hp))<.00001f;
}
// Same actual native owner and loaded condition resource as the wound
// lane. Read all four values without projecting from UI or a profile.
std::optional<oxrmp::managed_metabolism::Snapshot> CActorCondition::OXRMP_CaptureMetabolism(const CActor* owner,const CCustomOutfit* armor)const noexcept{
    if(!OXRMP_WoundOwnerReady(owner,armor)||m_fRadiationMax!=1.f||!std::isfinite(m_curr_medicine_influence.fTimeCurrent)||
       m_curr_medicine_influence.fTimeCurrent>0.f)return {};
    return oxrmp::managed_metabolism::capture(m_fSatiety,GetRadiation(),GetPower(),GetMaxPower());
}
bool CActorCondition::OXRMP_MetabolismClockReady(const CActor* owner,const CCustomOutfit* armor)const noexcept{
    return OXRMP_CaptureMetabolism(owner,armor).has_value()&&IsGameTypeSingle()&&
        std::isfinite(m_fSatietyCritical)&&m_fSatietyCritical>0.f&&m_fSatietyCritical<1.f&&
        std::isfinite(m_fV_Satiety)&&m_fV_Satiety>=0.f&&m_fV_Satiety<=100.f&&
        std::isfinite(m_fV_SatietyHealth)&&std::abs(m_fV_SatietyHealth)<=100.f&&
        std::isfinite(m_fV_SatietyPower)&&std::abs(m_fV_SatietyPower)<=100.f&&
        std::isfinite(m_change_v.m_fV_Radiation)&&m_change_v.m_fV_Radiation>=0.f&&m_change_v.m_fV_Radiation<=100.f&&
        std::isfinite(m_change_v.m_fV_RadiationHealth)&&m_change_v.m_fV_RadiationHealth>=0.f&&m_change_v.m_fV_RadiationHealth<=100.f;
}
bool CActorCondition::OXRMP_RestoreMetabolism(CActor* owner,const oxrmp::managed_metabolism::Snapshot& snapshot)noexcept{
    namespace meta=oxrmp::managed_metabolism;namespace mw=oxrmp::managed_wound;
    const auto old=OXRMP_CaptureMetabolism(owner);
    // Only the freshly allocated real private body may be restored. Do not
    // rewrite an already running actor or infer condition from an absent
    // legacy field. The pinned real stock initial native values are checked.
    if(!old||!OXRMP_MetabolismClockReady(owner)||!meta::valid(snapshot)||
       old->satiety_bits!=meta::one||old->radiation_bits||old->power_bits!=meta::one||old->max_power_bits!=meta::one)return false;
    auto restore=[&](const meta::Snapshot& m){
        m_fSatiety=mw::value(m.satiety_bits);m_fRadiation=mw::value(m.radiation_bits);
        SetMaxPower(mw::value(m.max_power_bits));SetPower(mw::value(m.power_bits));
    };
    restore(snapshot);
    const auto actual=OXRMP_CaptureMetabolism(owner);
    if(!actual||!(*actual==snapshot)){restore(*old);return false;}
    return true;
}
// Psychic health is an independently durable stock condition value. It is
// deliberately not a replacement for HP, radiation or a renderer effect.
std::optional<u32> CActorCondition::OXRMP_CapturePsyHealth(const CActor* owner,const CCustomOutfit* armor)const noexcept{
    if(!OXRMP_WoundOwnerReady(owner,armor)||m_fPsyHealthMax!=1.f||!std::isfinite(m_curr_medicine_influence.fTimeCurrent)||
       m_curr_medicine_influence.fTimeCurrent>0.f)return {};
    return oxrmp::managed_metabolism::capture_psy(GetPsyHealth());
}
bool CActorCondition::OXRMP_PsyClockReady(const CActor* owner,const CCustomOutfit* armor)const noexcept{
    return OXRMP_CapturePsyHealth(owner,armor).has_value()&&IsGameTypeSingle()&&
        std::isfinite(m_change_v.m_fV_PsyHealth)&&std::abs(m_change_v.m_fV_PsyHealth)<=100.f;
}
bool CActorCondition::OXRMP_RestorePsyHealth(CActor* owner,u32 word)noexcept{
    namespace meta=oxrmp::managed_metabolism;namespace mw=oxrmp::managed_wound;
    const auto old=OXRMP_CapturePsyHealth(owner);
    // Only the fresh actual full stock condition may be restored, exactly
    // as stock CEntityCondition::load restores m_fPsyHealth. No arbitrary
    // live actor writer or inferred legacy profile initialization.
    if(!old||*old!=meta::one||!meta::valid_psy(word)||!OXRMP_PsyClockReady(owner))return false;
    m_fPsyHealth=mw::value(word);
    const auto current=OXRMP_CapturePsyHealth(owner);
    if(!current||*current!=word){m_fPsyHealth=mw::value(*old);return false;}
    return true;
}
bool CActorCondition::OXRMP_TickWounds(CActor* owner,float seconds,float bleeding_restore,float health_restore,bool metabolism,bool psyche,float radiation_restore,const CCustomOutfit* armor,float medusa_due,bool worn_medicine_paid,bool worn_radiation_paid,bool worn_belt_treatment_paid)noexcept{
    const auto base=m_change_v.m_fV_WoundIncarnation,health_base=m_change_v.m_fV_HealthRestore,rad_base=m_change_v.m_fV_Radiation;
    // The exact committed stock skin has all five native outfit restore
    // coefficients zero. Only its separately paid H/K native owner timer
    // may add original positive HP/bleeding and anti-rad restoration.
    // Original food contributes HP only; its original medkit contributes
    // HP/bleeding, bandage bleeding only, anti-rad radiation decay only.
    // The exact Medusa's prior negative dose remains an independent
    // pending delta until the stock radiation update. Its zero wound
    // restore cannot remove any retained above-threshold wound rows.
    if(worn_radiation_paid&&!worn_medicine_paid)return false;
    if(worn_belt_treatment_paid){
        const auto rate=oxrmp::managed_supply::private_medusa_belt_rate(owner);
        if(!worn_medicine_paid||!armor||!rate||
           *rate!=oxrmp::managed_medusa_belt::stock_rate||!metabolism||!psyche||GodMode()||
           fis_zero(m_fMinWoundSize)||(radiation_restore!=0.f&&!worn_radiation_paid))return false;
    }
    if(worn_medicine_paid&&(!armor||!owner||(!worn_belt_treatment_paid&&(!owner->inventory().m_belt.empty()||medusa_due!=0.f))||
       (radiation_restore!=0.f&&!worn_radiation_paid)))return false;
    if(armor&&(bleeding_restore!=0.f||health_restore!=0.f||radiation_restore!=0.f)&&!worn_medicine_paid)return false;
    if(!std::isfinite(medusa_due)||medusa_due>0.f||
       medusa_due<oxrmp::managed_medusa_belt::stock_rate*oxrmp::managed_medusa_belt::max_elapsed||
       (medusa_due!=0.f&&(!metabolism||!psyche||GodMode())))return false;
    if(!std::isfinite(seconds)||seconds<=0.f||seconds>5.f||!OXRMP_CaptureWounds(owner,armor)||(metabolism&&!OXRMP_MetabolismClockReady(owner,armor))||
       !std::isfinite(bleeding_restore)||bleeding_restore<0.f||bleeding_restore>100.f||base+bleeding_restore>100.f||
       !std::isfinite(health_restore)||health_restore<0.f||health_restore>1.f||std::abs(health_base+health_restore)>100.f||
       !std::isfinite(radiation_restore)||radiation_restore<0.f||radiation_restore>1.f||
       (radiation_restore>0.f&&(!metabolism||!std::isfinite(rad_base+radiation_restore)||rad_base+radiation_restore>100.f))||
       !std::isfinite(Device.fTimeGlobal)||!std::isfinite(m_fInvulnerableTime)||!std::isfinite(m_fKillHitTreshold)||
       !std::isfinite(m_fLastChanceHealth)||!std::isfinite(m_fInvulnerableTimeDelta))return false;
    namespace meta=oxrmp::managed_metabolism;namespace mw=oxrmp::managed_wound;
    // Independent exact native binary32 radiation projection for the
    // coexistence lane. Entry proof guarantees zero native pending delta;
    // the external V13 clock supplies the only prior queued artifact dose.
    float expected_belt_rad=GetRadiation();
    if(worn_belt_treatment_paid){
        float delta=medusa_due;
        float rate=rad_base;
        if(radiation_restore>0.f)rate+=radiation_restore;
        // Stock UpdateRadiation tests the current condition, NOT the
        // pending artifact delta. Retain the order and exact float result.
        if(expected_belt_rad>0.f)delta-=rate*seconds;
        expected_belt_rad+=delta;clamp(expected_belt_rad,0.f,m_fRadiationMax);
        if(!std::isfinite(expected_belt_rad))return false;
    }
    std::optional<mw::Snapshot> expected_belt_wounds;
    if(worn_belt_treatment_paid){
        expected_belt_wounds=OXRMP_CaptureWounds(owner,armor);if(!expected_belt_wounds)return false;
        // Pinned native UpdateHealth computes bleeding from the current
        // real rows before applying the exact stock CWound incarnation.
        expected_belt_wounds->bleeding=!fis_zero(BleedingSpeed()*seconds*m_change_v.m_fV_Bleeding);
        const float heal=(base+bleeding_restore)*seconds;
        if(!std::isfinite(heal)||heal<0.f)return false;
        for(auto& row:expected_belt_wounds->rows){
            float total=0.f;for(auto word:row.size_bits)total+=mw::value(word);
            if(fis_zero(total)){row.size_bits.fill(0);continue;}
            for(auto& word:row.size_bits){const float size=mw::value(word)-heal;
                word=size<m_fMinWoundSize?0:mw::bits(size);}
        }
        expected_belt_wounds->rows.erase(std::remove_if(expected_belt_wounds->rows.begin(),expected_belt_wounds->rows.end(),[](const auto& row){
            return std::all_of(row.size_bits.begin(),row.size_bits.end(),[](auto word){return word==0;});}),expected_belt_wounds->rows.end());
        if(!mw::valid(*expected_belt_wounds))return false;
    }
    const auto before_psy=OXRMP_CapturePsyHealth(owner,armor);
    if(!before_psy||(psyche?(!metabolism||!OXRMP_PsyClockReady(owner,armor)):(*before_psy!=meta::one)))return false;
    const float psy_delta=psyche?m_change_v.m_fV_PsyHealth*seconds:0.f;
    if(!std::isfinite(psy_delta))return false;
    float expected_psy=mw::value(*before_psy)+psy_delta;clamp(expected_psy,0.f,m_fPsyHealthMax);
    const auto expected_psy_word=meta::capture_psy(expected_psy);if(!expected_psy_word)return false;
    if(GodMode()){
        // Actual stock AF_GODMODE_RT still updates satiety, but not the
        // ordinary radiation/health lane. No actor0 camera or booster call.
        if(metabolism&&psActorFlags.test(AF_GODMODE_RT)){
            SetConditionDeltaTime(seconds);UpdateSatiety();SetConditionDeltaTime(0.f);
            return OXRMP_CaptureMetabolism(owner,armor).has_value()&&OXRMP_CapturePsyHealth(owner,armor)==before_psy;
        }
        return OXRMP_CapturePsyHealth(owner,armor)==before_psy;
    }
    // Isolate only the exact existing stock bleeding/healing calculation.
    // CEntityCondition::UpdateHealth subtracts actual BleedingSpeed and calls
    // stock ChangeBleeding/CWound::Incarnation. Do not call full stock
    // UpdateCondition: it invokes actor0-specific UI/Lua and death callbacks.
    SetConditionDeltaTime(seconds);
    // Exact stock eBoostBleedingRestore modifies wound incarnation rate,
    // not HP, bleeding damage, or an arbitrary wound percentage. Temporarily
    // install it for this actual native tick then restore the actual base.
    BoostHpRestore(health_restore);
    BoostBleedingRestore(bleeding_restore);
    if(metabolism)UpdateSatiety(); // pinned original decay and HP/power influence
    // Independently verify the exact native HP delta after original
    // satiety and before stock wound/radiation health contributions.
    float expected_belt_hp_delta=m_fDeltaHealth;
    if(worn_belt_treatment_paid){
        const float bleeding=BleedingSpeed()*seconds*m_change_v.m_fV_Bleeding;
        expected_belt_hp_delta-=CanBeHarmed()?bleeding:0.f;
        expected_belt_hp_delta+=seconds*(health_base+health_restore);
        if(GetRadiation()>0.f)expected_belt_hp_delta-=CanBeHarmed()?m_change_v.m_fV_RadiationHealth*GetRadiation()*seconds:0.f;
    }
    CEntityCondition::UpdateHealth();
    m_change_v.m_fV_WoundIncarnation=base;m_change_v.m_fV_HealthRestore=health_base;
    if(metabolism){
        // Original stock CActor artifact update queued this owner's
        // actual negative radiation restore for the next condition pass.
        // Preserve the native addition order before its stock decay and
        // health consequence, then commit exactly as CEntityCondition.
        if(medusa_due!=0.f)ChangeRadiation(medusa_due);
        if(radiation_restore>0.f)BoostRadiationRestore(radiation_restore);
        CEntityCondition::UpdateRadiation(); // actual native decay plus health consequences
        m_change_v.m_fV_Radiation=rad_base;
    }
    if(psyche)CEntityCondition::UpdatePsyHealth(); // original elapsed stock psyche regeneration/decay, no camera/tutorial callback
    const bool psy_delta_exact=m_fDeltaPsyHealth==psy_delta;
    const bool health_delta_exact=!worn_belt_treatment_paid||mw::bits(m_fDeltaHealth)==mw::bits(expected_belt_hp_delta);
    // Exact pinned native last-chance/maximum clamp (MIN_HEALTH is
    // -0.01f in EntityCondition.cpp). Observe the actual commit below.
    float expected_belt_hp=GetHealth(),expected_belt_invulnerable=m_fInvulnerableTime;
    if(worn_belt_treatment_paid){
        if(Device.fTimeGlobal>m_fInvulnerableTime){
            if(expected_belt_hp>m_fKillHitTreshold&&expected_belt_hp+expected_belt_hp_delta<0.f){
                expected_belt_hp=m_fLastChanceHealth;
                expected_belt_invulnerable=Device.fTimeGlobal+m_fInvulnerableTimeDelta;
            }else expected_belt_hp+=expected_belt_hp_delta;
        }
        clamp(expected_belt_hp,-.01f,GetMaxHealth());
    }
    CEntityCondition::UpdateWounds();
    OXRMP_CommitHealthPowerDeltas();
    if(metabolism){m_fRadiation+=m_fDeltaRadiation;m_fDeltaRadiation=0.f;clamp(m_fRadiation,0.f,m_fRadiationMax);}
    if(psyche){m_fPsyHealth+=m_fDeltaPsyHealth;clamp(m_fPsyHealth,0.f,m_fPsyHealthMax);}
    m_fDeltaPsyHealth=0.f;
    m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    SetConditionDeltaTime(0.f);
    // Terminal HP still goes through the existing actual managed-life edge;
    // psyche is never interpreted as an artificial actor death.
    const bool belt_wounds_exact=!worn_belt_treatment_paid||!owner->g_Alive()||OXRMP_CaptureWounds(owner,armor)==expected_belt_wounds;
    const bool belt_condition_exact=!worn_belt_treatment_paid||(health_delta_exact&&belt_wounds_exact&&
        mw::bits(GetHealth())==mw::bits(expected_belt_hp)&&mw::bits(m_fInvulnerableTime)==mw::bits(expected_belt_invulnerable)&&
        mw::bits(GetRadiation())==mw::bits(expected_belt_rad));
    return belt_condition_exact&&psy_delta_exact&&meta::capture_psy(GetPsyHealth())==expected_psy_word&&std::isfinite(GetHealth())&&std::isfinite(GetPower())&&(!owner->g_Alive()||
        (OXRMP_CaptureWounds(owner,armor).has_value()&&(!metabolism||OXRMP_CaptureMetabolism(owner,armor).has_value())));
}
#include "managed_clock_change_native.hpp"
namespace oxrmp::native_guest {
bool HostParticipant::wound_clock_current(u64 step)const noexcept{
    // Every caller has just proved the actual body/step (or exact native
    // restore). Recheck the live clock owner without repeating anchor()'s
    // stock virtual can_save() callback merely to read the clock.
    if(managed_clock_change::checkpoint_blocked()||!wound_clock_bound_||step!=wound_clock_step_||
       thread_!=std::this_thread::get_id()||!scope_.active()||!registry_.alive()||!row_.alive()||!client_.alive()||
       !g_pGameLevel||g_bRendering)return false;
    auto* level=dynamic_cast<CLevel*>(g_pGameLevel);
    return level&&level==scope_.scene&&level->Server==scope_.server&&level->game&&
        managed_clock_change::current_step(wound_clock_step_,wound_clock_game_,step,level->GetGameTime());
}
bool HostParticipant::damage_wound_owner(const CCustomOutfit* armor)const noexcept{
    u64 step{};
    return ruck_&&body_native_exact(step)&&wound_clock_current(step)&&capture_wounds(step,armor).has_value();
}
std::optional<managed_wound::Snapshot> HostParticipant::capture_wounds(u64 step,const CCustomOutfit* armor)const noexcept{
    u64 actual{};if(!body_native_exact(actual)||actual!=step||!actor_)return {};
    return armor?actor_->conditions().OXRMP_CaptureWounds(actor_,armor):actor_->conditions().OXRMP_CaptureWounds(actor_);
}
bool HostParticipant::restore_wounds(u64 step,const managed_wound::Snapshot& snapshot)noexcept{
    auto* level=anchor();u64 actual{};
    if(!level||!actor_||!body_native_exact(actual)||actual!=step||wound_clock_bound_||
       !actor_->conditions().OXRMP_RestoreWounds(actor_,snapshot))return false;
    wound_clock_step_=step;wound_clock_game_=level->GetGameTime();wound_clock_bound_=true;
    return true;
}
std::optional<managed_metabolism::Snapshot> HostParticipant::capture_metabolism(u64 step,const CCustomOutfit* armor)const noexcept{
    u64 actual{};if(!body_native_exact(actual)||actual!=step||!actor_)return {};
    return armor?actor_->conditions().OXRMP_CaptureMetabolism(actor_,armor):actor_->conditions().OXRMP_CaptureMetabolism(actor_);
}
bool HostParticipant::restore_metabolism(u64 step,const managed_metabolism::Snapshot& snapshot)noexcept{
    u64 actual{};if(!actor_||!body_native_exact(actual)||actual!=step||!wound_clock_current(step)||metabolism_clock_bound_||
        !actor_->conditions().OXRMP_RestoreMetabolism(actor_,snapshot))return false;
    metabolism_clock_bound_=true;return true;
}
std::optional<u32> HostParticipant::capture_psy(u64 step,const CCustomOutfit* armor)const noexcept{
    u64 actual{};if(!actor_||!body_native_exact(actual)||actual!=step)return {};
    return armor?actor_->conditions().OXRMP_CapturePsyHealth(actor_,armor):actor_->conditions().OXRMP_CapturePsyHealth(actor_);
}
bool HostParticipant::restore_psy(u64 step,u32 word)noexcept{
    u64 actual{};if(!actor_||!ruck_||!metabolism_clock_bound_||psy_clock_bound_||!body_native_exact(actual)||actual!=step||
       !wound_clock_current(step)||!actor_->conditions().OXRMP_RestorePsyHealth(actor_,word))return false;
    psy_clock_bound_=true;return true;
}
bool HostParticipant::advance_wound_clock(u64 step)noexcept{
    auto* level=anchor();u64 actual{};
    if(managed_clock_change::checkpoint_blocked()||!level||!actor_||!body_native_exact(actual)||actual!=step)return false;
    const auto* armor=committed_jacket();
    if(actor_->GetOutfit()&&!armor)return false;
    const auto snapshot=capture_wounds(step,armor);if(!snapshot||(metabolism_clock_bound_&&!capture_metabolism(step,armor)))return false;
    const auto actual_psy=capture_psy(step,armor);
    if(!actual_psy||(psy_clock_bound_?(!metabolism_clock_bound_||!actor_->conditions().OXRMP_PsyClockReady(actor_,armor)):
       (*actual_psy!=managed_metabolism::one)))return false;
    const u64 game_time=level->GetGameTime(); // exact pinned stock UpdateConditionTime source in SP
    if(!wound_clock_bound_){
        // Fresh/native-restored clear state may start a clock once. A live
        // inherited wound with unknown clock provenance must fail closed.
        if(!snapshot->rows.empty()||snapshot->bleeding)return false;
        wound_clock_step_=step;wound_clock_game_=game_time;wound_clock_bound_=true;return true;
    }
    // Pre-writer and normal owner frame can reborrow one solved step. Do not
    // double age a wound or discard elapsed game time on an equal step.
    if(step<wound_clock_step_||game_time<wound_clock_game_)return false;
    if(step==wound_clock_step_)
        return managed_clock_change::current_step(wound_clock_step_,wound_clock_game_,step,game_time);
    const auto elapsed=game_time-wound_clock_game_;
    const bool live=!snapshot->rows.empty()||snapshot->bleeding;
    if(elapsed&&(live||wound_medicine_.active()||metabolism_clock_bound_)){
        if(elapsed>5000||!prepare_damage_difficulty())return false;
        const float seconds=float(elapsed)/1000.f;
        // Stock UpdateBoosters precedes the condition update: a boost that
        // expires during the interval does not contribute to that tick.
        // GodMode freezes normal boosters, except stock AF_GODMODE_RT.
        const bool worn_paid=armor&&wound_medicine_.active();
        const bool worn_rad_paid=worn_paid&&worn_medicine_radiation_paid_;
        const bool worn_belt_treatment_paid=worn_paid&&worn_medicine_belt_!=0;
        if(worn_belt_treatment_paid&&(!ruck_||ruck_->exact_active_medusa_belt()!=std::optional<u16>{worn_medicine_belt_}))return false;
        if(wound_medicine_.active()&&(worn_medicine_armor_!=armor||
           (worn_paid&&(!worn_medicine_role_.same(active_role_)||worn_medicine_radiation_paid_!=wound_medicine_.radiation_active()||
                       !ruck_||(!worn_belt_treatment_paid&&(ruck_->medusa_delta_pending()||
                       !actor_->inventory().m_belt.empty()))||GodMode()))))return false;
        const auto restore=wound_medicine_.advance(seconds,level->GetGameTimeFactor(),!GodMode()||psActorFlags.test(AF_GODMODE_RT));
        std::optional<managed_supply::StockRuck::MedusaTick> medusa;
        if(ruck_&&ruck_->medusa_clock_known()){
            if(!metabolism_clock_bound_||!psy_clock_bound_)return false;
            medusa=ruck_->plan_medusa_tick(seconds);if(!medusa||
               (worn_belt_treatment_paid&&medusa->belt!=worn_medicine_belt_)||
               ((medusa->belt||medusa->due!=0.f)&&(GodMode()||(wound_medicine_.active()&&!worn_belt_treatment_paid))))return false;
        }else if(!actor_->inventory().m_belt.empty())return false;
        if(!restore||!actor_->conditions().OXRMP_TickWounds(actor_,seconds,restore->bleeding,restore->hp,metabolism_clock_bound_,psy_clock_bound_,restore->radiation,armor,medusa?medusa->due:0.f,worn_paid,worn_rad_paid,worn_belt_treatment_paid))return false;
        if(worn_paid)worn_medicine_radiation_paid_=wound_medicine_.radiation_active();
        if(!wound_medicine_.active()){worn_medicine_armor_=nullptr;worn_medicine_role_={};worn_medicine_radiation_paid_=false;worn_medicine_belt_=0;}
        if(medusa&&!ruck_->commit_medusa_tick(*medusa))return false; // no retry of uncertain native condition effect
    }
    // A real clear state can rebase across a clock gap because no latent
    // wound progression would be discarded. Nonempty wounds cannot.
    wound_clock_step_=step;wound_clock_game_=game_time;return true;
}
}
