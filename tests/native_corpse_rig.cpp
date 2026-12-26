// Real pinned xrRender_GL CKinematics/CBoneData/CLBone; synthetic in-memory rig, no gameplay or GPU.
#include "stdafx.h"
#include "SkeletonCustom.h"
#include "corpse_rig_native.hpp"
#include "managed_avatar_native.hpp"
#include <iostream>
using namespace oxrmp::corpse_pose;
using Base=xray::render::render_gl::CKinematics;
struct Rig final:Base{
    explicit Rig(bool different=false){
        m_lod=nullptr;pUserData=nullptr;bone_instances=nullptr;
        bones=xr_new<vecBones>();bone_map_N=xr_new<accel>();bone_map_P=xr_new<accel>();
        auto* a=xr_new<CBoneData>(0);a->name="root";a->SetParentID(BI_NONE);a->bind_transform.identity();
        auto* b=xr_new<CBoneData>(1);b->name="leaf";b->SetParentID(0);b->bind_transform.identity();b->bind_transform.c.set(0,different?.9f:.5f,0);
        a->children.push_back(b);bones->push_back(a);bones->push_back(b);
        Fmatrix identity;identity.identity();a->CalculateM2B(identity);
        bone_map_N->push_back({b->name,1});bone_map_N->push_back({a->name,0});
        *bone_map_P=*bone_map_N;
        std::sort(bone_map_P->begin(),bone_map_P->end(),[](const auto& a,const auto& b){return a.first._get()<b.first._get();});
        iRoot=0;visimask.assign(3);IBoneInstances_Create();Update_Visibility=FALSE;UCalc_Time=0;UCalc_Visibox=0;wm_frame=0;
        Update_Callback=nullptr;Update_Callback_Param=nullptr;
    }
    ~Rig()override{for(auto*& b:*bones)xr_delete(b);xr_delete(bones);xr_delete(bone_map_N);xr_delete(bone_map_P);}
    void compute(){Fmatrix id;id.identity();Bone_Calculate(bones->at(0),&id);}
};
int run(){
    Rig host,guest,wrong(true);
    Snapshot row;row.id=7;row.model=11;row.rig=native_rig::signature(host);row.visible=3;row.bones=2;row.root=0;row.root_cm={10000,-200,3000};
    Fmatrix root;root.rotateZ(.9f);row.root_rotation=*native_rig::orientation(root);
    for(u16 i=0;i<2;++i){
        Fmatrix m;m.rotateX(.4f+float(i));m.c.set(.1f*float(i),.3f,.4f);
        host.LL_GetBoneInstance(i).mTransform=m;auto pose=native_rig::capture(host.LL_GetTransform(i));if(!pose)return 1;row.pose.push_back(*pose);
    }
    if(!row.rig||!valid(row)||native_rig::signature(guest)!=row.rig||native_rig::signature(wrong)==row.rig)return 2;
    native_rig::Override display;
    if(display.bind(wrong,row)||!display.bind(guest,row))return 3;
    guest.compute();
    if(!display.verify(row))return 4;
    for(u16 i=0;i<2;++i){
        Fmatrix expected;expected.mul_43(guest.LL_GetTransform(i),guest.LL_GetData(i).m2b_transform);
        const auto& actual=guest.LL_GetTransform_R(i);
        if(expected.c.distance_to_sqr(actual.c)>1e-10f||expected.i.distance_to_sqr(actual.i)>1e-10f)return 5;
    }
    // Repeated palettes on an independent prop visual must update the
    // exact same installed callback storage rather than tearing down the rig.
    auto moving=row;moving.pose[1].mm[1]+=50;
    auto& leaf=guest.LL_GetBoneInstance(1);const auto callback=leaf.callback();const auto param=leaf.callback_param();
    if(!display.refresh(guest,moving)||leaf.callback()!=callback||leaf.callback_param()!=param)return 18;
    guest.compute();if(!display.verify(moving))return 19;
    auto altered=moving;altered.rig++;if(display.refresh(guest,altered)||display.refresh(wrong,moving))return 20;
    if(!display.verify(moving))return 21;
    display.clear();if(guest.LL_GetBoneInstance(0).callback()||guest.LL_GetBoneInstance(1).callback()||guest.LL_GetBonesVisible()!=3)return 6;
    Fmatrix reconstructed;if(!native_rig::root_matrix(row,reconstructed)||root.i.distance_to_sqr(reconstructed.i)>1e-6f||
       root.j.distance_to_sqr(reconstructed.j)>1e-6f||root.k.distance_to_sqr(reconstructed.k)>1e-6f||
       std::abs(reconstructed.c.x-100.f)>1e-5f||std::abs(reconstructed.c.y+2.f)>1e-5f||std::abs(reconstructed.c.z-30.f)>1e-5f)return 7;
    row.visible=1;row.pose.resize(1);
    if(!display.bind(guest,row))return 8;
    guest.compute();if(!display.verify(row))return 9;
    display.clear();if(guest.LL_GetBonesVisible()!=3)return 10;
    // Living managed actor local visual: exact native source bone snapshot,
    // same physical root and solver step, matching installed model rig.
    namespace av=oxrmp::managed_avatar;
    const oxrmp::companion_input::BodyPose solved{{10000,-200,3000},9000,971};
    root.rotateY(float(9000*oxrmp::native_guest::orientation::rad));root.c.set(100,-2,30);
    auto live=av::capture(host,root,"actors\\fixture",17,solved,19);
    if(!live||!av::valid(*live,solved)||live->bones.id!=17||live->step!=19)return 11;
    auto wrong_look=solved;wrong_look.yaw=-9000;if(av::valid(*live,wrong_look)||av::capture(host,root,"actors\\fixture",17,wrong_look,19))return 12;
    if(display.bind(wrong,live->bones)||!display.bind(guest,live->bones))return 13;
    guest.compute();if(!display.verify(live->bones))return 14;
    Fmatrix next;next.rotateX(.62f);next.c.set(.2f,.19f,.32f);host.LL_GetBoneInstance(1).mTransform=next;
    auto later=av::capture(host,root,"actors\\fixture",17,solved,20);
    if(!later||later->bones.pose==live->bones.pose||!display.bind(guest,later->bones))return 15;
    guest.compute();Fmatrix previous;
    if(!display.verify(later->bones)||!native_rig::decode(live->bones.pose[1],previous)||
       guest.LL_GetTransform(1).c.distance_to_sqr(previous.c)<.001f)return 16;
    display.clear();if(guest.LL_GetBoneInstance(0).callback()||guest.LL_GetBoneInstance(1).callback())return 17;
    std::cout<<"XR stock CKinematics exact local corpse/living rig/pose + CLBone bind callback + wrong rig + release verified\n";
    return 0;
}
int main(){Memory._initialize();static char params[]="";Core.Params=params;const auto code=run();Core.Params=nullptr;Memory._destroy();return code;}
