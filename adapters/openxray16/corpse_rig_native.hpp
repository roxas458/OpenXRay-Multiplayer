#pragma once
#include "oxrmp/corpse_pose.hpp"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "xrCore/Animation/Bone.hpp"
#include "xrCore/_quaternion.h"
#include <array>

namespace oxrmp::corpse_pose::native_rig {
inline bool rigid(const Fmatrix& m){
    const auto finite=[](const Fvector& v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);};
    if(!finite(m.i)||!finite(m.j)||!finite(m.k)||!finite(m.c))return false;
    const auto unit=[](const Fvector& v){return std::abs(v.square_magnitude()-1.f)<.015f;};
    Fvector cross;cross.crossproduct(m.i,m.j);
    return unit(m.i)&&unit(m.j)&&unit(m.k)&&std::abs(m.i.dotproduct(m.j))<.015f&&
       std::abs(m.i.dotproduct(m.k))<.015f&&std::abs(m.j.dotproduct(m.k))<.015f&&
       std::abs(cross.dotproduct(m.k)-1.f)<.02f;
}
inline std::optional<Q> orientation(const Fmatrix& m){
    if(!rigid(m))return {};
    Fquaternion q;q.set(m);
    return quantize({q.x,q.y,q.z,q.w});
}
inline std::optional<Bone> capture(const Fmatrix& m){
    const auto q=orientation(m);if(!q)return {};
    Bone b;b.q=*q;
    const float p[]={m.c.x,m.c.y,m.c.z};
    for(unsigned i=0;i<3;++i){
        if(std::abs(p[i])>8.192f)return {};
        b.mm[i]=static_cast<std::int16_t>(std::llround(double(p[i])*1000.));
    }
    return valid(b)?std::optional<Bone>(b):std::nullopt;
}
inline bool matrix(const Q& q,const Fvector& p,Fmatrix& out){
    const auto a=rotation(q);if(!a)return false;
    Fquaternion rot;rot.set((*a)[3],(*a)[0],(*a)[1],(*a)[2]); // stock API is W,X,Y,Z
    out.rotation(rot);out.c=p;
    return rigid(out);
}
inline bool decode(const Bone& b,Fmatrix& out){
    if(!valid(b))return false;
    Fvector p;p.set(b.mm[0]*.001f,b.mm[1]*.001f,b.mm[2]*.001f);return matrix(b.q,p,out);
}
inline bool root_matrix(const Snapshot& row,Fmatrix& out){
    if(!valid(row))return false;
    Fvector p;p.set(row.root_cm[0]*.01f,row.root_cm[1]*.01f,row.root_cm[2]*.01f);return matrix(row.root_rotation,p,out);
}
// A model path fingerprint alone does not establish a matching installed
// skeleton. Hash local names/order, parent IDs, quantized bind transforms
// and actual inverse-bind matrices. No received bone names or IDs are used
// as engine lookups, and any ambiguous/malformed rig is refused.
inline std::uint64_t signature(IKinematics& k){
    const auto count=k.LL_BoneCount();const auto root=k.LL_GetBoneRoot();
    if(!count||count>max_bones||root>=count)return 0;
    std::uint64_t h=14695981039346656037ull;
    const auto byte=[&](unsigned x){h^=std::uint8_t(x);h*=1099511628211ull;};
    const auto word=[&](unsigned x){byte(x);byte(x>>8);};
    const auto transform=[&](const Bone& b){for(auto x:b.mm)word(std::uint16_t(x));for(auto x:b.q)word(std::uint16_t(x));};
    word(count);word(root);
    for(u16 i=0;i<count;++i){
        const auto* name=k.LL_BoneName_dbg(i);
        if(!name)return 0;
        const std::string_view n(name);if(n.empty()||n.size()>128||k.LL_BoneID(name)!=i)return 0;
        word(i);word(unsigned(n.size()));for(unsigned char c:n){if(c<33||c>126)return 0;byte(c);}
        auto& bd=k.LL_GetData(i);const auto parent=bd.GetParentID();
        if((i==root&&parent!=BI_NONE)||(i!=root&&(parent>=count||parent==i)))return 0;
        word(parent);
        auto node=i;unsigned hops=0;
        while(node!=root&&hops++<count){node=k.GetBoneData(node).GetParentID();if(node>=count)return 0;}
        if(node!=root)return 0;
        const auto local=capture(bd.bind_transform),inverse=capture(bd.m2b_transform);
        if(!local||!inverse)return 0;
        transform(*local);transform(*inverse);
    }
    return h;
}
// Only for a newly allocated, independent render-only model. Model-space
// transforms are supplied in owned stable storage. Stock CLBone recomputes
// mRenderTransform using the local verified bind matrices. Never install on
// the actual host corpse or a stock gameplay object.
class Override final{
    IKinematics* owner_=nullptr;std::uint64_t mask_{},id_{},model_{},rig_{};
    std::array<Fmatrix,max_bones> bones_{};
    static void copy(CBoneInstance* b){if(b&&b->callback_param())b->mTransform=*static_cast<const Fmatrix*>(b->callback_param());}
public:
    Override()=default;Override(const Override&)=delete;Override& operator=(const Override&)=delete;
    ~Override(){clear();}
    bool bind(IKinematics& k,const Snapshot& row){
        clear();
        if(!valid(row)||k.LL_BoneCount()!=row.bones||k.LL_GetBoneRoot()!=row.root||signature(k)!=row.rig)return false;
        std::size_t at=0;
        for(u16 i=0;i<row.bones;++i)if(row.visible&(UINT64_C(1)<<i))if(!decode(row.pose[at++],bones_[i]))return false;
        const auto initial=k.LL_GetBonesVisible();
        if(!initial||(row.bones<64&&(initial>>row.bones)))return false;
        owner_=&k;mask_=initial;id_=row.id;model_=row.model;rig_=row.rig;
        k.Callback(nullptr,nullptr);
        if(auto* anim=k.dcast_PKinematicsAnimated()){anim->SetUpdateTracksCalback(nullptr);anim->SetBlendDestroyCallback(nullptr);}
        for(u16 i=0;i<row.bones;++i){
            auto& bi=k.LL_GetBoneInstance(i);bi.reset_callback();
            if(row.visible&(UINT64_C(1)<<i))bi.set_callback(bctCustom,copy,&bones_[i],TRUE);
        }
        k.LL_SetBonesVisible(row.visible);k.CalculateBones_Invalidate();return true;
    }
    // Per-frame update of an already owned detached render-only rig. The
    // immutable model/rig identity was verified at bind; callback storage
    // remains at the same address. Decode all transforms before changing
    // any live palette, and refuse unexpected external callback changes.
    bool refresh(IKinematics& k,const Snapshot& row){
        if(owner_!=&k||!valid(row)||row.id!=id_||row.model!=model_||row.rig!=rig_||
           k.LL_BoneCount()!=row.bones||k.LL_GetBoneRoot()!=row.root||k.LL_GetBonesVisible()!=row.visible)return false;
        std::array<Fmatrix,max_bones> decoded{};std::size_t at=0;
        for(u16 i=0;i<row.bones;++i){
            auto& bi=k.LL_GetBoneInstance(i);
            if(row.visible&(UINT64_C(1)<<i)){
                if(bi.callback()!=copy||bi.callback_param()!=&bones_[i]||!bi.callback_overwrite()||bi.callback_type()!=bctCustom||
                   !decode(row.pose[at++],decoded[i]))return false;
            }else if(bi.callback()||bi.callback_param())return false;
        }
        for(u16 i=0;i<row.bones;++i)if(row.visible&(UINT64_C(1)<<i))bones_[i]=decoded[i];
        k.CalculateBones_Invalidate();return true;
    }
    bool verify(const Snapshot& row)const{
        if(!owner_||owner_->LL_BoneCount()!=row.bones||owner_->LL_GetBonesVisible()!=row.visible)return false;
        const auto equal=[](const Fvector& a,const Fvector& b){
            return std::abs(a.x-b.x)<=1e-5f&&std::abs(a.y-b.y)<=1e-5f&&std::abs(a.z-b.z)<=1e-5f;
        };
        for(u16 i=0;i<row.bones;++i)if(row.visible&(UINT64_C(1)<<i)){
            const auto& actual=static_cast<const IKinematics&>(*owner_).LL_GetTransform(i);
            const auto& expected=bones_[i];
            if(!rigid(actual)||!equal(actual.i,expected.i)||!equal(actual.j,expected.j)||
               !equal(actual.k,expected.k)||!equal(actual.c,expected.c))return false;
        }
        return true;
    }
    void clear(){
        if(!owner_)return;
        const auto count=owner_->LL_BoneCount();
        for(u16 i=0;i<count&&i<max_bones;++i)owner_->LL_GetBoneInstance(i).reset_callback();
        owner_->LL_SetBonesVisible(mask_);owner_->CalculateBones_Invalidate();owner_=nullptr;mask_=id_=model_=rig_=0;
    }
};
}
