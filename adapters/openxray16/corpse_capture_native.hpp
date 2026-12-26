#pragma once
#include "corpse_rig_native.hpp"
#include "GameObject.h"
#include "entity_alive.h"
#include "PhysicsShellHolder.h"
#include "xrPhysics/PhysicsShell.h"

namespace oxrmp::corpse_pose {
inline bool close_matrix(const Fmatrix& a,const Fmatrix& b,float translation,float basis){
    return native_rig::rigid(a)&&native_rig::rigid(b)&&a.c.distance_to_sqr(b.c)<=translation*translation&&
        a.i.distance_to_sqr(b.i)<=basis*basis&&a.j.distance_to_sqr(b.j)<=basis*basis&&a.k.distance_to_sqr(b.k)<=basis*basis;
}
// Cheap read-only source feasibility check for relevance ranking. Exact rig
// and actual stock dynamic bone agreement are still required at capture.
inline CPhysicsShell* sleeping_shell(CGameObject& object){
    auto* actual=object.cast_entity_alive();auto* holder=object.cast_physics_shell_holder();
    auto* shell=holder?holder->PPhysicsShell():nullptr;
    if(!actual||actual->g_Alive()||object.getDestroy()||!object.getReady()||
       !shell||object.physics_shell()!=static_cast<IPhysicsShell*>(shell)||!shell->isFullActive()||shell->isEnabled()||!object.Visual())return nullptr;
    return shell;
}
// True host-owned stock corpse only. No CalculateBones on this visual (stock
// physics callbacks may change activation), no simulator step or state write.
// The already-rendered kinematic pose must agree with the sleeping body's
// exact dynamic bone transforms from the stock const read-only getter.
inline std::optional<Snapshot> observe(CGameObject& object,std::uint64_t incarnation,std::uint64_t model,
    const std::array<std::int32_t,3>& canonical_root){
    auto* shell=sleeping_shell(object);if(!incarnation||!model||!shell)return {};
    auto* k=object.Visual()->dcast_PKinematics();if(!k)return {};
    const auto count=k->LL_BoneCount();const auto root=k->LL_GetBoneRoot();
    if(!count||count>max_bones||root>=count)return {};
    Snapshot out;out.id=incarnation;out.model=model;out.rig=native_rig::signature(*k);
    if(!out.rig)return {};
    out.visible=k->LL_GetBonesVisible();out.bones=static_cast<std::uint8_t>(count);out.root=static_cast<std::uint8_t>(root);
    if(!out.visible||!(out.visible&(UINT64_C(1)<<root))||(count<64&&(out.visible>>count)))return {};
    const auto& transform=object.XFORM();const auto rotation=native_rig::orientation(transform);if(!rotation)return {};
    out.root_rotation=*rotation;out.root_cm=canonical_root;
    const auto pos=object.Position();if(transform.c.distance_to_sqr(pos)>1e-6f)return {};
    const float xyz[]={transform.c.x,transform.c.y,transform.c.z};
    for(unsigned i=0;i<3;++i)if(std::abs(xyz[i])>1000000.f||std::llround(double(xyz[i])*100.)!=canonical_root[i])return {};
    for(u16 i=0;i<count;++i)if(out.visible&(UINT64_C(1)<<i)){
        const auto& bone=static_cast<const IKinematics&>(*k).LL_GetTransform(i);
        const auto row=native_rig::capture(bone);if(!row)return {};
        Fmatrix expected;expected.mul_43(bone,k->LL_GetData(i).m2b_transform);
        if(!close_matrix(expected,k->LL_GetTransform_R(i),.001f,.002f))return {};
        out.pose.push_back(*row);
    }
    const auto elements=shell->get_ElementsNumber();if(!elements||elements>max_bones)return {};
    unsigned visible_physics=0;std::uint64_t encountered=0;
    for(u16 n=0;n<elements;++n){
        const auto* el=static_cast<const CPhysicsShell&>(*shell).get_ElementByStoreOrder(n);
        if(!el||!el->isFullActive()||el->isEnabled()||el->m_SelfID>=count)return {};
        const auto i=el->m_SelfID;const auto bit=UINT64_C(1)<<i;
        if(encountered&bit)return {};encountered|=bit;
        if(!(out.visible&bit))continue;
        auto& bi=k->LL_GetBoneInstance(i);
        if(bi.callback_type()!=bctPhysics||!bi.callback()||!bi.callback_overwrite()||bi.callback_param()!=el)return {};
        // This const stock getter reads actual dynamic rigid-body transforms,
        // unlike InterpolateGlobalTransform which can alter interpolation flags.
        Fmatrix native;el->GetGlobalTransformDynamic(&native);
        Fmatrix rendered;rendered.mul_43(transform,static_cast<const IKinematics&>(*k).LL_GetTransform(i));
        if(!close_matrix(native,rendered,.03f,.03f))return {};
        ++visible_physics;
    }
    return visible_physics&&valid(out)?std::optional<Snapshot>(std::move(out)):std::nullopt;
}
}
