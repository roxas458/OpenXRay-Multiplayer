#include "managed_zone_damage_native.hpp"
#include "managed_projectile.hpp"
namespace oxrmp::native_guest {
bool HostParticipant::prepare_zone_damage(ALife::EHitType type,const CCustomOutfit* armor,bool stock_field){
    const bool worn_field=stock_field&&armor&&managed_zone_damage::stock_field_type(type);
    if(stock_field&&!worn_field)return false;
    if(armor&&((!managed_zone_damage::worn_condition_type(type)&&!worn_field)||!wound_clock_bound_||!metabolism_clock_bound_||!psy_clock_bound_))return false;
    if(!actor_||!g_actor||(wound_clock_bound_&&!damage_wound_owner(armor))||!prepare_damage_bones(armor)||
       !actor_->conditions().OXRMP_ZoneDamageReady(actor_,type,wound_clock_bound_,metabolism_clock_bound_,psy_clock_bound_,armor,false,worn_field))return false;
    if(worn_field){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(GodMode()||armor!=committed_jacket()||!actor_->OXRMP_NoCombatCallbacks())return false;
#else
        return false;
#endif
    }
    if(type==ALife::eHitTypeRadiation||type==ALife::eHitTypeTelepatic){
        u64 step{};
        if(!metabolism_clock_bound_||!damage_wound_owner(armor)||!body_native_exact(step)||!capture_metabolism(step,armor)||
           actor_->conditions().GetHitImmunity(type)!=g_actor->conditions().GetHitImmunity(type)||
           (type==ALife::eHitTypeTelepatic&&(!psy_clock_bound_||!capture_psy(step,armor))))return false;
        return true;
    }
    if(type==ALife::eHitTypeStrike)
        return actor_->conditions().GetHitImmunity(type)==g_actor->conditions().GetHitImmunity(type);
    // Stock LightBurn deliberately uses the same immunity as Burn. Require
    // exact current local difficulty coefficients, not a zone's guessed HP.
    for(auto immunity_type:{ALife::eHitTypeBurn,ALife::eHitTypeShock,ALife::eHitTypeChemicalBurn})
        if(actor_->conditions().GetHitImmunity(immunity_type)!=g_actor->conditions().GetHitImmunity(immunity_type))return false;
    return true;
}
bool HostParticipant::apply_zone_damage(const managed_zone_damage::Impact& hit,const managed_projectile::ArmorImpact* armor,bool* attempted){
    if(attempted)*attempted=false;
    const bool worn_field=armor&&hit.field&&managed_zone_damage::field_kind(hit.type);
    if(!managed_zone_damage::valid(hit)||(armor&&(!armor->outfit||!attempted||(hit.field&&!worn_field)||hit.count!=1)))return false;
    const auto type=managed_zone_damage::stock_type(hit.type);if(!type||!prepare_zone_damage(*type,armor?armor->outfit:nullptr,worn_field)||!projectile_bones_)return false;
    // Actual stock CMosquitoBald passes bone 0. Read back that managed
    // actor's genuine loaded native scale; never a radius-based HP guess.
    float hp{},wound{};actor_->CDamageManager::HitScale(hit.bone,hp,wound,false);
    // Native CRadioactiveZone uses BI_NONE: the actual stock default damage
    // factors matter for the original light-burn field as well as range proof.
    if(hit.field){if(!std::isfinite(hp)||hp<0.f||hp>1000.f||!std::isfinite(wound)||wound<0.f||wound>1000.f)return false;}
    else if(hp!=projectile_health_[0]||wound!=projectile_wound_[0])return false;
    if(GodMode())return !armor;
    return actor_->conditions().OXRMP_ApplyZoneDamage(actor_,*type,hit.bone,hit.power,Fvector().set(hit.direction[0],hit.direction[1],hit.direction[2]),wound_clock_bound_,metabolism_clock_bound_,psy_clock_bound_,hit.secondary,hit.count,false,false,armor,attempted);
}
}
bool CActorCondition::OXRMP_ZoneDamageReady(const CActor* owner,ALife::EHitType type,bool durable_wounds,bool durable_metabolism,bool durable_psy,const CCustomOutfit* armor,bool scripted_telepatic,bool worn_field)const noexcept{
    if(scripted_telepatic&&type!=ALife::eHitTypeTelepatic)return false;
    if(worn_field&&(!armor||scripted_telepatic||!oxrmp::managed_zone_damage::stock_field_type(type)))return false;
    if(armor&&((!oxrmp::managed_zone_damage::worn_condition_type(type)&&!scripted_telepatic&&!worn_field)||!durable_wounds||!durable_metabolism||!durable_psy))return false;
    if(!OXRMP_ProjectileDamageReady(owner,durable_wounds,false,armor)||!oxrmp::managed_zone_damage::from_stock(type))return false;
    if(type==ALife::eHitTypeRadiation){
        const auto immunity=GetHitImmunity(type);
        return durable_wounds&&durable_metabolism&&OXRMP_MetabolismClockReady(owner,armor)&&
            m_fBoostRadiationProtection==0.f&&m_fBoostRadiationImmunity==0.f&&
            std::isfinite(immunity)&&immunity>=0.f&&immunity<=1000.f;
    }
    if(type==ALife::eHitTypeTelepatic){
        const auto immunity=GetHitImmunity(type);
        return durable_wounds&&durable_metabolism&&durable_psy&&OXRMP_MetabolismClockReady(owner,armor)&&OXRMP_PsyClockReady(owner,armor)&&
            m_fBoostTelepaticProtection==0.f&&m_fBoostTelepaticImmunity==0.f&&
            std::isfinite(immunity)&&immunity>=0.f&&immunity<=1000.f;
    }
    if(type==ALife::eHitTypeStrike){
        const auto immunity=GetHitImmunity(type);
        return durable_wounds&&durable_metabolism&&OXRMP_CaptureMetabolism(owner,armor).has_value()&&
            m_fBoostStrikeImmunity==0.f&&std::isfinite(immunity)&&immunity>=0.f&&immunity<=1000.f;
    }
    return m_fBoostBurnImmunity==0.f&&m_fBoostShockImmunity==0.f&&m_fBoostChemicalBurnImmunity==0.f&&m_fBoostChemicalBurnProtection==0.f;
}
bool CActorCondition::OXRMP_ApplyZoneDamage(CActor* owner,ALife::EHitType type,u16 bone,float power,const Fvector& dir,bool durable_wounds,bool durable_metabolism,bool durable_psy,bool secondary,u8 count,bool scripted_telepatic,bool first_wave,
        const oxrmp::managed_projectile::ArmorImpact* armor,bool* attempted,bool protected_zero) noexcept{
    if(attempted)*attempted=false;
    const bool field=bone==BI_NONE;
    const auto kind=oxrmp::managed_zone_damage::from_stock(type);
    const bool worn_surge=armor&&scripted_telepatic&&type==ALife::eHitTypeTelepatic&&!first_wave;
    const bool worn_field=armor&&field&&kind&&oxrmp::managed_zone_damage::field_kind(*kind)&&!scripted_telepatic&&!first_wave;
    if(armor&&(!attempted||!armor->outfit||armor->adds_wound!=(worn_surge||worn_field)||
       (!oxrmp::managed_zone_damage::worn_condition_type(type)&&!worn_surge&&!worn_field)||
       (field&&!worn_field)||count!=1||first_wave||!std::isfinite(armor->effective)||armor->effective<0.f||armor->effective>power))return false;
    const auto* outfit=armor?armor->outfit:nullptr;
    // The independently proven original script hit uses the same stock
    // bone 0 and direction, but is NOT a native zone pulse or secondary hit.
    if(first_wave&&!scripted_telepatic)return false;
    if(protected_zero&&(!scripted_telepatic||first_wave||power!=0.f||type!=ALife::eHitTypeTelepatic))return false;
    if(scripted_telepatic&&(type!=ALife::eHitTypeTelepatic||field||secondary||count!=1||
       dir.x!=0.f||dir.y!=0.f||dir.z!=1.f||(first_wave?power!=2.5f:power>1.f)))return false;
    if(!OXRMP_ZoneDamageReady(owner,type,durable_wounds,durable_metabolism,durable_psy,outfit,scripted_telepatic,worn_field)||!std::isfinite(power)||power>1000.f||!_valid(dir)||
       (field?(!kind||!oxrmp::managed_zone_damage::field_kind(*kind)||!durable_wounds||!durable_metabolism||
        !OXRMP_MetabolismClockReady(owner,outfit)||secondary||count<1||count>3||power<=0.f||dir.x!=0.f||dir.y!=0.f||dir.z!=0.f):
        (count!=1||bone!=0||(!protected_zero&&power<=((secondary||scripted_telepatic)?0.f:.01f)))))return false;
    // Original field power and psychic/radiation effects can change even
    // when CanBeHarmed() suppresses HP. Only actual stock GodMode suppresses
    // the entire accepted hit.
    if(!field&&type!=ALife::eHitTypeRadiation&&type!=ALife::eHitTypeTelepatic&&!CanBeHarmed())return !armor;
    auto* k=owner->Visual()?owner->Visual()->dcast_PKinematics():nullptr;if(!k||!k->LL_BoneCount())return false;
    float scale{},wound{};owner->CDamageManager::HitScale(bone,scale,wound,false);
    if(!std::isfinite(scale)||scale<0.f||scale>1000.f||!std::isfinite(wound)||wound<0.f||wound>1000.f)return false;
    const auto before_h=m_fHitBoneScale,before_w=m_fWoundBoneScale;m_fHitBoneScale=scale;m_fWoundBoneScale=wound;
    Fvector actual_direction=dir;
    SHit hit(power,actual_direction,nullptr,bone,Fvector().set(0,0,0),0.f,type,0.f,false);
    hit.add_wound=false;
    if(worn_surge||worn_field)hit.add_wound=armor->adds_wound; // original CActor::Hit sets true; ConditionHit clears it in each admitted stock field or psychic branch
    if(type==ALife::eHitTypeRadiation){
        namespace mw=oxrmp::managed_wound;
        const auto before=OXRMP_CaptureMetabolism(owner,outfit);const auto wounds=OXRMP_CaptureWounds(owner,outfit);
        const auto psy=worn_field?OXRMP_CapturePsyHealth(owner,outfit):std::nullopt;
        const auto hp=GetHealth();
        const float one_delta=(armor?armor->effective:power)*GetHitImmunity(type);
        if(!before||!wounds||(worn_field&&!psy)||!std::isfinite(one_delta)||one_delta<0.f){
            m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;return false;
        }
        auto expected=*before;
        // Stock sends one GE_HIT for EACH dose; CEntity::Hit calls its
        // CalcCondition/UpdateCondition for each. Commit and clamp each
        // actual dose, preserving binary32 rounding instead of summing
        // a batch delta and adding it to the old dose only once.
        for(u8 i=0;i<count;++i){
            if(worn_field)*attempted=true;
            const bool no_wound=CEntityCondition::ConditionHit(&hit)==nullptr;
            const bool stock_delta=no_wound&&m_fDeltaRadiation==one_delta&&m_fDeltaHealth==0.f&&m_fDeltaPower==0.f&&m_fDeltaPsyHealth==0.f;
            if(!stock_delta){m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;
                m_fDeltaRadiation=0.f;m_fDeltaHealth=0.f;m_fDeltaPower=0.f;m_fDeltaPsyHealth=0.f;return false;}
            float dose=mw::value(expected.radiation_bits)+one_delta;clamp(dose,0.f,m_fRadiationMax);
            expected.radiation_bits=mw::bits(dose);
            m_fRadiation+=m_fDeltaRadiation;m_fDeltaRadiation=0.f;clamp(m_fRadiation,0.f,m_fRadiationMax);
            const auto actual=OXRMP_CaptureMetabolism(owner,outfit);const auto actual_wounds=OXRMP_CaptureWounds(owner,outfit);
            if(!actual||*actual!=expected||GetHealth()!=hp||(worn_field&&OXRMP_CapturePsyHealth(owner,outfit)!=psy)||!actual_wounds||*actual_wounds!=*wounds){
                m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;return false;}
        }
        m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;return true;
    }
    if(field){
        namespace meta=oxrmp::managed_metabolism;namespace mw=oxrmp::managed_wound;
        const bool psyche=type==ALife::eHitTypeTelepatic,thermal=type==ALife::eHitTypeLightBurn;
        // The original naked acidic, thermal and psychic field paths and
        // the separately proven one-dose worn field path. BI_NONE
        // differs from both the ordinary bone-0 anomaly and scripted surge.
        const auto before=OXRMP_CaptureMetabolism(owner,outfit);const auto wounds=OXRMP_CaptureWounds(owner,outfit);
        const auto initial_psy=OXRMP_CapturePsyHealth(owner,outfit);
        const float immunity=GetHitImmunity(thermal?ALife::eHitTypeBurn:type);
        const float effective=(armor?armor->effective:power)*immunity;
        const float lost=thermal?effective*m_fHealthHitPart*scale:effective*m_fHealthHitPart;
        const float power_delta=-(effective*m_fPowerHitPart),psy_delta=psyche?-effective:0.f;
        const auto reset=[&]{m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;
            m_fDeltaHealth=0.f;m_fDeltaPower=0.f;m_fDeltaRadiation=0.f;m_fDeltaPsyHealth=0.f;};
        if((!psyche&&!thermal&&type!=ALife::eHitTypeChemicalBurn)||!before||!wounds||!initial_psy||
           !std::isfinite(immunity)||immunity<0.f||immunity>1000.f||!std::isfinite(effective)||effective<0.f||
           !std::isfinite(lost)||!std::isfinite(power_delta)||!std::isfinite(psy_delta)){
            reset();return false;}
        auto expected=*before;auto expected_psy=initial_psy;
        for(u8 i=0;i<count;++i){
            // Exactly one original stock hit's condition commit at a time.
            // In particular a first dose can trigger stock last-chance
            // invulnerability, which must protect subsequent doses' HP.
            const float hp_delta=CanBeHarmed()?-lost:0.f;
            float expected_hp=GetHealth(),expected_invulnerability=m_fInvulnerableTime;
            if(Device.fTimeGlobal>m_fInvulnerableTime){
                const float raw=expected_hp+hp_delta;
                if(expected_hp>m_fKillHitTreshold&&raw<0.f){
                    expected_hp=m_fLastChanceHealth;expected_invulnerability=Device.fTimeGlobal+m_fInvulnerableTimeDelta;
                }else expected_hp=raw;
            }
            // Stock CEntityCondition.cpp MIN_HEALTH and native maximum.
            clamp(expected_hp,-.01f,GetMaxHealth());
            float next_power=mw::value(expected.power_bits)+power_delta;clamp(next_power,0.f,GetMaxPower());
            expected.power_bits=mw::bits(next_power);
            float next_psy=mw::value(*expected_psy)+psy_delta;clamp(next_psy,0.f,m_fPsyHealthMax);
            expected_psy=meta::capture_psy(next_psy);
            if(!std::isfinite(expected_hp)||!std::isfinite(expected_invulnerability)||!expected_psy||!meta::valid(expected)){
                reset();return false;}
            if(worn_field)*attempted=true; // one actual stock wear/dose, never an unreceipted batch
            const bool no_wound=CEntityCondition::ConditionHit(&hit)==nullptr;
            if(!no_wound||m_fHealthLost!=lost||m_fDeltaHealth!=hp_delta||m_fDeltaPower!=power_delta||
               m_fDeltaRadiation!=0.f||m_fDeltaPsyHealth!=psy_delta){reset();return false;}
            OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
            m_fPsyHealth+=m_fDeltaPsyHealth;m_fDeltaPsyHealth=0.f;clamp(m_fPsyHealth,0.f,m_fPsyHealthMax);
            const auto actual=meta::capture(m_fSatiety,GetRadiation(),GetPower(),GetMaxPower());
            if(GetHealth()!=expected_hp||m_fInvulnerableTime!=expected_invulnerability||!actual||*actual!=expected||
               meta::capture_psy(GetPsyHealth())!=expected_psy){reset();return false;}
            if(!owner->g_Alive()){reset();return true;} // genuine terminal receipt, existing party rollback owns the edge
            const auto actual_wounds=OXRMP_CaptureWounds(owner,outfit);
            if(!actual_wounds||*actual_wounds!=*wounds||OXRMP_CapturePsyHealth(owner,outfit)!=expected_psy){reset();return false;}
        }
        reset();return true;
    }
    if(type==ALife::eHitTypeTelepatic){
        namespace meta=oxrmp::managed_metabolism;namespace mw=oxrmp::managed_wound;
        const auto before=OXRMP_CaptureMetabolism(owner,outfit);
        const auto psyche=OXRMP_CapturePsyHealth(owner,outfit);const auto wounds=OXRMP_CaptureWounds(owner,outfit);
        // The real stock telepathic branch has no bone HP multiplier and
        // does not generate a wound. Original worn surge has the actual
        // stock armor preview; ordinary psychic anomalies remain unarmored.
        // Any equipped original Medusa is independently proven neutral for
        // this hit type by the private exact native belt recipe.
        const float effective=(armor?armor->effective:power)*GetHitImmunity(type);
        const float hp_delta=CanBeHarmed()?-(effective*m_fHealthHitPart):0.f;
        const float power_delta=-(effective*m_fPowerHitPart);
        if(!before||!psyche||!wounds||!std::isfinite(effective)||!std::isfinite(hp_delta)||!std::isfinite(power_delta)){
            m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;return false;
        }
        float expected_hp=GetHealth(),expected_invulnerability=m_fInvulnerableTime;
        if(Device.fTimeGlobal>m_fInvulnerableTime){
            const float raw=expected_hp+hp_delta;
            if(expected_hp>m_fKillHitTreshold&&raw<0.f){
                expected_hp=m_fLastChanceHealth;expected_invulnerability=Device.fTimeGlobal+m_fInvulnerableTimeDelta;
            }else expected_hp=raw;
        }
        clamp(expected_hp,-.01f,GetMaxHealth());
        if(!std::isfinite(expected_hp)||!std::isfinite(expected_invulnerability)){m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;return false;}
        float expected_psy=mw::value(*psyche)-effective;clamp(expected_psy,0.f,m_fPsyHealthMax);
        const auto expected_psy_word=meta::capture_psy(expected_psy);
        auto expected=*before;float expected_power=GetPower()+power_delta;clamp(expected_power,0.f,GetMaxPower());
        expected.power_bits=mw::bits(expected_power);
        if(!expected_psy_word||!meta::valid(expected)){m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;return false;}
        // This is the original stock condition hit, not a periodic health
        // approximation. Verify the actual accumulated native deltas before
        // committing them, leaving native last-chance semantics in stock.
        if(worn_surge)*attempted=true; // actual native wear happens inside stock HitOutfitEffect
        const bool no_wound=CEntityCondition::ConditionHit(&hit)==nullptr;
        const bool stock_delta=no_wound&&m_fHealthLost==effective*m_fHealthHitPart&&m_fDeltaPsyHealth==-effective&&m_fDeltaHealth==hp_delta&&
            m_fDeltaPower==power_delta&&m_fDeltaRadiation==0.f;
        m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;
        if(!stock_delta){m_fDeltaPsyHealth=0.f;m_fDeltaHealth=0.f;m_fDeltaPower=0.f;m_fDeltaRadiation=0.f;return false;}
        OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
        m_fPsyHealth+=m_fDeltaPsyHealth;m_fDeltaPsyHealth=0.f;clamp(m_fPsyHealth,0.f,m_fPsyHealthMax);
        const auto actual_metabolism=meta::capture(m_fSatiety,GetRadiation(),GetPower(),GetMaxPower());
        if(!std::isfinite(GetHealth())||GetHealth()!=expected_hp||m_fInvulnerableTime!=expected_invulnerability||!actual_metabolism||*actual_metabolism!=expected||
           meta::capture_psy(GetPsyHealth())!=expected_psy_word)return false;
        // A genuine terminal HP still belongs to the existing native life
        // rollback edge. Zero psyche alone is NOT native actor death.
        if(!owner->g_Alive())return true;
        const auto actual_wounds=OXRMP_CaptureWounds(owner,outfit);const auto actual_psy=OXRMP_CapturePsyHealth(owner,outfit);
        return actual_wounds&&*actual_wounds==*wounds&&actual_psy==expected_psy_word;
    }
    // Actual no-wound zone HP/power. Stock Burn and LightBurn share
    // Burn immunity and the bone HP multiplier; chemical and shock do not
    // use that multiplier. Stock Strike is also no-wound and unscaled;
    // its actual raw source is the one independently proven gravity lane.
    // The armor preview is the original effective power BEFORE these
    // stock condition branches. Also verify the naked Strike receiver.
    const bool strike=type==ALife::eHitTypeStrike,checked=armor||strike;
    const auto before=checked?OXRMP_CaptureWounds(owner,outfit):std::nullopt;
    const auto physiology=strike?OXRMP_CaptureMetabolism(owner,outfit):std::nullopt;
    const bool burn=type==ALife::eHitTypeBurn||type==ALife::eHitTypeLightBurn;
    const auto immunity=checked?GetHitImmunity(burn?ALife::eHitTypeBurn:type):0.f;
    const float effective=checked?(armor?armor->effective:power)*immunity:0.f;
    const float expected_hp=burn?effective*m_fHealthHitPart*scale:effective*m_fHealthHitPart;
    const float expected_power=effective*m_fPowerHitPart;
    if(checked&&(!before||!std::isfinite(immunity)||immunity<0.f||immunity>1000.f||
       !std::isfinite(expected_hp)||!std::isfinite(expected_power)||(strike&&!physiology))){
        m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;return false;
    }
    auto expected_physiology=physiology;
    if(expected_physiology){float after=GetPower()-expected_power;clamp(after,0.f,GetMaxPower());
        expected_physiology->power_bits=oxrmp::managed_wound::bits(after);}
    CWound* actual{};
    try{if(attempted)*attempted=true;actual=CEntityCondition::ConditionHit(&hit);}catch(...){
        m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;m_fDeltaHealth=0.f;m_fDeltaPower=0.f;return false;
    }
    const bool stock_result=!checked||(!actual&&m_fHealthLost==expected_hp&&m_fDeltaHealth==-expected_hp&&m_fDeltaPower==-expected_power&&
        m_fDeltaRadiation==0.f&&m_fDeltaPsyHealth==0.f);
    OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;
    if(!stock_result||!std::isfinite(GetHealth())||!std::isfinite(GetPower()))return false;
    if(!owner->g_Alive())return true; // actual native terminal/rollback owner
    if(checked&&OXRMP_CaptureWounds(owner,outfit)!=before)return false;
    return !strike||OXRMP_CaptureMetabolism(owner,outfit)==expected_physiology;
}
