// Exercise the same world attachment projector used by the final xrGame renderable
// using real pinned Fmatrix/Fvector, synthetic bones and no proprietary models.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "loadout_projection.hpp"
#include "native_mount_pose.hpp"
#include <cstring>
#include <cstdlib>
#include "xrCore/FS.h"
#include "xrCore/xrMemory.h"
#include <cstdio>
#include <limits>
using namespace oxrmp::held;
// Production logic against a recording kinematics interface. Use real pinned
// Fmatrix, CInifile and the exact stock bone names; no retail OGF is bundled.
struct Bones {
 u64 mask=31;int writes=0,invalid=0;
 u16 LL_BoneCount() const {return 6;}
 u16 LL_BoneID(const char* n)const{
  const char* names[]={"wpn_scope","wpn_silencer","wpn_launcher","wpn_grenade_launcher"};
  for(u16 i=0;i<4;++i)if(std::strcmp(n,names[i])==0)return i;
  return u16(-1);
 }
 bool LL_GetBoneVisible(u16 i)const{return (mask&(u64(1)<<i))!=0;}
 void LL_SetBoneVisible(u16 i,BOOL on,BOOL recursive){
  if(!recursive)std::abort();
  on?mask|=u64(1)<<i:mask&=~(u64(1)<<i);++writes;
 }
 void CalculateBones_Invalidate(){++invalid;}
};
int run() {
    Fmatrix actor,right,other,offset,out;
    actor.rotateY(PI_DIV_2); actor.c.set(13,2,-7);
    right.identity(); right.c.set(0.3f,1.3f,0.2f);
    other.identity(); other.c.set(0.3f,1.3f,0.7f);
    offset.identity(); offset.c.z=0.1f;
    if(!attach_frame(actor,right,other,offset,out)) return 1;
    Fvector expected; Fvector p;p.set(.3f,1.3f,.3f);actor.transform_tiny(expected,p);
    if(!out.c.similar(expected,0.0001f) || !out.k.similar(actor.k,0.0001f)) return 2;
    other.c.set(right.c); if(attach_frame(actor,right,other,offset,out)) return 3;
    other.c.set(right.c);other.c.y+=1; if(attach_frame(actor,right,other,offset,out)) return 4;
    other.c.z+=.2f; right.c.x=std::numeric_limits<float>::quiet_NaN();
    if(attach_frame(actor,right,other,offset,out)) return 5;
    char fixture[]=R"([actor]
weapon_bone0 = wrist
weapon_bone1 = left
weapon_bone2 = finger
[rifle_hud]
a = 1
[rifle]
class = WP_TEST
hud = rifle_hud
visual = dynamics\props\held_rifle.ogf
position = 0,0,0.1
orientation = 0,0,0
strap_bone0 = spine
strap_bone1 = shoulder
strap_position = 0.1,0.2,0.3
strap_orientation = 0,0,0
hand_dependence = 2
animation_slot = 3
scope_status = 1
silencer_status = 2
grenade_launcher_status = 0
[detector]
class = DET_SIMP
visual = supported/detector.ogf
attach_bone_name = bip01_l_hand
attach_angle_offset = 0,0,0
attach_position_offset = 0.1,0,0
[lamp]
class = TORCH_S
visual = supported/lamp.ogf
attach_bone_name = bip01_head
attach_angle_offset = 0,0,0
attach_position_offset = 0,0.12,0
light_trace_bone = lamp_trace
[badlamp]:lamp
visual = ../outside
[missing]:rifle
visual = dynamics\props\missing
[pistol]:rifle
hand_dependence = 1
[bad]:rifle
visual = ..\untrusted
)";
    IReader reader(fixture,sizeof(fixture)-1);CInifile cfg(&reader);
    Catalog cat; cat.configure(&cfg,"actor");
    if(cat.anchors[0]!="wrist" || cat.anchors[1]!="left" || cat.anchors[2]!="finger") return 6;
    auto installed=[](const std::string& path){return path=="dynamics\\props\\held_rifle";};
    Asset asset;
    if(!resolve(cat,oxrmp::section_id("rifle"),asset,installed) || asset.one_hand || asset.slot!=3 || !asset.offset.c.similar(Fvector().set(0,0,.1f)))return 7;
    if(!asset.strap_offset||!asset.strap_offset->c.similar(Fvector().set(.1f,.2f,.3f))||
       !native_mount_offset_id(*asset.strap_offset)||native_mount_offset_id(*asset.strap_offset)==native_mount_offset_id(asset.offset))return 25;
    // The pinned stock mount keeps the unnormalized lateral component;
    // detached approximation is not substituted for this exact mount.
    actor.identity();right.identity();other.identity();offset.identity();
    right.j.set(0,.8f,.6f);other.c.set(0,0,1);
    if(!attach_stock_frame(actor,right,other,offset,out)||std::abs(out.i.magnitude()-.8f)>.001f)return 26;
    if(!attach_frame(actor,right,other,offset,out)||std::abs(out.i.magnitude()-1.f)>.001f)return 27;
    actor.rotateY(PI_DIV_2);actor.c.set(13,2,-7);
    if(!resolve(cat,oxrmp::section_id("pistol"),asset,installed) || !asset.one_hand) return 8;
    if(support_anchor(false,false)!=1||support_anchor(false,true)!=2||
       support_anchor(true,false)!=2||support_anchor(true,true)!=2||support_anchor(false,false)!=1)return 24;
    for(const char* item:{"bad","missing","not_in_local_ini","actor"}) if(resolve(cat,oxrmp::section_id(item),asset,installed))return 9;
    if(resolve(cat,0,asset,installed))return 10;
    using namespace oxrmp::loadout;using State=oxrmp::OutfitState;
    if(body_model(State::unequipped,"","suit","base","old_suit","other")!="base" ||
       body_model(State::unequipped,"remote_base","","local_base","old","")!="remote_base" ||
       !body_model(State::unequipped,"","","","old_suit","old_suit").empty() ||
       body_model(State::equipped,"old","suit","base","old","")!="suit" ||
       body_model(State::unknown,"","","base","old","")!="old")return 11;
    Bones bones;
    if(!resolve(cat,oxrmp::section_id("pistol"),asset,installed))return 12;
    project_addons(bones,asset.addon_status,true,0);
    if(bones.mask!=17 || bones.writes!=3)return 13;
    project_addons(bones,asset.addon_status,true,addon_mask(false,true,false));
    if(bones.mask!=19||bones.writes!=4)return 14;
    project_addons(bones,asset.addon_status,true,2);if(bones.writes!=4)return 15;
    project_addons(bones,asset.addon_status,false,0);if(bones.mask!=17)return 16;
    GadgetAsset g;auto devices=[](const std::string& n){return n=="supported\\lamp"||n=="supported\\detector";};
    if(!gadget_asset(cat,oxrmp::section_id("detector"),Gadget::detector,g,devices)||g.bone!="bip01_l_hand")return 17;
    Fmatrix hand;hand.identity();hand.c.set(.1f,1.3f,.2f);if(!bone_frame(actor,hand,g.offset,out))return 18;
    p.set(.2f,1.3f,.2f);actor.transform_tiny(expected,p);if(!out.c.similar(expected,.001f))return 19;
    if(!gadget_asset(cat,oxrmp::section_id("lamp"),Gadget::torch,g,devices)||g.bone!="bip01_head"||g.trace!="lamp_trace")return 20;
    Fmatrix head;head.identity();head.c.set(0,1.6f,0);if(!bone_frame(actor,head,g.offset,out))return 21;
    Fvector point,dir,side;if(!lamp_frame(out,{1,0,0},point,dir,side)||!point.similar(out.c)||!dir.similar(Fvector().set(1,0,0))||std::abs(dir.dotproduct(side))>1.e-4)return 22;
    if(lamp_frame(out,{0,0,0},point,dir,side)||gadget_asset(cat,oxrmp::section_id("badlamp"),Gadget::torch,g,devices)||
       gadget_asset(cat,oxrmp::section_id("detector"),Gadget::torch,g,devices)||gadget_asset(cat,0,Gadget::detector,g,devices))return 23;
    std::puts("native loadout: unequip/swap, pistol addon off/on/off, true left hand and head mesh/light pose passed");
    std::puts("native held attachment: animated hand-frame rotation/offset and invalid pose rejection, real INI item/rig selection and refusals passed");
    return 0;
}

int main(){Memory._initialize(); int rc=run(); Memory._destroy(); return rc;}
