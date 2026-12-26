#pragma once
#include "oxrmp/native_npc_perception.hpp"
#include "corpse_rig_native.hpp"

namespace oxrmp::native_stalker_sight {
namespace np=native_npc_perception;
namespace rig=corpse_pose::native_rig;
// Only the checked original manager's actual ordinary callback inputs
// are eligible. No host model update, bone write or mutable callback.
inline std::optional<np::SightPose> capture(IKinematics& bones,const std::array<u16,3>& ids,const std::array<Fmatrix,3>& rotations){
    const auto count=bones.LL_BoneCount();if(!count||count>corpse_pose::max_bones)return {};
    np::SightPose p;p.rig=corpse_pose::native_rig::signature(bones);if(!p.rig)return {};
    for(std::size_t n=0;n<ids.size();++n){
        if(ids[n]>=count||ids[n]==bones.LL_GetBoneRoot()||!bones.LL_GetBoneVisible(ids[n]))return {};
        const auto rotation=rig::orientation(rotations[n]);if(!rotation)return {};
        p.bones[n]=std::uint8_t(ids[n]);p.rotations[n]=*rotation;
    }
    return np::valid(p)?std::optional<np::SightPose>(p):std::nullopt;
}

// This object belongs only to one independent renderer-owned Mesh. The
// three stable callback inputs contain local numeric matrices, no NPC
// pointer, stock callback, world transform, target position, or enemy.
class Playback final {
    IKinematics* owner_{};std::uint64_t rig_{};
    std::array<std::uint8_t,3> ids_{};
    std::array<Fmatrix,3> rotations_{};
    np::SightTrack track_;
    std::optional<np::SightPose> shown_;
    std::uint32_t rejected_{};
    static void rotate(CBoneInstance* b){
        if(!b||!b->callback_param()||!_valid(b->mTransform))return;
        const auto& rotation=*static_cast<const Fmatrix*>(b->callback_param());
        const auto position=b->mTransform.c;
        Fmatrix actual=b->mTransform;actual.mulA_43(rotation);actual.c=position;
        if(_valid(actual))b->mTransform=actual;
    }
    bool callbacks_current(IKinematics& k)const {
        if(owner_!=&k)return false;
        const auto count=k.LL_BoneCount();
        for(std::size_t i=0;i<ids_.size();++i){
            if(ids_[i]>=count||!k.LL_GetBoneVisible(ids_[i]))return false;
            auto& bi=k.LL_GetBoneInstance(ids_[i]);
            if(bi.callback()!=rotate||bi.callback_param()!=&rotations_[i]||bi.callback_overwrite()||bi.callback_type()!=bctCustom)return false;
        }
        return true;
    }
public:
    Playback()=default;Playback(const Playback&)=delete;Playback& operator=(const Playback&)=delete;
    ~Playback(){clear();}
    void clear(){
        if(owner_){
            const auto count=owner_->LL_BoneCount();
            // Only our owned callbacks retire. An unexpected external
            // callback remains untouched rather than being overwritten.
            for(std::size_t i=0;i<ids_.size();++i)if(ids_[i]<count){
                auto& bi=owner_->LL_GetBoneInstance(ids_[i]);
                if(bi.callback()==rotate&&bi.callback_param()==&rotations_[i])bi.reset_callback();
            }
            owner_->CalculateBones_Invalidate();
        }
        owner_=nullptr;rig_=0;track_={};shown_.reset();rejected_=0;
    }
    bool update(IKinematics& k,const np::SightPose* pose,std::uint32_t sequence,std::uint16_t known_age_ms,np::Clock::time_point now){
        if(!pose||!sequence||known_age_ms>=np::cycle_ttl_ms||!np::valid(*pose)){clear();return false;}
        if(sequence==rejected_)return false;
        const auto fail=[&](){clear();rejected_=sequence;return false;};
        if(owner_&&(owner_!=&k||rig_!=pose->rig||ids_!=pose->bones))clear();
        if(owner_&&!callbacks_current(k))return fail();
        if(!owner_){
            const auto count=k.LL_BoneCount();if(!k.dcast_PKinematicsAnimated()||!count||count>corpse_pose::max_bones||corpse_pose::native_rig::signature(k)!=pose->rig)return fail();
            for(auto id:pose->bones){
                if(id>=count||id==k.LL_GetBoneRoot()||!k.LL_GetBoneVisible(id))return fail();
                auto& bi=k.LL_GetBoneInstance(id);
                if(bi.callback()||bi.callback_param()||bi.callback_overwrite())return fail();
            }
        }
        if(!track_.accept(*pose,sequence,now))return fail();
        const auto sample=track_.sample(now);if(!sample)return fail();
        std::array<Fmatrix,3> actual;
        for(std::size_t i=0;i<actual.size();++i)
            if(!rig::matrix(sample->rotations[i],Fvector().set(0.f,0.f,0.f),actual[i]))return fail();
        if(shown_&&*shown_==*sample&&owner_)return true;
        rotations_=actual;shown_=sample;
        if(!owner_){
            owner_=&k;rig_=pose->rig;ids_=pose->bones;
            for(std::size_t i=0;i<ids_.size();++i)
                k.LL_GetBoneInstance(ids_[i]).set_callback(bctCustom,rotate,&rotations_[i],FALSE);
        }
        // Native ordinary animation has already updated its tracks. The
        // stock recursive BuildBoneMatrix will now apply our same local
        // additive rotations before computing each mRenderTransform.
        k.CalculateBones_Invalidate();return true;
    }
};
}
