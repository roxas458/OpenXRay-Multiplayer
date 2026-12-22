// A real xrCore bone transform receives the transmitted world look direction.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "remote_gaze.hpp"
#include <array>
#include <cmath>
using namespace oxrmp::gaze;
int main(){
 for(float body:{0.f,PI_DIV_2,-PI_DIV_2,PI-.01f}){
  Fmatrix base;base.rotateY(body);
  for(float delta:{-.62f,0.f,.62f}) for(float pitch:{-.33f,0.f,.33f}){
   const float yaw=body+delta; std::array<float,3> look={std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
   const auto sampled=actor_direction(-yaw,-pitch,base.k);
   if(!sampled.similar(Fvector().set(look[0],look[1],look[2]),.001f))return 6;
   Angles a=relative(body,{sampled.x,sampled.y,sampled.z});Fmatrix pose;pose.identity();pose.c.set(1,2,3);
   apply(pose,a.yaw,a.pitch);Fvector world;base.transform_dir(world,pose.k);
   if(!world.similar(Fvector().set(look[0],look[1],look[2]),.001f)||!pose.c.similar(Fvector().set(1,2,3)))return 1;
  }
 }
 auto bad=relative(0.f,{NAN,0,1});if(bad.yaw||bad.pitch)return 2;
 Slot slot;CBoneInstance bone{};bone.mTransform.identity();bone.mTransform.c.set(0,1,0);set(slot,.4f,.12f);
 if(!install(bone,slot)||install(bone,slot))return 3;
 bone.callback()(&bone); if(bone.mTransform.k.x<=0||bone.mTransform.k.y<=0||bone.mTransform.c.y!=1.f)return 4;
 remove(bone,slot);if(bone.callback()||bone.callback_param())return 5;
 return 0;
}
