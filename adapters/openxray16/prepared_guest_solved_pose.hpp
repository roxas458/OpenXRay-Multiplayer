#pragma once
#include "oxrmp/native_solved_body.hpp"
#include "prepared_guest_body_config.hpp"
#include "prepared_guest_pose.hpp"
#include "prepared_guest_solved_sweep.hpp"

namespace oxrmp::guest_actor::solved_pose {
using Point=guest_actor::sweep::Point;
using Transition=pose::Transition;
inline Point size(const body_config::Config& c,unsigned stance){
    if(stance>=c.boxes.size())return {};
    const auto& b=c.boxes[stance];return {b.maximum[0]-b.minimum[0],b.maximum[1]-b.minimum[1],b.maximum[2]-b.minimum[2]};
}
inline bool matches(const native_guest_actor::View& next,const native_solved_body::Frame& f,const body_config::Config& c){
    namespace ns=native_solved_body;namespace ng=native_guest_actor;
    if(!ng::valid(next)||!ns::valid(f)||f.op!=ns::Op::snapshot||f.scope.actor_sequence!=next.sequence||
       !(f.scope.identity==ng::game_identity(next))||!(f.scope.token==next.offer)||f.scope.world!=next.world||f.scope.grant!=next.grant||
       !(f.sample->body==next.body)||f.sample->pitch!=next.pitch)return false;
    const auto local=size(c,unsigned(f.sample->stance));const auto e=envelope(local);if(!e)return false;
    // Never use a remotely supplied arbitrary shape: local exact installed
    // stock box is the sole source of native capsule dimensions.
    return guest_actor::sweep::distance(local,f.sample->dimensions)<=.0005&&std::abs(e->radius-f.sample->wheel_radius)<=.0005f;
}
inline Transition transition(const native_guest_actor::View& prior,const std::optional<native_solved_body::Frame>& old,
    const native_guest_actor::View& next,const native_solved_body::Frame& f,const body_config::Config& cfg){
    namespace ns=native_solved_body;namespace nr=native_guest_role;namespace ng=native_guest_actor;
    if(!matches(next,f,cfg)||!ng::valid(prior)||!ng::same_identity(prior,next)||prior.grant!=next.grant||next.sequence<prior.sequence)return Transition::reject;
    if(!old)return pose::advance(prior,next)?Transition::advance:Transition::reject;
    if(!matches(prior,*old,cfg)||!nr::follows(old->scope,f.scope)||old->solved.role!=f.solved.role)return Transition::reject;
    if(old->sequence==f.sequence)return old->solved==f.solved&&old->scope.actor_sequence==f.scope.actor_sequence&&
        old->scope.game_sequence==f.scope.game_sequence&&*old->sample==*f.sample?Transition::repeat:Transition::reject;
    if(f.sequence<old->sequence||f.solved.step<=old->solved.step||f.sample->body_step<old->sample->body_step)return Transition::reject;
    if(!ns::follows_path(*old->sample,*f.sample))return Transition::reject;
    const auto dt=f.sample->elapsed_seconds-old->sample->elapsed_seconds;
    if(!std::isfinite(dt)||dt<=0.||dt>1.)return Transition::reject;
    const Point zero{};const double speed=std::max(guest_actor::sweep::distance(old->sample->velocity,zero),guest_actor::sweep::distance(f.sample->velocity,zero));
    double d2=0.;for(unsigned n=0;n<3;++n){const double d=double(next.body.position[n])-prior.body.position[n];d2+=d*d*.0001;}
    // Bounded measured elapsed + velocity envelope, not an extrapolation.
    // 20m/s² allows acceleration/gravity between actual sampled steps;
    // centimeter quantization slack is 5cm. Always require real CDB sweep.
    const double limit=std::min(20.,old->sample->path_distance?200.*dt+.05:speed*dt+10.*dt*dt+.05);
    return d2<=limit*limit?Transition::advance:Transition::reject;
}
}
