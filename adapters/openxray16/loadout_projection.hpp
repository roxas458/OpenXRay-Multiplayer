#pragma once
#include "held_asset.hpp"
#include "oxrmp/party_gadget.hpp"
#include <algorithm>
#include <array>
namespace oxrmp::loadout {
// Distinguish a known empty slot from lost/unknown appearance data. An old armored
// model is never an acceptable answer to a confirmed unequip.
inline std::string body_model(OutfitState state,const std::string& reported,const std::string& section_model,
                              const std::string& base,const std::string& current,const std::string& fallback) {
 if(state==OutfitState::unequipped) return !reported.empty()?reported:base;
 if(state==OutfitState::equipped) return !section_model.empty()?section_model:(!reported.empty()?reported:base);
 return !reported.empty()?reported:(!current.empty()?current:(!base.empty()?base:fallback));
}
inline std::uint8_t addon_mask(bool scope,bool silencer,bool launcher){
 return std::uint8_t((scope?1:0)|(silencer?2:0)|(launcher?4:0));
}
// Mirrors Weapon.cpp's world-model identifiers (not the HUD mesh or inventory icon).
// Permanent parts remain authored; disabled parts never appear. Each proxy owns this mask.
template<class Bones> inline void project_addons(Bones& k,const std::array<int,3>& status,bool known,std::uint8_t mask){
 const char* names[]={"wpn_scope","wpn_silencer","wpn_launcher","wpn_grenade_launcher"};
 const auto count=k.LL_BoneCount();
 if(!count||count>64)return;
 bool changed=false;
 for(unsigned i=0;i<4;++i){
  auto id=k.LL_BoneID(names[i]); if(id>=count)continue;
  const unsigned bit=i==3?2:i; const int cfg=status[bit];
  if(cfg==1)continue; // permanent geometry: keep the mesh's authored state, like stock
  bool visible=cfg==2 && known && (mask&(1u<<bit));
  if(bool(k.LL_GetBoneVisible(id))!=visible){ k.LL_SetBoneVisible(id,visible,TRUE);changed=true;}
 }
 if(changed)k.CalculateBones_Invalidate();
}
inline bool bone_frame(const Fmatrix& body,const Fmatrix& bone,const Fmatrix& offset,Fmatrix& out){
 if(!held::finite_matrix(body)||!held::finite_matrix(bone)||!held::finite_matrix(offset)
    ||bone.i.square_magnitude()<.01f||bone.j.square_magnitude()<.01f||bone.k.square_magnitude()<.01f)return false;
 Fmatrix local;local.mul_43(bone,offset);out.mul_43(body,local);return held::finite_matrix(out);
}
enum class Gadget {detector,torch};
inline bool gadget_class(std::string cls,Gadget type){
 while(!cls.empty()&&cls.back()==' ')cls.pop_back();
 // Native and stock script factory aliases. Unknown mod classes are not interpreted as gear.
 if(type==Gadget::torch)return cls=="D_TORCH"||cls=="TORCH_S";
 return cls=="D_SIMDET"||cls=="D_ADVANC"||cls=="D_ELITE"||cls=="D_SCIENT"||
        cls=="DET_SIMP"||cls=="DET_ADVA"||cls=="DET_ELIT"||cls=="DET_SCIE";
}
struct GadgetAsset {std::string mesh,bone,trace;Fmatrix offset{};};
template<class Installed> inline bool gadget_asset(const held::Catalog& c,std::uint64_t id,Gadget type,GadgetAsset& out,Installed installed,bool strict=false){
 const auto it=c.sections.find(id); if(!id||!c.settings||it==c.sections.end()||it->second.empty())return false;
 const auto* s=it->second.c_str();const auto& ini=*c.settings;
 if(!ini.line_exist(s,"class")||!ini.line_exist(s,"visual"))return false;
 auto cls=ini.r_string(s,"class");if(!cls||!gadget_class(cls,type))return false;
 if(strict&&type==Gadget::detector&&!party_gadget::host_detector_class(id,cls))return false;
 const auto* visual=ini.r_string(s,"visual");out.mesh=normalize_model(visual?visual:"");
 if(out.mesh.empty()||!installed(out.mesh))return false;
 out.bone=type==Gadget::torch?"bip01_head":"bip01_l_hand";out.offset.identity();out.trace.clear();
 // CAttachableItem angles are already radians. Belt/hip offsets are not hand offsets.
 const char* configured=ini.line_exist(s,"attach_bone_name")?ini.r_string(s,"attach_bone_name"):nullptr;
 if(strict&&(!configured||out.bone!=configured||!ini.line_exist(s,"attach_angle_offset")||!ini.line_exist(s,"attach_position_offset")))return false;
 if(configured&&out.bone==configured&&ini.line_exist(s,"attach_angle_offset")&&ini.line_exist(s,"attach_position_offset")){
  const auto rot=ini.r_fvector3(s,"attach_angle_offset"),pos=ini.r_fvector3(s,"attach_position_offset");
  if(!held::finite_vector(rot)||!held::finite_vector(pos)||pos.square_magnitude()>1.f)return false;
  out.offset.setHPB(rot.x,rot.y,rot.z);out.offset.c=pos;
 }
 if(type==Gadget::torch&&ini.line_exist(s,"light_trace_bone")){auto name=ini.r_string(s,"light_trace_bone");if(name&&*name)out.trace=name;}
 return true;
}
inline bool lamp_frame(const Fmatrix& fixture,const std::array<float,3>& look,Fvector& pos,Fvector& dir,Fvector& right){
 if(!held::finite_matrix(fixture))return false;
 dir.set(look[0],look[1],look[2]);if(!held::finite_vector(dir)||dir.square_magnitude()<.01f)return false;
 dir.normalize();Fvector up;Fvector::generate_orthonormal_basis_normalized(dir,up,right);pos=fixture.c;
 return held::finite_vector(right);
}
}
