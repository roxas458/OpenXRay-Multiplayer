#pragma once
#include "oxrmp/native_npc_perception.hpp"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "xrCore/Animation/SkeletonMotions.hpp"
#include "Include/xrRender/animation_blend.h"

namespace oxrmp::native_creature_cycle {
namespace np=native_npc_perception;
using Mask=visual_overlay::PartMask;
// The first native cycle lane covers only a rig whose actual authored parts
// are complete and disjoint, playing one exact full-body base cycle. Mixed
// torso/leg states are not mislabeled as one base cycle; additive FX
// remains a separate unsupported presentation state.
inline Mask full_parts(IKinematicsAnimated& anim,IKinematics& bones){
    const auto count=bones.LL_BoneCount();if(!count||count>512)return 0;
    std::array<bool,512> visited{};Mask out=0;unsigned covered=0;
    for(u16 part=0;part<MAX_PARTS;++part){
        const auto& p=anim.partitions().part(part);
        if(!p.Name.size()){if(!p.bones.empty())return 0;continue;}
        if(p.bones.empty()||p.bones.size()>count)return 0;
        for(const auto bone:p.bones){if(bone>=count||visited[bone])return 0;visited[bone]=true;++covered;}
        out=Mask(out|(1u<<part));
    }
    return covered==count?out:0;
}
inline MotionID resolve(IKinematicsAnimated& model,std::uint64_t token){
    if(!token||model.LL_MotionsSlotCount()>32)return {};
    MotionID found;
    for(u16 slot=0;slot<model.LL_MotionsSlotCount();++slot){
        const auto* cycles=model.LL_MotionsSlot(slot).cycle();if(!cycles||cycles->size()>8192)return {};
        for(const auto& item:*cycles){
            if(!item.first.c_str()||np::creature_clip(item.first.c_str())!=token)continue;
            const MotionID exact(slot,item.second);
            if(found.valid()||model.ID_Cycle_Safe(item.first.c_str())!=exact)return {};
            found=exact;
        }
    }
    return found;
}
inline std::uint64_t observed_token(IKinematicsAnimated& model,MotionID current){
    if(!current.valid()||current.slot>=model.LL_MotionsSlotCount()||model.LL_MotionsSlotCount()>32)return 0;
    const auto* cycles=model.LL_MotionsSlot(current.slot).cycle();if(!cycles||cycles->size()>8192)return 0;
    std::uint64_t token=0;
    for(const auto& item:*cycles)if(item.second==current.idx&&item.first.c_str()){
        const auto hash=np::creature_clip(item.first.c_str());if(!hash)continue;
        if(token||model.ID_Cycle_Safe(item.first.c_str())!=current)return 0;token=hash;
    }
    return token&&resolve(model,token)==current?token:0;
}
inline bool authored_full(IKinematicsAnimated& anim,MotionID motion,Mask all){
    if(!all||!motion.valid())return false;
    const auto* def=anim.LL_GetMotionDef(motion);
    // CControlAnimation::play_part maps BI_NONE to the stock 'default' part.
    // It may be a whole body on a mutant, but require the actual part proof.
    if(!def)return false;
    const auto part=def->bone_or_part==BI_NONE?anim.LL_PartID("default"):def->bone_or_part;
    return part<MAX_PARTS&&all==Mask(1u<<part);
}
// Pinned CStalkerAnimationManager::reload chooses the first installed
// stock head cycle's actual authored part; the original list starts with
// head_idle_0. Only rigs with that exact unique installed motion qualify.
inline Mask global_parts(IKinematicsAnimated& anim,IKinematics& bones){
    const auto all=full_parts(anim,bones);if(!all)return 0;
    const auto head=anim.ID_Cycle_Safe("head_idle_0");
    if(!head.valid()||resolve(anim,np::creature_clip("head_idle_0"))!=head)return 0;
    const auto* def=anim.LL_GetMotionDef(head);if(!def||def->bone_or_part>=MAX_PARTS)return 0;
    const auto head_part=Mask(1u<<def->bone_or_part);
    return all&head_part?Mask(all&~head_part):Mask{};
}
inline Mask target_parts(IKinematicsAnimated& anim,IKinematics& bones,MotionID motion,Mask all,std::uint8_t part,bool grouped){
    if(!part)return authored_full(anim,motion,all)?all:Mask{};
    if(part>MAX_PARTS||!motion.valid())return 0;
    const auto mask=Mask(1u<<(part-1));const auto* def=anim.LL_GetMotionDef(motion);
    // Exact local authored ordinary part, not a peer-defined bone mask or
    // an animation name interpreted as a guessed humanoid body state.
    if(grouped)return def&&def->bone_or_part==BI_NONE&&(global_parts(anim,bones)&mask)?mask:Mask{};
    return (all&mask)&&def&&def->bone_or_part==part-1?mask:Mask{};
}
inline const CBlend* dominant(IKinematicsAnimated& anim,u16 part){
    const auto count=anim.LL_PartBlendsCount(part);if(!count||count>32)return nullptr;
    const CBlend* best=nullptr;float next=0.f;
    for(u32 n=0;n<count;++n){
        const auto* b=anim.LL_PartBlend(part,n);if(!b||b->bone_or_part!=part)return nullptr;
        if(b->channel!=0)continue; // actual additive/FX is a separate unsupported state
        if(b->blend_state()==CBlend::eFREE_SLOT||!std::isfinite(b->blendAmount)||b->blendAmount<0.f||b->blendAmount>1.001f)return nullptr;
        if(!best||b->blendAmount>best->blendAmount){if(best)next=best->blendAmount;best=b;}
        else next=(std::max)(next,b->blendAmount);
    }
    // Do not turn a transition's retiring old blend or ambiguous overlap into
    // a known actual attack/run. Wait for the real dominant authored cycle.
    return best&&best->playing&&best->blend_state()==CBlend::eAccrue&&best->blendAmount>=.5f&&best->blendAmount-next>.05f?best:nullptr;
}
// Stock channel-zero LL_PlayCycle first retires all prior blends into
// eFalloff, THEN adds the selected actual motion in eAccrue. During a
// genuine crossfade the old pose may still dominate for multiple samples;
// it is NOT the current selected native clip. For living presentation only,
// accept one truly accruing base blend with all other base blends retiring.
// Death, stock local player and combat paths retain stricter dominant().
inline const CBlend* selected_live(IKinematicsAnimated& anim,u16 part){
    const auto count=anim.LL_PartBlendsCount(part);if(!count||count>32)return nullptr;
    const CBlend* chosen=nullptr;
    for(u32 n=0;n<count;++n){
        const auto* b=anim.LL_PartBlend(part,n);if(!b||b->bone_or_part!=part)return nullptr;
        if(b->channel!=0)continue; // do not claim additive FX as a base cycle
        if(!b->motionID.valid()||!std::isfinite(b->blendAmount)||b->blendAmount<0.f||b->blendAmount>1.001f)return nullptr;
        if(b->blend_state()==CBlend::eFalloff)continue;
        if(b->blend_state()!=CBlend::eAccrue||!b->playing||chosen)return nullptr;
        chosen=b;
    }
    return chosen;
}
inline std::optional<np::CreatureCycle> observe(IKinematicsAnimated& anim,IKinematics& bones){
    const auto all=full_parts(anim,bones);if(!all||((all&(all-1))!=0))return {};
    for(u16 part=0;part<MAX_PARTS;++part)if(all&(1u<<part)){
        const auto* b=selected_live(anim,part);if(!b)return {};
        const auto token=observed_token(anim,b->motionID);if(!token||!authored_full(anim,b->motionID,all))return {};
        return np::capture_cycle(token,b->timeCurrent,b->timeTotal,b->speed,b->stop_at_end);
    }
    return {};
}
// Owned by a detached native renderer rig only. Never retain a CBlend pointer,
// invoke host callbacks/animation signals, create a game object, or call AI.
class Playback final {
    std::uint64_t token_{};MotionID motion_,retiring_motion_;std::uint8_t part_{};Mask parts_{},resolved_parts_{};std::uint32_t corrected_{},blocked_sequence_{};bool active_{},retired_{},grouped_{};
    std::optional<np::CreatureCycle> corrected_cycle_; // raw source phase, not arrival-adjusted estimate
    void retire(IKinematicsAnimated& anim){
        if(active_){retired_=true;for(u16 part=0;part<MAX_PARTS;++part)if(parts_&(1u<<part))anim.LL_CloseCycle(part,1);}
        active_=false;parts_=0;corrected_=0;corrected_cycle_.reset();retiring_motion_={};
    }
    CBlend* local(IKinematicsAnimated& anim)const{
        if(!active_)return nullptr;
        for(u16 part=0;part<MAX_PARTS;++part)if(parts_&(1u<<part)){
            const auto count=anim.LL_PartBlendsCount(part);if(!count||count>2)return nullptr;
            CBlend* selected=nullptr;
            for(u32 n=0;n<count;++n){
                auto* b=anim.LL_PartBlend(part,n);
                if(!b||!b->motionID.valid()||b->bone_or_part!=part||b->channel||b->Callback||b->CallbackParam||
                   !std::isfinite(b->blendAmount)||b->blendAmount<0.f||b->blendAmount>1.001f)return nullptr;
                if(b->blend_state()==CBlend::eFalloff){
                    if(!retiring_motion_.valid()||b->motionID!=retiring_motion_)return nullptr;
                    continue; // only the exact previous detached local owner
                }
                if(b->blend_state()!=CBlend::eAccrue||b->motionID!=motion_||!b->playing||selected)return nullptr;
                selected=b;
            }
            return selected;
        }
        return nullptr;
    }
    bool can_mix(IKinematicsAnimated& anim,Mask parts,const np::CreatureCycle& cycle,const CMotionDef& def)const{
        // Bounded overlap: never accumulate more than two base blends, or
        // mix across separate rig partitions, group membership, or another
        // gameplay/UI action. Actual authored zero/slow rates would leave a
        // stale old pose in the blend pool; use the exact hard cut instead.
        if(!active_||parts_!=parts||part_!=cycle.part||grouped_!=cycle.grouped||
           !std::isfinite(def.Accrue())||!std::isfinite(def.Falloff())||def.Accrue()<1.f||def.Falloff()<1.f)return false;
        for(u16 part=0;part<MAX_PARTS;++part)if(parts&(1u<<part))
            return anim.LL_PartBlendsCount(part)==1&&local(anim);
        return false;
    }

public:
    bool active()const noexcept{return active_;}
    Mask active_parts()const noexcept{return active_?parts_:Mask{};}
    bool take_retirement()noexcept{const bool out=retired_;retired_=false;return out;}
    bool update(IKinematicsAnimated& anim,IKinematics& bones,const np::CreatureCycle* cycle,std::uint32_t sequence,std::uint16_t known_age_ms,u32 frame,Mask forbidden=0){
        if(!cycle||!sequence||!np::valid(*cycle)){retire(anim);token_=0;part_=0;grouped_=false;motion_={};resolved_parts_=0;return false;}
        if(blocked_sequence_==sequence)return false;
        const bool changing=token_!=cycle->clip||part_!=cycle->part||grouped_!=cycle->grouped;
        if(sequence<corrected_||(changing&&sequence==corrected_)){
            retire(anim);blocked_sequence_=sequence;return false;
        }
        const auto next_motion=changing?resolve(anim,cycle->clip):motion_;
        const auto parts=changing?target_parts(anim,bones,next_motion,full_parts(anim,bones),cycle->part,cycle->grouped):resolved_parts_;
        if(!next_motion.valid()||!parts){retire(anim);blocked_sequence_=sequence;return false;}
        if(parts&forbidden){retire(anim);return false;}
        // Exact local root duration and stopping mode are checked before
        // changing the renderer rig. These are native asset readbacks.
        const auto* root=anim.LL_GetRootMotion(next_motion);auto* def=anim.LL_GetMotionDef(next_motion);
        if(!root||!def){retire(anim);blocked_sequence_=sequence;return false;}
        const auto length=root->GetLength();
        const auto authored=np::capture_cycle(cycle->clip,0.f,length,0.f,def->StopAtEnd());
        if(!authored||authored->total_ms!=cycle->total_ms||authored->stop!=cycle->stop){retire(anim);blocked_sequence_=sequence;return false;}
        // Stock UpdateTracks caps its per-frame delta at 66 ms and loops
        // subtract the usable duration once. Refuse an incompatible extreme
        // speed/length or phase rather than index beyond this local motion.
        const float usable=(std::max)(0.f,length-(SAMPLE_SPF+EPS));
        const auto phase=np::advance_phase(*cycle,usable,known_age_ms);
        if(!phase){retire(anim);blocked_sequence_=sequence;return false;}
        const float speed=float(cycle->speed_milli)/1000.f;
        if(changing){
            const bool mix=can_mix(anim,parts,*cycle,*def);
            if(!mix)retire(anim);else{retiring_motion_=motion_;corrected_=0;corrected_cycle_.reset();}
            token_=cycle->clip;part_=cycle->part;grouped_=cycle->grouped;motion_=next_motion;resolved_parts_=parts;
            if(mix){
                // Native LL_PlayCycle(TRUE) retires the previous local base
                // blend with this exact installed motion's authored falloff,
                // then accrues the newly verified selected cycle. The old
                // motion cannot own a callback or another lane's partition.
                for(u16 part=0;part<MAX_PARTS;++part)if(parts_&(1u<<part))
                    anim.PlayCycle(part,motion_,TRUE,nullptr,nullptr);
            }
        }
        if(!active_){
            parts_=parts;active_=true;
            for(u16 part=0;part<MAX_PARTS;++part)if(parts_&(1u<<part))
                anim.PlayCycle(part,motion_,FALSE,nullptr,nullptr);
        }
        auto* b=local(anim);
        const auto actual=b?np::capture_cycle(token_,b->timeCurrent,b->timeTotal,b->speed,b->stop_at_end):std::nullopt;
        if(!actual||actual->total_ms!=cycle->total_ms||actual->stop!=cycle->stop||b->timeTotal!=length){retire(anim);blocked_sequence_=sequence;return false;}
        if(sequence<corrected_||(sequence==corrected_&&corrected_cycle_&&!(*corrected_cycle_==*cycle))){retire(anim);blocked_sequence_=sequence;return false;}
        if(sequence!=corrected_){
            // Anchor a newly installed actual clip once; then bound phase
            // correction of the same installed stock loop, and never rewind
            // a finite action unless its actual source phase has reset.
            const auto correction=np::pace_phase(*cycle,corrected_cycle_,usable,b->timeCurrent,*phase);
            if(!correction){retire(anim);blocked_sequence_=sequence;return false;}
            if(b->timeCurrent!=correction->phase){
                b->timeCurrent=correction->phase;
                // Only an exact correction already includes this frame's
                // known residence. A bounded partial nudge still gets its
                // normal independent stock native track advance.
                if(correction->exact)b->dwFrame=frame;
            }
            b->speed=speed; // original observed native speed, never inferred gait
            corrected_cycle_=*cycle;corrected_=sequence;
        }
        return true;
    }
};
// Each ordinary authored part has its own real local blend and phase
// correction. Never retire one part after playing another: the full creature
// sentinel may own any single installed part, so withdraw obsolete owners
// in a separate pass first. No additional gameplay or AI animation authority.
class PlaybackSet final {
    std::array<Playback,MAX_PARTS+1> lanes_{};
    // This PlaybackSet belongs only to one fixed loaded renderer model.
    // Avoid re-indexing every installed motion on every visual tick.
    bool grouped_layout_checked_{};Mask grouped_all_{},grouped_body_{};std::uint32_t rejected_group_sequence_{};
public:
    bool active()const noexcept{return active_parts()!=0;}
    Mask active_parts()const noexcept{
        Mask mask=0;for(const auto& lane:lanes_)mask=Mask(mask|lane.active_parts());return mask;
    }
    bool take_retirement()noexcept{
        bool retired=false;for(auto& lane:lanes_)if(lane.take_retirement())retired=true;return retired;
    }
    bool update(IKinematicsAnimated& anim,IKinematics& bones,const np::CreatureCycle* cycle,std::uint32_t sequence,
        std::uint16_t known_age_ms,u32 frame,Mask forbidden,const np::ExtraCycles* extra){
        const auto primary=cycle?std::optional<np::CreatureCycle>(*cycle):std::nullopt;
        const np::ExtraCycles empty;
        const auto& others=extra?*extra:empty;
        std::array<const np::CreatureCycle*,MAX_PARTS+1> requested{};
        static_assert(MAX_PARTS==visual_overlay::part_limit,"local exact authored cycle part count");
        if(np::valid_cycles(primary,others)){
            if(cycle)requested[cycle->part]=cycle;
            for(const auto& actual:others)requested[actual.part]=&actual;
        }
        // Global/script body is one native observation of all installed
        // non-head parts and the separate actual head. If the recipient rig,
        // another proven OV9 action, or any native local phase disagrees,
        // withdraw the WHOLE group rather than play an arbitrary subset.
        const bool grouped=cycle&&np::valid(*cycle)&&cycle->grouped&&requested[cycle->part];
        Mask all=0;
        if(grouped){
            if(!grouped_layout_checked_){
                grouped_all_=full_parts(anim,bones);grouped_body_=global_parts(anim,bones);
                grouped_layout_checked_=true;
            }
            all=grouped_all_;Mask grouped_parts=0,all_requested=0;
            for(const auto* part:requested)if(part){
                const auto mask=Mask(1u<<(part->part-1));all_requested=Mask(all_requested|mask);
                if(part->grouped)grouped_parts=Mask(grouped_parts|mask);
            }
            if((sequence&&sequence==rejected_group_sequence_)||!all||all_requested!=all||!grouped_parts||
               grouped_parts!=grouped_body_||(all&forbidden))requested.fill(nullptr);
        }
        // Withdraw absent/invalid old owners before any new blend. This
        // also handles transition to/from the full-creature single part.
        for(std::size_t n=0;n<lanes_.size();++n)if(!requested[n])
            (void)lanes_[n].update(anim,bones,nullptr,sequence,known_age_ms,frame,forbidden);
        for(std::size_t n=0;n<lanes_.size();++n)if(requested[n])
            (void)lanes_[n].update(anim,bones,requested[n],sequence,known_age_ms,frame,forbidden);
        if(grouped&&active_parts()!=all){
            // A failed complete group must not recreate and retire every
            // other valid local part on every render frame. Retry only on
            // a new actual receipt (including when OV9 ownership changes).
            rejected_group_sequence_=sequence;
            for(auto& lane:lanes_)(void)lane.update(anim,bones,nullptr,sequence,known_age_ms,frame,forbidden);
        }else if(!grouped)rejected_group_sequence_=0;
        return active();
    }
};
}
