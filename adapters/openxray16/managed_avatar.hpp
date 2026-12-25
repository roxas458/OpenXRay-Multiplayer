#pragma once
#include "native_guest_motion.hpp"
#include "native_guest_orientation.hpp"
#include "oxrmp/appearance.hpp"
#include "oxrmp/corpse_pose.hpp"
#include <string>

namespace oxrmp::managed_avatar {
// Presentation derives exclusively from the *completed* native physics
// sample. No client motion label or animation name enters this selection.
enum class Gait : std::uint8_t {idle,walk,run,air};
struct Pose {
    bool crouch{};Gait gait=Gait::idle;Direction direction=Direction::forward;
    bool operator==(const Pose& p)const{return crouch==p.crouch&&gait==p.gait&&direction==p.direction;}
};
inline std::optional<Pose> solved(guest_motion::Box box,std::int16_t yaw,const std::array<float,3>& v,
    bool grounded,bool wall,bool moving,bool accelerated){
    if(!guest_motion::valid(box)||yaw< -18000||yaw>18000||(grounded&&wall)||
       !std::all_of(v.begin(),v.end(),[](float f){return std::isfinite(f)&&std::abs(f)<=1000.f;}))return {};
    const auto speed=std::hypot(v[0],v[2]);if(moving!=(speed>=.2f))return {};
    const bool crouch=box!=guest_motion::Box::standing;
    if(!grounded&&!wall)return Pose{crouch,Gait::air,Direction::forward};
    if(!moving)return Pose{crouch,Gait::idle,Direction::forward};
    const auto r=yaw*native_guest::orientation::rad;
    const auto f=std::sin(r)*v[0]+std::cos(r)*v[2],s=std::cos(r)*v[0]-std::sin(r)*v[2];
    const auto dir=std::abs(s)>std::abs(f)?(s<0?Direction::left:Direction::right):(f<0?Direction::backward:Direction::forward);
    // Low stock crouch box cannot truthfully show an accelerated run.
    return Pose{crouch,accelerated&&box!=guest_motion::Box::crouch_walk?Gait::run:Gait::walk,dir};
}
inline std::array<std::string,3> cycles(const Pose& p){
    const std::string base=p.crouch?"cr":"norm";std::string legs=base;
    if(p.gait==Gait::air)legs+="_jump_idle"; // actual airborne loop; no invented jump/death event
    else if(p.gait==Gait::idle)legs+="_idle_0";
    else {
        const auto* suffix=p.direction==Direction::backward?"back":p.direction==Direction::left?"ls":p.direction==Direction::right?"rs":"fwd";
        legs+=(p.gait==Gait::run?"_run_":"_walk_");legs+=suffix;legs+="_0";
    }
    return {std::move(legs),base+"_torso_0_aim_0","head_idle_0"};
}
// Local render handoff only. Reuse the checked bone-transform format, not a
// corpse stream or wire message. Source and display retain no borrowed actor
// or renderer pointer. The actual solver step/role must remain current.
struct Frame {
    std::uint64_t step{};std::string model;corpse_pose::Snapshot bones;
};
inline bool valid(const Frame& f,const companion_input::BodyPose& body){
    if(!f.step||!companion_input::valid(body)||f.model.rfind("actors\\",0)!=0||normalize_model(f.model)!=f.model||
       f.bones.model!=model_id(f.model)||f.bones.root_cm!=body.position||!corpse_pose::valid(f.bones))return false;
    const auto q=corpse_pose::rotation(f.bones.root_rotation);if(!q)return false;
    const auto angle=body.yaw*native_guest::orientation::rad*.5;
    // Root is real native yaw, including equivalent signed quaternions.
    const auto dot=std::abs(-double((*q)[1])*std::sin(angle)+double((*q)[3])*std::cos(angle)); // stock row-vector yaw quaternion convention
    return dot>.99999;
}
}
