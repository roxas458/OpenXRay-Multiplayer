// Actual stock terrain radiation component of
// CActorCondition::AffectDamage_InjuriousMaterialAndMonstersInfluence.
// This private owner adapter NEVER exercises ordinary stock GE_HIT events,
// NPC/PDA influence lists, stock actor identity, or a peer-supplied rate.
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_material_radiation.hpp"
#include "managed_projectile.hpp"
#include "xrMaterialSystem/GameMtlLib.h"
#include "xrPhysics/IPHWorld.h"
#include "xrPhysics/PHCharacter.h"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"

bool CActorCondition::OXRMP_CommitMaterialRadiation(CActor* owner,float speed,float old_time,float now,float next,u8 count,const oxrmp::managed_projectile::ArmorImpact* armor,bool* attempted,u8 index)noexcept{
    namespace mm=oxrmp::managed_material_radiation;namespace mw=oxrmp::managed_wound;
    // Exact private condition owner and the actual stock scalar. The outer
    // native body witness checked the current material, solver and role.
    if(attempted)*attempted=false;
    const auto* outfit=armor?armor->outfit:nullptr;
    if((armor&&(!attempted||!outfit||!armor->adds_wound||!std::isfinite(armor->effective)||armor->effective<0.f||index>=count))||
       (!armor&&index)||!owner||owner->GetPDA()||
       !OXRMP_ZoneDamageReady(owner,ALife::eHitTypeRadiation,true,true,armor!=nullptr,outfit,false,armor!=nullptr)||GodMode()||
       m_f_time_affected!=old_time||Device.fTimeGlobal!=now||GetInjuriousMaterialDamage()!=speed)return false;
    const auto plan=mm::plan(old_time,now,speed,EPS);
    if(!plan||plan->affected!=next||plan->count!=count||!count||(armor&&armor->effective>plan->dose))return false;
    const auto before=OXRMP_CaptureMetabolism(owner,outfit);const auto wounds=OXRMP_CaptureWounds(owner,outfit);
    const auto hp=GetHealth();const auto psychic=OXRMP_CapturePsyHealth(owner,outfit);
    const float immunity=GetHitImmunity(ALife::eHitTypeRadiation),delta=(armor?armor->effective:plan->dose)*immunity;
    if(!before||!wounds||!psychic||!std::isfinite(immunity)||immunity<0.f||immunity>1000.f||!std::isfinite(delta))return false;
    float scale{},wound{};owner->CDamageManager::HitScale(BI_NONE,scale,wound,false);
    if(!std::isfinite(scale)||scale<0.f||scale>1000.f||!std::isfinite(wound)||wound<0.f||wound>1000.f)return false;
    const auto old_h=m_fHitBoneScale,old_w=m_fWoundBoneScale;m_fHitBoneScale=scale;m_fWoundBoneScale=wound;
    const auto reset=[&]{m_fHitBoneScale=old_h;m_fWoundBoneScale=old_w;m_fDeltaRadiation=0.f;
        m_fDeltaHealth=0.f;m_fDeltaPower=0.f;m_fDeltaPsyHealth=0.f;};
    // This is the original actor-condition material SHit (not a zone):
    // BI_NONE, self-condition, NULL hitter, unit-up direction, no impulse.
    Fvector direction;direction.set(0.f,1.f,0.f);
    SHit hit(plan->dose,direction,nullptr,BI_NONE,Fvector().set(0,0,0),0.f,ALife::eHitTypeRadiation,0.f,false);
    hit.add_wound=false;
    if(armor)hit.add_wound=armor->adds_wound; // the original full actor hit before the radiation branch clears it
    auto expected=*before;
    for(u8 i=0;i<(armor?1:count);++i){
        if(armor)*attempted=true;
        const bool no_wound=CEntityCondition::ConditionHit(&hit)==nullptr;
        if(!no_wound||m_fDeltaRadiation!=delta||m_fDeltaHealth!=0.f||m_fDeltaPower!=0.f||m_fDeltaPsyHealth!=0.f){reset();return false;}
        // Each genuine stock GE_HIT would commit/clamp its own raw dose.
        float value=mw::value(expected.radiation_bits)+delta;clamp(value,0.f,m_fRadiationMax);
        expected.radiation_bits=mw::bits(value);
        m_fRadiation+=m_fDeltaRadiation;m_fDeltaRadiation=0.f;clamp(m_fRadiation,0.f,m_fRadiationMax);
        const auto actual=OXRMP_CaptureMetabolism(owner,outfit);const auto actual_wounds=OXRMP_CaptureWounds(owner,outfit);
        if(!actual||*actual!=expected||GetHealth()!=hp||!actual_wounds||*actual_wounds!=*wounds||OXRMP_CapturePsyHealth(owner,outfit)!=psychic){reset();return false;}
    }
    reset();
    // In the worn lane the stock clock closes only after the final
    // independent exact wear dose. The consumed native role/step outside
    // prevents replay even if an intermediate receipt fails.
    if(!armor||index+1==count)m_f_time_affected=next;
    return Device.fTimeGlobal==now&&m_f_time_affected==((!armor||index+1==count)?next:old_time);
}

namespace oxrmp::native_guest {
bool HostParticipant::apply_material_radiation(u64 after,u64 step,const std::function<bool()>& custody,const MaterialWear& worn_material)noexcept{
    namespace mm=managed_material_radiation;
    try{
        if(!step||step<=after||!actor_||!wound_clock_bound_||!metabolism_clock_bound_)return false;
        const auto birth=active_body_witness();if(!birth||!active_role_.alive())return false;
        if(!material_radiation_body_.same(*birth)||!material_radiation_role_.same(active_role_)){
            material_radiation_body_=*birth;material_radiation_role_=active_role_;material_radiation_step_=0;
        }
        if(material_radiation_step_>step)return false;
        if(material_radiation_step_==step)return true; // save preflight can revisit the same solve
        auto* const owner=actor_;
        struct Sample {u64 body_step{};u16 material{};float speed{};bool current{};
            bool operator==(const Sample& b)const noexcept{return body_step==b.body_step&&material==b.material&&speed==b.speed&&current==b.current;}};
        const auto read=[&]()->std::optional<Sample>{
            auto* level=anchor();u64 actual{};const auto body_birth=active_body_witness();
            if(!body_birth||!body_birth->same(*birth)||!material_radiation_role_.same(active_role_)||actor_!=owner||!level||!level->game||!owner->g_Alive()||!active_body_intact()||!resources_||!resources_->movement||
               !body_native_exact(actual)||actual!=step||!wound_clock_current(step)||owner==g_actor||!OnServer()||GameID()!=eGameIDSingle)return {};
            auto* support=owner->character_physics_support();auto* movement=resources_->movement;
            auto* body=movement->PHCharacter();OXRMPActiveGuestBodyFacts facts{};Fvector dimensions;
            movement->Box().getsize(dimensions);
            if(!support||support!=resources_->support||support->movement()!=movement||!body||body->PhysicsRefObject()!=owner||
               !oxrmp_active_guest_body_facts(&level->ObjectSpace,&level->Objects,body,owner,dimensions,facts)||facts.world_step!=step||
               !facts.body_step||facts.body_step>step)return {};
            // Actual CPHSimpleCharacter contact material, including the
            // stock retained material while a real owner body sleeps. Do not
            // demand a floor flag: passable injurious contact is stock too.
            const auto idx=movement->injurious_material_idx();
            if(idx!=body->InjuriousMaterialIDX())return {};
            if(facts.body_step<step&&body->IsEnabled())return Sample{facts.body_step,idx,0.f,false};
            float speed=0.f;
            if(idx!=GAMEMTL_NONE_IDX){
                if(idx>=GMLib.CountMaterial())return {};
                const auto* material=GMLib.GetMaterialByIdx(idx);
                if(!material||!material->Flags.test(SGameMtl::flInjurious))return {};
                speed=material->fInjuriousSpeed;
            }
            if(!std::isfinite(speed)||speed<0.f||speed>1000.f||owner->conditions().GetInjuriousMaterialDamage()!=speed)return {};
            return Sample{facts.body_step,idx,speed,true};
        };
        const auto source=read();if(!source)return false;
        const float now=Device.fTimeGlobal;if(!std::isfinite(now)||now<0.f)return false;
        auto& condition=owner->conditions();
        const auto rebase=[&]{condition.m_f_time_affected=now;material_radiation_step_=step;return true;};
        // No catch-up from before actual role admission or across an ACK /
        // unsupported native effects gap. The real stock scalar is rebased
        // only at this exact owner boundary, never serialized as guest time.
        const auto* outfit=owner->GetOutfit();
        if(!material_radiation_step_||material_radiation_step_!=after||!source->current||GodMode()||owner->GetPDA()||
           (outfit&&(!worn_material||committed_jacket()!=outfit))||(!outfit&&!owner->inventory().m_belt.empty())||
           owner->inventory().ItemFromSlot(HELMET_SLOT)||wound_medicine_.active())return rebase();
        const auto previous=condition.m_f_time_affected;
        const auto plan=mm::plan(previous,now,source->speed,EPS);if(!plan)return false;
        if(!plan->count){condition.m_f_time_affected=plan->affected;material_radiation_step_=step;return true;}
        // Original condition recipe must be independently supported before
        // accepting a material receipt. Outfit/boost/PDA aura handling is
        // not inferred from the current host actor.
        const bool prepared=prepare_zone_damage(ALife::eHitTypeRadiation,outfit,outfit!=nullptr);
        const auto prepared_source=read();
        if(!prepared_source||!(*prepared_source==*source)||actor_!=owner||Device.fTimeGlobal!=now||
           condition.m_f_time_affected!=previous)return false;
        if(!prepared)return rebase();
        if(!custody||!custody())return false;
        const auto checked=read();if(!checked||!(*checked==*source)||actor_!=owner||Device.fTimeGlobal!=now||
           condition.m_f_time_affected!=previous||GodMode())return false;
        material_radiation_step_=step; // no second application after an uncertain actual mutation
        if(!outfit)return condition.OXRMP_CommitMaterialRadiation(owner,source->speed,previous,now,plan->affected,plan->count);
        // Actual native contact and body are reborrowed for EVERY stock
        // paid hit. The recipient closure owns only this exact local dose
        // and cannot supply its strength, material, actor or clock.
        for(u8 index=0;index<plan->count;++index){
            bool committed=false;
            const MaterialDose mutate=[&](const managed_projectile::ArmorImpact& armor,bool& attempted){
                attempted=false;
                const auto actual=read();
                if(committed||!actual||!(*actual==*source)||actor_!=owner||armor.outfit!=outfit||
                   committed_jacket()!=outfit||Device.fTimeGlobal!=now||condition.m_f_time_affected!=previous||
                   !prepare_zone_damage(ALife::eHitTypeRadiation,outfit,true))return false;
                const auto prepared_again=read();
                if(!prepared_again||!(*prepared_again==*source)||actor_!=owner||Device.fTimeGlobal!=now||
                   condition.m_f_time_affected!=previous)return false;
                committed=true;
                return condition.OXRMP_CommitMaterialRadiation(owner,source->speed,previous,now,plan->affected,plan->count,&armor,&attempted,index);
            };
            if(!worn_material(plan->dose,mutate)||!committed)return false;
            const auto still=read();
            if(!still||!(*still==*source)||owner->GetOutfit()!=outfit||
               condition.m_f_time_affected!=(index+1==plan->count?plan->affected:previous))return false;
        }
        return true;
    }catch(...){return false;}
}
}
#endif
