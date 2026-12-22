#pragma once
#include "xrCore/Animation/Bone.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace oxrmp::gaze {
struct Angles { float yaw=0.f,pitch=0.f; };
// Wire heading is atan2(+X,+Z); rotateY has this same convention. setHPB
// uses the opposite heading sign. Relative upper-body motion must not spin the feet.
inline Fvector actor_direction(float native_yaw,float native_pitch,const Fvector& fallback){
 if(!std::isfinite(native_yaw)||!std::isfinite(native_pitch))return fallback;
 Fvector dir;dir.setHP(native_yaw,-native_pitch);return dir;
}
inline Angles relative(float body,const std::array<float,3>& v) noexcept {
 const float horizontal=std::hypot(v[0],v[2]);
 if(!std::isfinite(body)||!std::isfinite(horizontal)||!std::isfinite(v[1])||horizontal+std::abs(v[1])<.001f)return {};
 const float yaw=horizontal>.001f?std::remainder(std::atan2(v[0],v[2])-body,6.283185307f):0.f;
 return {std::clamp(yaw,-1.25f,1.25f),std::clamp(std::atan2(v[1],horizontal),-1.10f,1.10f)};
}
inline void apply(Fmatrix& transform,float yaw,float pitch) {
 Fmatrix r;r.setHPB(-yaw,pitch,0.f);const auto origin=transform.c;
 transform.mulA_43(r);transform.c=origin;
}
struct Slot { std::atomic<std::uint32_t> angles{0x80008000u}; };
inline bool set(Slot& s,float yaw,float pitch) noexcept {
 auto quant=[](float v){return static_cast<std::uint32_t>(std::lround(v*10000.f)+32768);};
 const auto next=(quant(yaw)<<16)|quant(pitch);return s.angles.exchange(next,std::memory_order_relaxed)!=next;
}
inline void spin(CBoneInstance* bone) {
 auto* s=static_cast<Slot*>(bone->callback_param());if(!s)return;
 const auto q=s->angles.load(std::memory_order_relaxed);
 apply(bone->mTransform,static_cast<float>(static_cast<int>(q>>16)-32768)*.0001f,
       static_cast<float>(static_cast<int>(q&65535u)-32768)*.0001f);
}
inline bool install(CBoneInstance& b,Slot& s){if(b.callback())return false;b.set_callback(bctCustom,&spin,&s);return true;}
inline void remove(CBoneInstance& b,Slot& s){if(b.callback()==&spin&&b.callback_param()==&s)b.reset_callback();}
class Rig {
 std::array<Slot,3> slots_{}; std::array<u16,3> ids_={BI_NONE,BI_NONE,BI_NONE};
public:
 template<class K> void bind(K& k){
  constexpr const char* names[]={"bip01_spine1","bip01_spine2","bip01_head"};
  for(unsigned i=0;i<ids_.size();++i){auto id=k.LL_BoneID(names[i]);if(id!=BI_NONE&&id<k.LL_BoneCount()&&install(k.LL_GetBoneInstance(id),slots_[i]))ids_[i]=id;}
 }
 template<class K> void release(K& k){for(unsigned i=0;i<ids_.size();++i)if(ids_[i]!=BI_NONE){remove(k.LL_GetBoneInstance(ids_[i]),slots_[i]);ids_[i]=BI_NONE;}}
 bool update(Angles a){
  // Pinned ActorAnimation.cpp: zero-yaw/zero-pitch spin0 omitted. Without a
  // required bone, preserve the native motion for that portion of the skeleton.
  constexpr float yw[]={.4f,.4f,.2f},pt[]={.2f,.7f,.1f};bool changed=false;
  for(unsigned i=0;i<ids_.size();++i)if(ids_[i]!=BI_NONE) changed=set(slots_[i],a.yaw*yw[i],a.pitch*pt[i])||changed;
  return changed;
 }
};
}
