// Damage scales come from the actual local stock actor damage profile and
// actual managed skeleton. No weapon/health values are provided by a client.
#include "managed_projectile.hpp"
#include <cstdlib>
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
bool HostParticipant::prepare_damage_bones(){
    auto* level=anchor();if(!level||!level->game||!OnServer()||GameID()!=eGameIDSingle||!active_body_intact()||!resources_||
       !actor_||!actor_->conditions().OXRMP_ProjectileDamageReady(actor_)||!actor_->inventory().m_belt.empty()||actor_->inventory().ItemFromSlot(OUTFIT_SLOT)||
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
bool HostParticipant::prepare_projectile_damage(){
    return prepare_damage_bones()&&actor_->conditions().GetHitImmunity(ALife::eHitTypeFireWound)==g_actor->conditions().GetHitImmunity(ALife::eHitTypeFireWound);
}
bool HostParticipant::apply_projectile_damage(const managed_projectile::Impact& hit){
    if(!managed_projectile::valid(hit)||!prepare_projectile_damage())return false;
    auto* k=actor_->Visual()->dcast_PKinematics();
    if(!k||hit.bone>=projectile_bones_||k->LL_GetData(hit.bone).game_mtl_idx!=hit.material)return false;
    float hp{},wound{};actor_->CDamageManager::HitScale(hit.bone,hp,wound,false);
    if(hp!=projectile_health_[hit.bone]||wound!=projectile_wound_[hit.bone])return false;
    if(GodMode())return true; // stock local game option; no manufactured damage
    return actor_->conditions().OXRMP_ApplyProjectileDamage(actor_,hit.bone,hit.power,hit.ap,Fvector().set(hit.direction[0],hit.direction[1],hit.direction[2]));
}
}
// Immediate native HP/power part of an exact already-resolved stock firearm
// impact only. Stock actor SP clears aim_bullet, and with no belt/outfit the
// original power is unchanged. Secondary wound/script/UI/AI events are NOT
// supported on this isolated role; no stale hitter pointer is retained.
bool CActorCondition::OXRMP_ProjectileDamageReady(const CActor* owner)const noexcept{
    return owner&&owner==m_object&&owner!=g_actor&&owner->g_Alive()&&OXRMP_MotionConditionLoaded(owner)&&
       owner->inventory().GetOwner()==static_cast<const CInventoryOwner*>(owner)&&owner->inventory().m_belt.empty()&&
       !owner->inventory().ItemFromSlot(OUTFIT_SLOT)&&!owner->inventory().ItemFromSlot(HELMET_SLOT)&&
       m_WoundVector.empty()&&m_booster_influences.empty()&&m_fBoostFireWoundImmunity==0.f&&
       m_fDeltaHealth==0.f&&m_fDeltaPower==0.f&&m_fDeltaRadiation==0.f&&m_fDeltaPsyHealth==0.f&&
       std::isfinite(m_fHealthHitPart)&&m_fHealthHitPart>=0.f&&m_fHealthHitPart<=100.f&&
       std::isfinite(m_fPowerHitPart)&&m_fPowerHitPart>=0.f&&m_fPowerHitPart<=100.f&&
       std::isfinite(Device.fTimeGlobal)&&std::isfinite(m_fInvulnerableTime)&&std::isfinite(m_fKillHitTreshold)&&
       std::isfinite(m_fLastChanceHealth)&&std::isfinite(m_fInvulnerableTimeDelta)&&GetMaxHealth()==1.f&&
       std::isfinite(GetHealth())&&GetHealth()>0.f&&GetHealth()<=1.f&&std::isfinite(GetPower())&&std::isfinite(GetMaxPower())&&
       GetPower()>=0.f&&GetPower()<=GetMaxPower()&&GetMaxPower()<=1.f;
}
bool CActorCondition::OXRMP_ApplyProjectileDamage(CActor* owner,u16 bone,float power,float ap,const Fvector& direction) noexcept{
    if(!OXRMP_ProjectileDamageReady(owner)||!std::isfinite(power)||power<=0.f||power>1000.f||
       !std::isfinite(ap)||ap<0.f||ap>1000.f||!_valid(direction)||bone>=64)return false;
    if(!CanBeHarmed())return true;
    auto* k=owner->Visual()?owner->Visual()->dcast_PKinematics():nullptr;
    if(!k||bone>=k->LL_BoneCount())return false; // bone visibility was proven at the actual collision
    float scale{},wound{};owner->CDamageManager::HitScale(bone,scale,wound,false);
    if(!std::isfinite(scale)||scale<0.f||scale>1000.f||!std::isfinite(wound)||wound<0.f||wound>1000.f)return false;
    // The true local damage bone parameters are read above. Restore the
    // former condition scratch scales after the stock delta is committed.
    const auto before_h=m_fHitBoneScale,before_w=m_fWoundBoneScale;
    m_fHitBoneScale=scale;m_fWoundBoneScale=wound;
    Fvector actual_direction=direction;
    SHit hit(power,actual_direction,nullptr,bone,Fvector().set(0,0,0),0.f,ALife::eHitTypeFireWound,ap,false);
    hit.add_wound=false;
    CEntityCondition::ConditionHit(&hit); // actual fire-wound immunity, hit scale, health part, power part
    OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    m_fHitBoneScale=before_h;m_fWoundBoneScale=before_w;
    return std::isfinite(GetHealth())&&std::isfinite(GetPower());
}
