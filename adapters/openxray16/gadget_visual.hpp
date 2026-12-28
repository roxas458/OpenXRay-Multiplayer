#pragma once
#include "loadout_projection.hpp"
#include "held_visual.hpp"
#include "oxrmp/party_gadget.hpp"

namespace oxrmp::loadout {
// A renderable mesh and optional presentation-only lamp; never an inventory/AI object.
class GadgetVisual {
 Gadget type_;std::uint64_t id_=0;GadgetAsset asset_;IRenderVisual* model_=nullptr;
 ref_light spot_,omni_;ref_glow glow_;Fmatrix frame_{};
 u16 anchor_=BI_NONE,guide_=BI_NONE,trace_=BI_NONE;
 u64 original_mask_=0;bool mask_saved_=false,show_=false,lit_=false,profile_tried_=false;
 std::chrono::steady_clock::time_point retry_{};
 party_gadget::Mount strict_mount_{};const IKinematics* strict_owner_{};const CInifile* strict_settings_{};
 void dark(){
  if(spot_)spot_->set_active(false);
  if(omni_)omni_->set_active(false);
  if(glow_)glow_->set_active(false);
 }
 void release(){
  dark();spot_.destroy();omni_.destroy();glow_.destroy();
  if(model_ && mask_saved_)if(auto* k=model_->dcast_PKinematics()){k->LL_SetBonesVisible(original_mask_);k->CalculateBones_Invalidate();}
  if(model_&&GEnv.Render)GEnv.Render->model_Delete(model_);
  model_=nullptr;anchor_=guide_=trace_=BI_NONE;show_=lit_=mask_saved_=profile_tried_=false;
 }
 void lamp_profile(IKinematics& k){
  profile_tried_=true;
  auto* ini=k.LL_UserData();constexpr const char* sec="torch_definition";
  if(!ini||!ini->section_exist(sec))return;
  const bool r2=GEnv.Render->GenerationIsR2OrHigher();const char* color=r2?"color_r2":"color",*range=r2?"range_r2":"range";
  for(auto field:{"guide_bone","spot_texture","glow_texture","spot_angle","glow_radius",color,range})
      if(!ini->line_exist(sec,field))return;
  auto* guide=ini->r_string(sec,"guide_bone"); if(!guide||!*guide)return;
  guide_=k.LL_BoneID(guide);if(guide_>=k.LL_BoneCount())return;
  const auto clr=ini->r_fcolor(sec,color);const auto radius=ini->r_float(sec,range),cone=ini->r_float(sec,"spot_angle"),glow_size=ini->r_float(sec,"glow_radius");
  if(!std::isfinite(radius)||!std::isfinite(cone)||!std::isfinite(glow_size)||!std::isfinite(clr.r)||!std::isfinite(clr.g)||!std::isfinite(clr.b)||
      radius<=0.f||cone<=0.f||glow_size<=0.f)return;
  const bool exact=strict_mount_.present();
  // Only an authenticated native host emitter owns a second light. Keep the
  // legacy display-budget proxy inexpensive and never infer fill from gaze.
  if(exact){
   const char* fill_color=r2?"omni_color_r2":"omni_color",*fill_range=r2?"omni_range_r2":"omni_range";
   if(!ini->line_exist(sec,fill_color)||!ini->line_exist(sec,fill_range))return;
   const auto fill=ini->r_fcolor(sec,fill_color);const float distance=ini->r_float(sec,fill_range);
   if(!std::isfinite(fill.r)||!std::isfinite(fill.g)||!std::isfinite(fill.b)||!std::isfinite(distance)||
      fill.r<0.f||fill.g<0.f||fill.b<0.f||distance<=0.f)return;
   omni_=GEnv.Render->light_create();
   if(omni_){omni_->set_active(false);omni_->set_type(IRender_Light::POINT);omni_->set_shadow(false);
    omni_->set_range(std::clamp(distance,.1f,25.f));omni_->set_color(fill);}
  }
  spot_=GEnv.Render->light_create();glow_=GEnv.Render->glow_create();
  if(spot_){spot_->set_active(false);spot_->set_type(IRender_Light::SPOT);spot_->set_shadow(exact);
   spot_->set_volumetric(false);spot_->set_range(std::clamp(radius,.1f,25.f));spot_->set_cone(deg2rad(std::clamp(cone,1.f,100.f)));
   spot_->set_color(clr);spot_->set_texture(ini->r_string(sec,"spot_texture"));}
  if(glow_){glow_->set_active(false);glow_->set_texture(ini->r_string(sec,"glow_texture"));
   glow_->set_color(clr);glow_->set_radius(std::clamp(glow_size,.01f,.25f));}
 }
public:
 explicit GadgetVisual(Gadget t):type_(t){}
 ~GadgetVisual(){release();}
 GadgetVisual(const GadgetVisual&)=delete;GadgetVisual& operator=(const GadgetVisual&)=delete;
 void clear(){release();id_=0;retry_={};strict_mount_={};strict_owner_=nullptr;strict_settings_=nullptr;}
 void suspend(){show_=false;dark();} // culled mesh: no light/geometry; exact assets can be reborrowed
 void update(std::uint64_t id,IKinematics* owner,const Fmatrix& body,const std::array<float,3>& look,bool on,bool budget){
  if(id!=id_){release();id_=id;retry_={};}show_=false;
  if(!id||!owner){dark();return;}
  if(!model_){
   const auto now=std::chrono::steady_clock::now();if(now<retry_)return;retry_=now+std::chrono::seconds(2);
   if(!gadget_asset(held::catalog(),id,type_,asset_,[](const std::string& m){string_path path;return bool(FS.exist(path,"$game_meshes$",(m+".ogf").c_str()));}))return;
   anchor_=owner->LL_BoneID(asset_.bone.c_str());if(anchor_>=owner->LL_BoneCount())return;
   model_=GEnv.Render->model_Create(asset_.mesh.c_str());if(!model_)return;
   if(auto* k=model_->dcast_PKinematics())if(type_==Gadget::torch && k->LL_BoneCount()<=64){
    original_mask_=k->LL_GetBonesVisible();mask_saved_=true;
    if(!asset_.trace.empty())trace_=k->LL_BoneID(asset_.trace.c_str());
    lit_=!on; // force initial on/off even when a model comes from the pool
   }
  }
  if(anchor_>=owner->LL_BoneCount()||!bone_frame(body,owner->LL_GetTransform(anchor_),asset_.offset,frame_)){dark();return;}
  show_=true;
  auto* k=model_->dcast_PKinematics();
  if(!k){dark();return;}
  if(type_==Gadget::torch && lit_!=on){lit_=on;if(trace_<k->LL_BoneCount() && mask_saved_){k->LL_SetBoneVisible(trace_,on,TRUE);k->CalculateBones_Invalidate();}}
  k->CalculateBones();
  if(type_!=Gadget::torch||!on||!budget){dark();return;}
  if(!profile_tried_)lamp_profile(*k);
  if(guide_>=k->LL_BoneCount()){dark();return;}
  Fmatrix emitter;emitter.mul_43(frame_,k->LL_GetTransform(guide_));
  Fvector pos,dir,right;if(!lamp_frame(emitter,look,pos,dir,right)){dark();return;}
  Fvector spot_position=pos;
  if(strict_mount_.present()&&type_==Gadget::torch){
   // Match original CTorch::UpdateCL's stock emitter-relative offset.
   // The detached render body is interpolated, not the host's stale world
   // position; direction remains the actual signed native light direction.
   const bool r1=GEnv.Render->GenerationIsR1();
   spot_position.mad(emitter.i,r1?0.f:-.2f);spot_position.mad(emitter.j,.1f);spot_position.mad(emitter.k,r1?0.f:-.3f);
   // CTorch's point light has its own guide-relative offset on both
   // render paths. Neither the spot nor fill should lag at its last pose.
   if(omni_){
    Fvector fill_position=pos;fill_position.mad(emitter.i,-.2f);fill_position.mad(emitter.j,.1f);fill_position.mad(emitter.k,-.1f);
    if(!held::finite_vector(fill_position)||!held::finite_vector(spot_position)){dark();return;}
    omni_->set_position(fill_position);omni_->set_rotation(dir,right);omni_->set_active(true);
   }
  }
  if(spot_){spot_->set_position(spot_position);spot_->set_rotation(dir,right);spot_->set_active(true);}
  if(glow_){glow_->set_position(pos);glow_->set_direction(dir);glow_->set_active(true);}
 }
 // Signed native observer renderer. Reuse the stock authored local asset
 // only after the actual source section/model/rig/offset/bone matches.
 // Legacy visual preview retains its existing independent fallback.
 void update_exact(const party_gadget::Mount& mount,IKinematics* owner,const Fmatrix& body,
        const std::array<float,3>& look,bool on,bool beam){
  if(!party_gadget::valid(mount)||!mount.present()||!owner||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||
     !FS.path_exist("$game_meshes$")||!pSettings){if(id_||strict_mount_.present())clear();return;}
  if(strict_mount_!=mount||strict_owner_!=owner||strict_settings_!=pSettings){
   // A matching numeric mount alone does not identify this skeleton or
   // installation. Drop old render resources before re-proving the new one.
   if(id_)clear();
   held::catalog().configure(pSettings,"actor");
   GadgetAsset exact;
   if(!gadget_asset(held::catalog(),mount.section,type_,exact,[](const std::string& m){
       string_path path;return bool(FS.exist(path,"$game_meshes$",(m+".ogf").c_str()));
     },true)||model_id(exact.mesh)!=mount.model||owner->LL_BoneCount()>64||
     corpse_pose::native_rig::signature(*owner)!=mount.rig||owner->LL_BoneID(exact.bone.c_str())!=mount.bone||
     mount.bone==owner->LL_GetBoneRoot()||mount.bone>=owner->LL_BoneCount()||
     held::native_mount_offset_id(exact.offset)!=mount.offset){clear();return;}
   strict_mount_=mount;strict_owner_=owner;strict_settings_=pSettings;
  }
  if(mount.bone>=owner->LL_BoneCount()||!owner->LL_GetBoneVisible(mount.bone)){dark();show_=false;return;}
  update(mount.section,owner,body,look,on,beam);
  if(model_&&(model_id(asset_.mesh)!=mount.model||anchor_!=mount.bone||held::native_mount_offset_id(asset_.offset)!=mount.offset))clear();
 }
 void submit(u32 context,IRenderable* root){if(show_&&model_)GEnv.Render->add_Visual(context,root,model_,frame_);}
};
}
