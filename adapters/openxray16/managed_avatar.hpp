#pragma once
#include "native_guest_motion.hpp"
#include "native_guest_orientation.hpp"
#include "oxrmp/appearance.hpp"
#include "oxrmp/corpse_pose.hpp"
#include <string>

namespace oxrmp::managed_avatar {
// Presentation derives exclusively from the *completed* native physics
// sample. No client motion label or animation name enters this selection.
enum class Gait : std::uint8_t {idle,walk,run,air,sprint};
struct Pose {
    bool crouch{};Gait gait=Gait::idle;Direction direction=Direction::forward;
    bool operator==(const Pose& p)const{return crouch==p.crouch&&gait==p.gait&&direction==p.direction;}
};
inline std::optional<Pose> solved(guest_motion::Box box,std::int16_t yaw,const std::array<float,3>& v,
    bool grounded,bool wall,bool moving,bool accelerated,bool sprinting=false){
    if(!guest_motion::valid(box)||yaw< -18000||yaw>18000||(grounded&&wall)||
       !std::all_of(v.begin(),v.end(),[](float f){return std::isfinite(f)&&std::abs(f)<=1000.f;}))return {};
    const auto speed=std::hypot(v[0],v[2]);if(moving!=(speed>=.2f))return {};
    const bool crouch=box!=guest_motion::Box::standing;
    if(!grounded&&!wall)return Pose{crouch,Gait::air,Direction::forward};
    if(!moving)return Pose{crouch,Gait::idle,Direction::forward};
    const auto r=yaw*native_guest::orientation::rad;
    const auto f=std::sin(r)*v[0]+std::cos(r)*v[2],s=std::cos(r)*v[0]-std::sin(r)*v[2];
    const auto direction=std::abs(s)>std::abs(f)?(s<0?Direction::left:Direction::right):(f<0?Direction::backward:Direction::forward);
    if(sprinting&&grounded&&!crouch&&accelerated&&direction==Direction::forward)return Pose{false,Gait::sprint,direction};
    // Low stock crouch box cannot truthfully show an accelerated run.
    return Pose{crouch,accelerated&&box!=guest_motion::Box::crouch_walk?Gait::run:Gait::walk,direction};
}
inline std::array<std::string,3> cycles(const Pose& p){
    const std::string base=p.crouch?"cr":"norm";std::string legs=base;
    if(p.gait==Gait::sprint)legs="norm_escape_00";
    else if(p.gait==Gait::air)legs+="_jump_idle"; // actual airborne loop; no invented jump/death event
    else if(p.gait==Gait::idle)legs+="_idle_0";
    else {
        const auto* suffix=p.direction==Direction::backward?"back":p.direction==Direction::left?"ls":p.direction==Direction::right?"rs":"fwd";
        legs+=(p.gait==Gait::run?"_run_":"_walk_");legs+=suffix;legs+="_0";
    }
    return {std::move(legs),base+"_torso_0_aim_0","head_idle_0"};
}
// Local-only landing cue. A genuine same-step floor impact came from the
// existing destructive stock contact read (not requested input or an HP
// delta). ContactWas + current real support and an observed fall are also
// required; an isolated wall strike or sleeping cached floor is not landing.
enum class LandingKind:std::uint8_t {light,hard};
struct LandingContact {std::uint64_t step{};float speed{};LandingKind kind{};};
struct LandingCue {std::uint64_t step{};guest_motion::Box box{};LandingKind kind{};};
inline bool valid(LandingKind kind)noexcept{return kind==LandingKind::light||kind==LandingKind::hard;}
inline std::string landing_name(const LandingCue& cue){
    if(!cue.step||!guest_motion::valid(cue.box)||!valid(cue.kind))return {};
    return std::string(cue.box==guest_motion::Box::standing?"norm":"cr")+(cue.kind==LandingKind::hard?"_jump_end_1":"_jump_end");
}
class LandingTrack final {
    std::uint64_t step_{};double elapsed_{},expires_{};
    std::optional<double> airborne_since_;
    std::optional<LandingCue> cue_;
public:
    std::optional<LandingCue> observe(std::uint64_t step,double elapsed,guest_motion::Box box,bool grounded,bool wall,bool support,
        bool regained,const std::optional<LandingContact>& contact,float fall_seconds)noexcept{
        if(!step||step<=step_||!std::isfinite(elapsed)||elapsed<=elapsed_||!guest_motion::valid(box)||(grounded&&wall)||
           !std::isfinite(fall_seconds)||fall_seconds<=0.f)return {};
        if(!grounded){
            cue_.reset();
            if(wall)airborne_since_.reset();
            else if(!airborne_since_)airborne_since_=elapsed;
        }else{
            if(airborne_since_){
                // Match the stock fall threshold and its two configured
                // presentation windows. Native solver time, no frame timer.
                if(elapsed-*airborne_since_>=double(fall_seconds)&&support&&regained&&contact&&contact->step==step&&
                   valid(contact->kind)&&std::isfinite(contact->speed)&&contact->speed>4.f){
                    cue_=LandingCue{step,box,contact->kind};expires_=elapsed+(contact->kind==LandingKind::hard?.3:.1);
                }
                airborne_since_.reset();
            }
            if(cue_&&(cue_->box!=box||elapsed>=expires_))cue_.reset();
        }
        step_=step;elapsed_=elapsed;return cue_;
    }
};
// Local render handoff only. Reuse the checked bone-transform format, not a
// corpse stream or wire message. Source and display retain no borrowed actor
// or renderer pointer. The actual solver step/role must remain current.
// Exact local equipped item identity stamped with these actual solver
// bones. Never serialized as a weapon identifier or a client request.
struct Held {
    std::uint16_t native_item{};std::uint64_t section{},model{};std::uint8_t addons{};
    bool operator==(const Held& h)const{return std::tie(native_item,section,model,addons)==std::tie(h.native_item,h.section,h.model,h.addons);}
};
inline bool valid(Held h){return h.native_item&&h.native_item!=UINT16_MAX&&h.section&&h.model&&h.addons<=7;}
struct Frame {
    std::uint64_t step{};std::string model;corpse_pose::Snapshot bones;std::optional<Held> held{};
};
inline bool matches_held(const Frame& f,std::uint16_t native_item,std::uint64_t section,std::uint64_t model,std::uint8_t addons){
    return f.held?valid(*f.held)&&*f.held==Held{native_item,section,model,addons}:!native_item&&!section&&!model&&!addons;
}
inline bool valid(const Frame& f,const companion_input::BodyPose& body){
    if(!f.step||!companion_input::valid(body)||f.model.rfind("actors\\",0)!=0||normalize_model(f.model)!=f.model||
       f.bones.model!=model_id(f.model)||f.bones.root_cm!=body.position||!corpse_pose::valid(f.bones)||
       (f.held&&(!valid(*f.held)||f.held->native_item==f.bones.id)))return false;
    const auto q=corpse_pose::rotation(f.bones.root_rotation);if(!q)return false;
    const auto angle=body.yaw*native_guest::orientation::rad*.5;
    // Root is real native yaw, including equivalent signed quaternions.
    const auto dot=std::abs(-double((*q)[1])*std::sin(angle)+double((*q)[3])*std::cos(angle)); // stock row-vector yaw quaternion convention
    return dot>.99999;
}
}
