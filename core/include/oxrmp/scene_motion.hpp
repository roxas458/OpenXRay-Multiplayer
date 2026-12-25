#pragma once
#include "oxrmp/npc_scene.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>

namespace oxrmp::npc_scene {
using Clock=std::chrono::steady_clock;
constexpr float radians_per_cdeg=.0001745329252f, tau=6.28318530718f;
struct Pose {std::array<float,3> metres{};float yaw{},pitch{};};
inline Pose pose(const Row& r){return {{r.cm[0]*.01f,r.cm[1]*.01f,r.cm[2]*.01f},r.yaw*radians_per_cdeg,0};}
inline Pose pose(const Camera& c){return {{c.cm[0]*.01f,c.cm[1]*.01f,c.cm[2]*.01f},c.yaw*radians_per_cdeg,c.pitch*radians_per_cdeg};}
inline Pose pose(const HostActor& h){return {{h.cm[0]*.01f,h.cm[1]*.01f,h.cm[2]*.01f},h.yaw*radians_per_cdeg,0};}
// Avoid projecting a first-person observer's own camera inside the host
// body. A separate guest standing nearby still sees the teammate.
inline bool host_body_visible(const Pose& foot,const std::array<float,3>& eye){
    const float x=foot.metres[0]-eye[0],z=foot.metres[2]-eye[2],y=eye[1]-foot.metres[1];
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z))return false;
    const auto horizontal=x*x+z*z;
    return horizontal+y*y<=22500.f&&!(horizontal<=.4225f&&y>=-.4f&&y<=2.4f);
}
inline float distance_sq(const Pose& a,const Pose& b){
    float out=0;for(unsigned i=0;i<3;++i){const float d=a.metres[i]-b.metres[i];out+=d*d;}return out;
}
// Interpolate actual sampled poses only, never extrapolate authoritative NPCs.
// A large jump snaps; wraparound turns take the shortest arc. When there is no
// new sample (paused actor), the visual animation settles to idle by itself.
class Track {
    Pose from_{},to_{};Clock::time_point at_{};
    std::uint32_t sequence_{};float blend_=.1f,dx_{},dz_{};bool moving_{};
    float fraction(Clock::time_point now)const {
        return std::clamp(std::chrono::duration<float>(now-at_).count()/blend_,0.f,1.f);
    }
public:
    bool accept(std::uint32_t seq,const Pose& next,Clock::time_point now,float max_jump=6.f){
        if(!seq||seq<=sequence_||(sequence_&&now<at_))return false;
        const bool continuous=sequence_&&now-at_<std::chrono::milliseconds(650)&&distance_sq(to_,next)<=max_jump*max_jump;
        const auto prev=sequence_?sample(now):next;
        dx_=next.metres[0]-to_.metres[0];dz_=next.metres[2]-to_.metres[2];
        from_=continuous?prev:next;moving_=continuous&&dx_*dx_+dz_*dz_>.0025f;
        blend_=sequence_?std::clamp(std::chrono::duration<float>(now-at_).count(),.06f,.32f):.1f;
        to_=next;at_=now;sequence_=seq;return true;
    }
    Pose sample(Clock::time_point now)const {
        const auto t=fraction(now);Pose p{};
        for(unsigned i=0;i<3;++i)p.metres[i]=from_.metres[i]+t*(to_.metres[i]-from_.metres[i]);
        p.yaw=from_.yaw+t*std::remainder(to_.yaw-from_.yaw,tau);p.pitch=from_.pitch+t*(to_.pitch-from_.pitch);
        return p;
    }
    bool moving(Clock::time_point now)const{return moving_&&fraction(now)<1;}
    Direction direction(Clock::time_point now)const{
        if(!moving(now))return Direction::forward;
        const auto yaw=sample(now).yaw,s=std::sin(yaw),c=std::cos(yaw);
        const auto forward=dx_*s+dz_*c,right=dx_*c-dz_*s;
        if(std::abs(forward)>=std::abs(right))return forward<0?Direction::backward:Direction::forward;
        return right<0?Direction::left:Direction::right;
    }
    std::uint32_t sequence()const{return sequence_;}
};
}
