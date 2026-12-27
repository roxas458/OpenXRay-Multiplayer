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
// ON living images, native/legacy death clips and settled corpse poses carry
// independent frame sequences, but the same canonical host incarnation IDs.
// Their visual lifetimes must share one order even when packets arrive late.
// Forgetting an absent/expired row would allow a dead/recycled NPC to reappear.
enum class LifePhase : std::uint8_t { living=1,dying,corpse,retired };
class LifeFence final {
    struct Slot {std::uint64_t id{};LifePhase phase=LifePhase::living;};
    std::array<Slot,max_campaign_agents> slots_{};
public:
    bool observe(std::uint64_t id,LifePhase phase)noexcept{
        if(!id||phase<LifePhase::living||phase>LifePhase::retired)return false;
        auto& slot=slots_[campaign_agent_slot(id)];
        if(id<slot.id||(id==slot.id&&phase<slot.phase))return false;
        slot={id,phase};return true;
    }
    bool permits(std::uint64_t id,LifePhase phase)const noexcept{
        if(!id||phase<LifePhase::living||phase>LifePhase::retired)return false;
        const auto& slot=slots_[campaign_agent_slot(id)];
        return slot.id==id&&slot.phase==phase;
    }
    bool visible(std::uint64_t id,LifePhase phase,bool roster_required,std::optional<AgentLife> canonical)const noexcept{
        if(!permits(id,phase)||phase==LifePhase::retired)return false;
        if(!roster_required)return true;
        // Exact full host census must corroborate each presentation. A
        // missing/expired/incomplete roster is not proof of death or birth.
        if(phase==LifePhase::living)return canonical==AgentLife::alive;
        return canonical==AgentLife::dead;
    }
};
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
inline bool finite_pose(const Pose& p){
    return std::isfinite(p.yaw)&&std::isfinite(p.pitch)&&std::abs(p.yaw)<=tau&&std::abs(p.pitch)<=tau&&
        std::all_of(p.metres.begin(),p.metres.end(),[](float v){return std::isfinite(v)&&std::abs(v)<=1000000.f;});
}
// The signed 180-degree representations are equivalent. Choose one
// deterministic interpolation direction rather than flipping with sign.
inline float angular_delta(float from,float to){
    const auto d=std::remainder(to-from,tau);
    return std::abs(std::abs(d)-tau*.5f)<1.e-6f?tau*.5f:d;
}
inline bool same_pose(const Pose& a,const Pose& b){return a.metres==b.metres&&a.yaw==b.yaw&&a.pitch==b.pitch;}
// Interpolate actual sampled poses only, never extrapolate authoritative NPCs.
// A large jump snaps; wraparound turns take the shortest arc. Packet receipt
// order and the original render segment have independent clocks: an unchanged
// newer heartbeat cannot interrupt a still-moving visual segment.
class Track {
    Pose from_{},to_{};Clock::time_point at_{},received_{};
    std::uint32_t sequence_{};float blend_=.1f,cadence_=.1f,dx_{},dz_{};bool moving_{},cadence_known_{};
    float fraction(Clock::time_point now)const {
        return std::clamp(std::chrono::duration<float>(now-at_).count()/blend_,0.f,1.f);
    }
public:
    bool accept(std::uint32_t seq,const Pose& next,Clock::time_point now,float max_jump=6.f){
        if(!seq||seq<=sequence_||(sequence_&&now<received_)||!finite_pose(next)||!std::isfinite(max_jump)||max_jump<=0.f)return false;
        const bool current=sequence_&&now-received_<std::chrono::milliseconds(650)&&distance_sq(to_,next)<=max_jump*max_jump;
        if(current&&same_pose(to_,next)){
            // Actual unchanged row: retain from/to, gait, original at/blend.
            // Never fabricate a retransmission or extend network visibility.
            received_=now;sequence_=seq;return true;
        }
        const auto prev=sequence_?sample(now):next;
        const bool continuous=current&&distance_sq(prev,next)<=max_jump*max_jump;
        if(continuous){
            // Arrival bursts and coalesced/lost images must not collapse a
            // normally spaced visual trajectory into a tiny, fast segment.
            // Only plausible spacing per newer observed sequence tunes it.
            const auto spacing=std::chrono::duration<float>(now-received_).count()/float(seq-sequence_);
            if(spacing>=.04f&&spacing<=.32f){
                const auto bounded=std::clamp(spacing,.06f,.32f);
                cadence_=cadence_known_?cadence_+.20f*(bounded-cadence_):bounded;cadence_known_=true;
            }
        }else{cadence_=.1f;cadence_known_=false;}
        from_=continuous?prev:next;
        // Gait belongs to this actual interpolated segment, not to the
        // previous target's velocity or a newer idle hint. A turn at the
        // same target can still be settling the prior real displacement.
        dx_=next.metres[0]-from_.metres[0];dz_=next.metres[2]-from_.metres[2];
        moving_=continuous&&dx_*dx_+dz_*dz_>.0025f;
        blend_=cadence_;to_=next;at_=now;received_=now;sequence_=seq;return true;
    }
    Pose sample(Clock::time_point now)const {
        const auto t=fraction(now);Pose p{};
        for(unsigned i=0;i<3;++i)p.metres[i]=from_.metres[i]+t*(to_.metres[i]-from_.metres[i]);
        p.yaw=std::remainder(from_.yaw+t*angular_delta(from_.yaw,to_.yaw),tau);p.pitch=from_.pitch+t*(to_.pitch-from_.pitch);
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
