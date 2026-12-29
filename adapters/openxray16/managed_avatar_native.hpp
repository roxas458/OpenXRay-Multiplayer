#pragma once
#include "managed_avatar.hpp"
#include "xrCore/Animation/Motion.hpp"
#include "corpse_rig_native.hpp"
#include "stock_weapon_animation.hpp"
#include "oxrmp/native_pm_presentation.hpp"

namespace oxrmp::managed_avatar {
// Passive animation of the actual protected CActor rig. Only existing stock
// looping leg, empty-hand torso and head clips with their own valid parts.
// An independently proven actual landing may start its stock leg clip once.
// Never call the actor's gameplay g_SetAnimation, HUD, weapon or step callbacks.
class StockAnimation final {
    std::optional<std::array<u16,3>> parts_;
    std::array<MotionID,3> current_{};
    std::uint64_t step_{},landing_seen_{};
    std::optional<MotionID> landing_motion_;
    std::uint64_t paid_seen_{};std::optional<MotionID> paid_motion_;
    native_pm_presentation::Kind paid_kind_{};
    struct Clips {std::array<MotionID,3> ids;std::array<u16,3> parts;};
    static std::optional<Clips> resolve(IKinematicsAnimated& a,const IKinematics& k,const Pose& p,
        const stock_weapon_animation::State* weapon=nullptr){
        Clips out{};auto names=cycles(p);
        if(weapon){
            if(weapon->crouch!=p.crouch)return {};
            using H=stock_weapon_animation::HoldMotion;
            names[1]=stock_weapon_animation::hold_name(*weapon,p.gait==Gait::sprint?H::sprint:p.gait==Gait::run?H::run:p.gait==Gait::walk?H::walk:H::idle);
            if(names[1].empty())return {};
        }
        if(k.LL_BoneCount()==0||k.LL_BoneCount()>64||a.GetUpdateTracksCalback()||a.GetBlendDestroyCallback())return {};
        for(unsigned i=0;i<out.ids.size();++i){
            const auto id=a.ID_Cycle_Safe(names[i].c_str());if(!id.valid())return {};
            auto* def=a.LL_GetMotionDef(id);if(!def||def->StopAtEnd()||def->bone_or_part>=MAX_PARTS)return {};
            const auto part=def->bone_or_part;const auto& partition=a.partitions().part(part);
            if(!partition.Name.size()||partition.bones.empty()||partition.bones.size()>k.LL_BoneCount())return {};
            for(const auto b:partition.bones)if(b>=k.LL_BoneCount())return {};
            for(unsigned j=0;j<i;++j)if(out.parts[j]==part)return {};
            out.ids[i]=id;out.parts[i]=part;
        }
        return out;
    }
    // If a real stock action clip is already being played on the exact
    // torso partition, preserve it. Never start, restart or advance a
    // one-shot attack/reload from a state label, nor steal a whole-body FX.
    static std::optional<MotionID> preserve_actual_action(IKinematicsAnimated& a,u16 part,const stock_weapon_animation::State& w){
        using K=visual_overlay::Kind;using P=stock_weapon_animation::Phase;
        const auto kind=w.phase==P::fire||w.phase==P::fire2?K::fire:w.phase==P::reload?K::reload:K::idle;
        const auto names=stock_weapon_animation::action_names(w,kind);
        if(kind==K::idle||a.LL_PartBlendsCount(part)>64)return {};
        std::optional<MotionID> found;float weight=0;
        for(const auto& name:names)if(!name.empty()){
            const auto id=a.ID_Cycle_Safe(name.c_str());if(!id.valid())continue;
            auto* def=a.LL_GetMotionDef(id);if(!def||def->bone_or_part!=part)continue;
            for(u32 j=0;j<a.LL_PartBlendsCount(part);++j){
                const auto* blend=a.LL_PartBlend(part,j);
                if(blend&&blend->playing&&blend->motionID==id&&!blend->Callback&&!blend->CallbackParam&&
                   std::isfinite(blend->blendAmount)&&blend->blendAmount>weight){found=id;weight=blend->blendAmount;}
            }
        }
        return found;
    }
public:
    bool paid_current(const native_pm_presentation::Cue& cue)const noexcept{
        return cue.serial==paid_seen_&&paid_motion_.has_value()&&cue.kind==paid_kind_;
    }
    std::optional<visual_overlay::ReloadPhase> observe_paid_reload(IKinematicsAnimated& a,
            const native_pm_presentation::Cue& cue,MotionID expected)const{
        namespace vo=visual_overlay;
        if(!paid_current(cue)||cue.kind!=native_pm_presentation::Kind::reload||!parts_||
           !expected.valid()||expected!=*paid_motion_||current_[1]!=expected||
           a.GetUpdateTracksCalback()||a.GetBlendDestroyCallback())return {};
        const auto part=(*parts_)[1];const auto* definition=a.LL_GetMotionDef(expected);
        const auto* root=a.LL_GetRootMotion(expected);
        if(part>=MAX_PARTS||!definition||definition->bone_or_part!=part||!(definition->flags&esmStopAtEnd)||!root)return {};
        const auto count=a.LL_PartBlendsCount(part);if(!count||count>32)return {};
        const CBlend* best=nullptr;float next=0.f;
        for(u32 n=0;n<count;++n){
            const auto* blend=a.LL_PartBlend(part,n);
            if(!blend||blend->bone_or_part!=part||blend->Callback||blend->CallbackParam)return {};
            if(blend->channel)continue;
            if(blend->blend_state()==CBlend::eFREE_SLOT||!std::isfinite(blend->blendAmount)||
               blend->blendAmount<0.f||blend->blendAmount>1.001f)return {};
            if(!best||blend->blendAmount>best->blendAmount){if(best)next=best->blendAmount;best=blend;}
            else next=(std::max)(next,blend->blendAmount);
        }
        // Never use an outgoing, ambiguous, callback-bearing or already
        // stopped blend. This reads the actual protected native torso only.
        if(!best||best->motionID!=expected||best->blend_state()!=CBlend::eAccrue||!best->playing||
           !best->stop_at_end||best->fall_at_end||best->blendAmount<.5f||best->blendAmount-next<=.05f||
           best->timeTotal!=root->GetLength()||best->timeTotal>3.f||best->speed<=0.f)return {};
        const auto usable=(std::max)(0.f,best->timeTotal-(SAMPLE_SPF+EPS));
        if(usable<=0.f||best->timeCurrent>usable+.00001f)return {};
        return vo::capture_reload_phase(best->timeCurrent,best->timeTotal,best->speed,std::uint8_t(part+1));
    }
    bool apply(IKinematicsAnimated& a,const IKinematics& k,const Pose& pose,std::uint64_t step,
               const stock_weapon_animation::State* weapon=nullptr,const std::optional<LandingCue>& cue={},
               const native_pm_presentation::Cue* paid=nullptr){
        if(!step||step<=step_)return false;
        // First establish the actual idle partition layout. Validate every
        // replacement clip before mutating ANY native animation part.
        const auto idle=resolve(a,k,Pose{});
        if(!idle||(parts_&&*parts_!=idle->parts))return false;
        auto next=resolve(a,k,pose,weapon);
        const auto matching=[&]{return next&&next->parts==idle->parts;};
        // Local protected rig preflight proves idle, not every optional
        // sprint cycle. A missing/wrong-part sprint clip (including the
        // actual held item's sprint torso) must not disappear a real actor.
        // Render its real installed forward run cycle instead, without
        // changing the authoritative solved mcSprint, speed or condition.
        if(pose.gait==Gait::sprint&&!matching()){
            auto fallback=pose;fallback.gait=Gait::run;
            next=resolve(a,k,fallback,weapon);
        }
        if(!matching())return false;
        // Never mix out a callback-bearing gameplay action: the native
        // renderer blend may try to invoke it on completion/destruction.
        for(auto part:next->parts){
            const auto n=a.LL_PartBlendsCount(part);if(n>64)return false;
            for(u32 j=0;j<n;++j){const auto* blend=a.LL_PartBlend(part,j);
                if(!blend||blend->Callback||blend->CallbackParam)return false;}
        }
        if(!parts_){parts_=idle->parts;current_=idle->ids;} // PreparedView installed these before the native body
        const auto playing=[&](unsigned i){
            const auto part=next->parts[i];const auto n=a.LL_PartBlendsCount(part);if(n>64)return false;
            for(u32 j=0;j<n;++j){const auto* blend=a.LL_PartBlend(part,j);
                if(blend&&blend->playing&&blend->motionID==next->ids[i]&&!blend->Callback&&!blend->CallbackParam)return true;}
            return false;
        };
        // A landing cue originates ONLY in the native actual contact/solve
        // sequence. Verify the installed clip's real leg partition; never
        // initiate a weapon action or use a whole-body substitute. If an
        // optional clip is absent, keep the genuine ordinary gait instead.
        const auto normal_leg=next->ids[0];bool start_landing=false,keep_landing=false;
        if(cue&&cue->step>landing_seen_&&cue->step==step&&
           (cue->box!=guest_motion::Box::standing)==pose.crouch&&pose.gait!=Gait::air){
            landing_seen_=cue->step;landing_motion_.reset(); // even a missing clip is one attempt, never replay later
            const auto id=a.ID_Cycle_Safe(landing_name(*cue).c_str());
            auto* def=id.valid()?a.LL_GetMotionDef(id):nullptr;
            if(def&&def->bone_or_part==next->parts[0]){
                landing_motion_=id;next->ids[0]=id;start_landing=true;
            }
        }else if(cue&&cue->step==landing_seen_&&landing_motion_&&
                 (cue->box!=guest_motion::Box::standing)==pose.crouch&&pose.gait!=Gait::air){
            next->ids[0]=*landing_motion_;
            if(!playing(0)){next->ids[0]=normal_leg;landing_motion_.reset();} // native one-shot ended: never restart this cue
            else keep_landing=true;
        }else landing_motion_.reset();
        const auto preserved=weapon?preserve_actual_action(a,next->parts[1],*weapon):std::nullopt;
        if(preserved)next->ids[1]=*preserved;
        // A native PM action is now a sealed, already paid stock event
        // rather than a guessed state label. Only its installed finite
        // ordinary torso cycle can begin; no weapon/gameplay callback.
        bool start_paid=false,keep_paid=false;
        if(paid&&weapon&&native_pm_presentation::valid(*paid)&&paid->serial>paid_seen_){
            paid_seen_=paid->serial;paid_motion_.reset();paid_kind_=paid->kind;
            if(paid->age_ms<native_pm_presentation::sound_ms){
                auto state=*weapon;state.phase=paid->kind==native_pm_presentation::Kind::fire?
                    stock_weapon_animation::Phase::fire:stock_weapon_animation::Phase::reload;
                const auto kind=paid->kind==native_pm_presentation::Kind::fire?visual_overlay::Kind::fire:visual_overlay::Kind::reload;
                const auto names=stock_weapon_animation::action_names(state,kind);
                if(!names[0].empty()){
                    const auto id=a.ID_Cycle_Safe(names[0].c_str());auto* def=id.valid()?a.LL_GetMotionDef(id):nullptr;
                    const auto* root=id.valid()?a.LL_GetRootMotion(id):nullptr;
                    if(def&&root&&def->StopAtEnd()&&def->bone_or_part==next->parts[1]&&
                       std::isfinite(root->GetLength())&&root->GetLength()>SAMPLE_SPF&&root->GetLength()<=3.f){
                        paid_motion_=id;next->ids[1]=id;start_paid=true;
                    }
                }
            }
        }else if(paid&&weapon&&paid->serial==paid_seen_&&paid_motion_&&paid_kind_==paid->kind){
            const auto prior=next->ids[1];next->ids[1]=*paid_motion_;
            if(playing(1))keep_paid=true;
            else{next->ids[1]=prior;paid_motion_.reset();}
        }else paid_motion_.reset();
        for(unsigned i=0;i<next->ids.size();++i)if((i==0&&start_landing)||(i==1&&start_paid)||next->ids[i]!=current_[i]||!playing(i)){
            if(i==0&&keep_landing){if(!playing(i))return false;continue;} // never replay after a partial visual frame
            if(i==1&&!start_paid&&(preserved||keep_paid)){if(!playing(i))return false;continue;} // existing event only
            auto* blend=a.PlayCycle(next->parts[i],next->ids[i],TRUE,nullptr,nullptr);
            if(!blend||blend->motionID!=next->ids[i]||blend->Callback||blend->CallbackParam||!playing(i))return false;
        }
        current_=next->ids;step_=step; // native CForm refresh calculates bones/advances real tracks once
        return true;
    }
};
inline std::optional<Frame> capture(IKinematics& k,const Fmatrix& root,const std::string& model,std::uint16_t actor,
    const companion_input::BodyPose& body,std::uint64_t step){
    using namespace corpse_pose;Frame frame;frame.step=step;frame.model=model;auto& row=frame.bones;
    row.id=actor;row.model=model_id(model);row.rig=native_rig::signature(k);
    const auto count=k.LL_BoneCount();if(!count||count>max_bones||!row.rig)return {};
    row.bones=static_cast<std::uint8_t>(count);row.root=static_cast<std::uint8_t>(k.LL_GetBoneRoot());row.visible=k.LL_GetBonesVisible();
    const auto rotation=native_rig::orientation(root);if(!rotation)return {};
    row.root_rotation=*rotation;
    const float position[]{root.c.x,root.c.y,root.c.z};
    for(unsigned i=0;i<3;++i){
        if(!std::isfinite(position[i])||std::abs(position[i])>100000.f)return {};
        row.root_cm[i]=static_cast<std::int32_t>(std::lround(position[i]*100.f));
    }
    row.pose.reserve(count);
    for(u16 i=0;i<count;++i)if(row.visible&(UINT64_C(1)<<i)){
        const auto bone=native_rig::capture(k.LL_GetTransform(i));if(!bone)return {};row.pose.push_back(*bone);
    }
    return managed_avatar::valid(frame,body)?std::optional<Frame>(std::move(frame)):std::nullopt;
}
}
