#include "managed_stock_medusa.hpp"
// Damage scales come from the actual local stock actor damage profile and
// actual managed skeleton. No weapon/health values are provided by a client.
#include "managed_projectile.hpp"
#include <cstdlib>
#include <algorithm>
#include "Wound.h"
#include "oxrmp/managed_wound.hpp"
namespace oxrmp::native_guest {
namespace {
struct ProjectileRecipe {
    u16 count{};std::array<float,64> health{},wound{};
};
std::optional<std::array<float,4>> damage_fields(const char* raw){
    if(!raw||!*raw||xr_strlen(raw)>128||!managed_projectile::damage_columns_fit(raw,sizeof(string32)))return {};
    const auto count=_GetItemCount(raw);if(count<3||count>4)return {};
    std::array<float,4> fields{};const char* p=raw;
    for(int i=0;i<count;++i){
        char* end=nullptr;const float v=std::strtof(p,&end);
        if(end==p||!std::isfinite(v)||v<(i==1?-1000.f:0.f)||v>1000.f)return {};
        if(i==1){const auto integer=std::strtol(p,nullptr,10); // reject out-of-range stock atoi before reload
            if(integer< -1000||integer>1000||float(integer)!=v)return {}; // stock middle marker may be -1
        }

        fields[i]=v;p=guest_actor::whitespace(end);
        if(i+1<count){if(*p!=',')return {};p=guest_actor::whitespace(p+1);}
    }
    if(*p)return {};return fields;
}
std::optional<ProjectileRecipe> damage_recipe(IKinematics& k){
    if(!pSettings||!pSettings->section_exist("actor")||!k.LL_BoneCount()||k.LL_BoneCount()>64)return {};
    ProjectileRecipe result;result.count=k.LL_BoneCount();result.health.fill(1.f);result.wound.fill(1.f);
    // This is the exact stock CDamageManager::reload("actor","damage",...)
    // default branch when the local actor has no damage line.
    if(!pSettings->line_exist("actor","damage"))return result;
    const auto* section=pSettings->r_string("actor","damage");if(!section||!*section||xr_strlen(section)>127||!pSettings->section_exist(section))return {};
    if(pSettings->line_exist(section,"default")){
        const auto f=damage_fields(pSettings->r_string(section,"default"));if(!f)return {};
        result.health.fill((*f)[0]);result.wound.fill((*f)[2]);
    }
    std::array<bool,64> seen{};
    for(const auto& row:pSettings->r_section(section).Data){
        if(!row.first.c_str()||!row.second.c_str())return {};
        if(!std::strcmp(row.first.c_str(),"default"))continue;
        const auto bone=k.LL_BoneID(row.first);if(bone==BI_NONE||bone>=result.count||seen[bone])return {};
        const auto f=damage_fields(row.second.c_str());if(!f)return {};
        if(!bone&&(fis_zero((*f)[0])||fis_zero((*f)[2])))return {}; // stock hard assertion
        result.health[bone]=(*f)[0];result.wound[bone]=(*f)[2];seen[bone]=true;
    }
    return result;
}
}
bool HostParticipant::prepare_damage_bones(const CCustomOutfit* armor){
    auto* level=anchor();if(!level||!level->game||!OnServer()||GameID()!=eGameIDSingle||!active_body_intact()||!resources_||
       !actor_||(wound_clock_bound_&&!damage_wound_owner(armor))||!actor_->conditions().OXRMP_ProjectileDamageReady(actor_,wound_clock_bound_,false,armor)||!managed_supply::private_medusa_belt_rate(actor_)||actor_->GetOutfit()!=armor||
       actor_->inventory().ItemFromSlot(HELMET_SLOT)||!prepare_damage_difficulty())return false;
    auto* k=actor_->Visual()?actor_->Visual()->dcast_PKinematics():nullptr;
    if(!k||!k->LL_BoneCount()||k->LL_BoneCount()>64)return false;
    if(!projectile_bones_){
        const auto recipe=damage_recipe(*k);if(!recipe)return false;
        // Actual stock CDamageManager was _construct'ed in the private
        // actor base. Run only its data reload, never CActor::OnChangeVisual.
        actor_->CDamageManager::reload("actor","damage",pSettings);
        for(u16 bone=0;bone<recipe->count;++bone){float hp{},wound{};
            actor_->CDamageManager::HitScale(bone,hp,wound,false);
            if(hp!=recipe->health[bone]||wound!=recipe->wound[bone])return false;
        }
        projectile_health_=recipe->health;projectile_wound_=recipe->wound;projectile_bones_=recipe->count;
    }
    return projectile_bones_==k->LL_BoneCount();
}
bool HostParticipant::prepare_projectile_damage(const CCustomOutfit* armor){
    return prepare_damage_bones(armor)&&actor_->conditions().GetHitImmunity(ALife::eHitTypeFireWound)==g_actor->conditions().GetHitImmunity(ALife::eHitTypeFireWound);
}
bool HostParticipant::prepare_melee_damage(const CCustomOutfit* armor){
    return wound_clock_bound_&&damage_wound_owner(armor)&&prepare_damage_bones(armor)&&actor_->conditions().OXRMP_ProjectileDamageReady(actor_,true,true,armor)&&
        actor_->conditions().GetHitImmunity(ALife::eHitTypeWound)==g_actor->conditions().GetHitImmunity(ALife::eHitTypeWound);
}
bool HostParticipant::apply_projectile_damage(const managed_projectile::Impact& hit,const managed_projectile::ArmorImpact* armor,bool* attempted){
    if(attempted)*attempted=false;
    if(armor&&(!hit.durable_wounds||!armor->outfit||!attempted))return false;
    if(!managed_projectile::valid(hit)||hit.durable_wounds!=wound_clock_bound_||(hit.melee?!prepare_melee_damage(armor?armor->outfit:nullptr):!prepare_projectile_damage(armor?armor->outfit:nullptr)))return false;
    auto* k=actor_->Visual()->dcast_PKinematics();
    if(!k||hit.bone>=projectile_bones_||k->LL_GetData(hit.bone).game_mtl_idx!=hit.material||(hit.melee&&hit.bone!=k->LL_GetBoneRoot()))return false;
    float hp{},wound{};actor_->CDamageManager::HitScale(hit.bone,hp,wound,false);
    if(hp!=projectile_health_[hit.bone]||wound!=projectile_wound_[hit.bone])return false;
    if(GodMode())return !armor; // armed wear cannot succeed without a stock hit
    return actor_->conditions().OXRMP_ApplyProjectileDamage(actor_,hit.bone,hit.power,hit.ap,Fvector().set(hit.direction[0],hit.direction[1],hit.direction[2]),hit.durable_wounds,hit.melee,armor,attempted);
}
}
// Immediate native HP/power part of an exact already-resolved stock firearm
// or original native melee marker. Stock actor SP clears aim_bullet. The
// original native armor receiver (when scoped) precedes immunity and bone scale. Secondary wound/script/UI/AI events are NOT
// supported on this isolated role except the separately durable exact
// CWound owner. No stale hitter pointer is retained.
bool CActorCondition::OXRMP_ProjectileDamageReady(const CActor* owner,bool durable_wounds,bool melee,const CCustomOutfit* armor)const noexcept{
    return owner&&owner==m_object&&owner!=g_actor&&owner->g_Alive()&&OXRMP_MotionConditionLoaded(owner)&&
       owner->inventory().GetOwner()==static_cast<const CInventoryOwner*>(owner)&&oxrmp::managed_supply::private_medusa_belt_rate(owner)&&
       owner->GetOutfit()==armor&&(armor?durable_wounds:!owner->inventory().ItemFromSlot(OUTFIT_SLOT))&&!owner->inventory().ItemFromSlot(HELMET_SLOT)&&
       (durable_wounds?OXRMP_CaptureWounds(owner,armor).has_value():m_WoundVector.empty()&&!m_bIsBleeding)&&m_booster_influences.empty()&&m_fBoostFireWoundImmunity==0.f&&(!melee||m_fBoostWoundImmunity==0.f)&&
       m_fDeltaHealth==0.f&&m_fDeltaPower==0.f&&m_fDeltaRadiation==0.f&&m_fDeltaPsyHealth==0.f&&
       std::isfinite(m_fHealthHitPart)&&m_fHealthHitPart>=0.f&&m_fHealthHitPart<=100.f&&
       std::isfinite(m_fPowerHitPart)&&m_fPowerHitPart>=0.f&&m_fPowerHitPart<=100.f&&
       std::isfinite(Device.fTimeGlobal)&&std::isfinite(m_fInvulnerableTime)&&std::isfinite(m_fKillHitTreshold)&&
       std::isfinite(m_fLastChanceHealth)&&std::isfinite(m_fInvulnerableTimeDelta)&&GetMaxHealth()==1.f&&
       std::isfinite(GetHealth())&&GetHealth()>0.f&&GetHealth()<=1.f&&std::isfinite(GetPower())&&std::isfinite(GetMaxPower())&&
       GetPower()>=0.f&&GetPower()<=GetMaxPower()&&GetMaxPower()<=1.f;
}
bool CActorCondition::OXRMP_ApplyProjectileDamage(CActor* owner,u16 bone,float power,float ap,const Fvector& direction,bool durable_wounds,bool melee,
        const oxrmp::managed_projectile::ArmorImpact* armor,bool* attempted) noexcept{
    if(attempted)*attempted=false;
    if(armor&&(!attempted||!armor->outfit||!durable_wounds||!std::isfinite(armor->effective)||
       armor->effective<0.f||armor->effective>power))return false;
    const auto* outfit=armor?armor->outfit:nullptr;
    if(!OXRMP_ProjectileDamageReady(owner,durable_wounds,melee,outfit)||!std::isfinite(power)||power<=0.f||power>1000.f||
       !std::isfinite(ap)||ap<0.f||ap>1000.f||!_valid(direction)||bone>=64||
       (melee&&(!durable_wounds||ap!=0.f||m_fBoostWoundImmunity!=0.f)))return false;
    if(!CanBeHarmed())return !armor;
    auto* k=owner->Visual()?owner->Visual()->dcast_PKinematics():nullptr;
    if(!k||bone>=k->LL_BoneCount())return false; // bone visibility was proven at the actual collision
    float scale{},wound{};owner->CDamageManager::HitScale(bone,scale,wound,false);
    if(!std::isfinite(scale)||scale<0.f||scale>1000.f||!std::isfinite(wound)||wound<0.f||wound>1000.f)return false;
    // Only the two exact local receipt producers may choose FireWound or
    // Wound. Melee is never admitted on an unknown durable profile. No
    // guessed damage, synthetic HP-only melee or random restore.
    const auto before=durable_wounds?OXRMP_CaptureWounds(owner,outfit):std::nullopt;
    if(durable_wounds&&!before)return false;
    const auto type=melee?ALife::eHitTypeWound:ALife::eHitTypeFireWound;
    if(melee&&bone!=k->LL_GetBoneRoot())return false;
    const auto immunity=GetHitImmunity(type);
    if(!std::isfinite(immunity)||immunity<0.f||immunity>1000.f)return false;
    // Stock AddWound creates an empty CWound even for zero effective size.
    // Do not create a non-persistable empty row; all positive representable
    // stock wound sizes still use its own random AddWound, not our own RNG.
    // Preview came from the exact native armor switch BEFORE stock immunity.
    // The below original ConditionHit receives the raw, not already reduced,
    // power. Use the preview only to check stock deltas and real CWound size.
    const float effective=(armor?armor->effective:power)*immunity;
    const float wound_power=effective*wound;
    const float expected_hp=effective*m_fHealthHitPart*scale,expected_power=effective*m_fPowerHitPart;
    if(!std::isfinite(wound_power)||!std::isfinite(expected_hp)||!std::isfinite(expected_power))return false;
    const bool add_wound=durable_wounds&&(!armor||armor->adds_wound)&&wound_power*.5f>0.f;
    if(add_wound&&std::none_of(before->rows.begin(),before->rows.end(),[&](const auto& row){return row.bone==bone;})){
        if(before->rows.size()>=oxrmp::managed_wound::max_rows)return false;
        // Pre-reserve native container capacity so stock AddWound cannot
        // allocate a CWound and then lose it on a growing vector failure.
        try{m_WoundVector.reserve(m_WoundVector.size()+1);}catch(...){return false;}
    }
    // The true local damage bone parameters are read above. Restore the
    // former condition scratch scales after the stock delta is committed.
    const auto before_h=m_fHitBoneScale,before_w=m_fWoundBoneScale;
    m_fHitBoneScale=scale;m_fWoundBoneScale=wound;
    Fvector actual_direction=direction;
    SHit hit(power,actual_direction,nullptr,bone,Fvector().set(0,0,0),0.f,type,ap,false);
    hit.add_wound=add_wound;
    CWound* actual{};
    try{if(attempted)*attempted=true;actual=CEntityCondition::ConditionHit(&hit);} // stock AddWound + CWound::AddHit, same HP/power calculation
    catch(...){
        m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;
        m_fDeltaHealth=0.f;m_fDeltaPower=0.f;return false;
    }
    // For the scoped outfit, prove the actual original native armor result
    // and immunity/bone scale were used. No double hit or second wear call.
    const bool stock_armor_result=!armor||(m_fHealthLost==expected_hp&&m_fDeltaHealth==-expected_hp&&
        m_fDeltaPower==-expected_power&&m_fDeltaRadiation==0.f&&m_fDeltaPsyHealth==0.f);
    OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;
    if(!stock_armor_result||!std::isfinite(GetHealth())||!std::isfinite(GetPower()))return false;
    // The true terminal HP always reaches the independent life edge. That
    // role cannot persist a new profile, even if a wound row is unusable.
    if(!owner->g_Alive())return true;
    if(bool(actual)!=add_wound||(actual&&(actual->GetBoneNum()!=bone||actual->TypeSize(type)<=0.f)))return false;
    if(!durable_wounds)return true;
    const auto after=OXRMP_CaptureWounds(owner,outfit);
    return after&&oxrmp::managed_projectile::wound_follows(*before,*after,bone,
        static_cast<unsigned>(type),add_wound);
}
