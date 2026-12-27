#pragma once
#include "oxrmp/motion.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <optional>
namespace oxrmp {
// Local render time is mapped to source time; an arrival burst must not turn
// two evenly spaced capture times into two tiny interpolation segments.
struct MotionPoint {std::array<double,3> p{},look{0,0,1};double yaw=0;bool moving=false; Motion motion=Motion::idle; Direction direction=Direction::forward;};
inline double angular_delta(double from,double to) {
    double d=std::remainder(to-from,2*pi);
    return std::abs(std::abs(d)-pi)<1.e-7?pi:d; // deterministic direction for exactly opposite headings
}
inline MotionPoint interpolate(const MotionPoint& a,const MotionPoint& b,double t) {
    // The destination gait describes the displacement into that capture.
    // At an exact capture boundary keep that frame's own state.
    const auto& gait=t<=0.?a:b;
    MotionPoint r;r.moving=gait.moving;r.motion=gait.motion;r.direction=gait.direction;
    for(unsigned i=0;i<3;++i)r.p[i]=a.p[i]+(b.p[i]-a.p[i])*t;
    r.yaw=std::remainder(a.yaw+angular_delta(a.yaw,b.yaw)*t,2*pi);
    const auto pitch=[](const auto& d){return std::atan2(d[1],std::hypot(d[0],d[2]));};
    auto h1=std::atan2(a.look[0],a.look[2]),h2=std::atan2(b.look[0],b.look[2]);
    if(std::hypot(a.look[0],a.look[2])<1.e-7)h1=h2;
    if(std::hypot(b.look[0],b.look[2])<1.e-7)h2=h1;
    const auto h=h1+angular_delta(h1,h2)*t,v=pitch(a.look)+(pitch(b.look)-pitch(a.look))*t;
    r.look={std::cos(v)*std::sin(h),std::sin(v),std::cos(v)*std::cos(h)};return r;
}
class MotionStream {
    struct Frame{MotionPoint pt;double time;};
    std::deque<Frame> frames_;
    std::uint32_t seq_=0,stamp_=0;
    double arrival_=0,offset_=0;
    static constexpr double max_render_delay=.165;
    double delay_=.100,goal_=.100,cadence_=.050,jitter_=0.;
public:
    void clear(){frames_.clear();seq_=stamp_=0;arrival_=offset_=0;delay_=goal_=.100;cadence_=.050;jitter_=0;}
    double age(double now)const{return now-arrival_;}
    // Buffer capture spacing plus observed *variation*, not total RTT; a stable
    // 200ms round trip does not need another 200ms of artificial delay.
    // Slew both ways so rendering time cannot run backwards after a late burst.
    double render_delay(double now)const {
        const double age=std::clamp(now-arrival_,0.,.5);
        return delay_+std::clamp(goal_-delay_,-.060*age,.30*age);
    }
    bool push(const MotionPoint& p,std::uint32_t seq,std::uint32_t ms,double now) {
        if(!seq || !std::isfinite(now) || (!frames_.empty()&&(seq<=seq_ || now<arrival_)))return false;
        const auto dt=std::uint32_t(ms-stamp_); // wrap defined by unsigned arithmetic
        const bool stale=frames_.empty() || now-arrival_>1.0;
        if(!stale && dt>=0x80000000u)return false;
        double time=stale?now:frames_.back().time+double(dt)*.001;
        double d2=0;if(!frames_.empty())for(unsigned i=0;i<3;++i){const auto d=p.p[i]-frames_.back().pt.p[i];d2+=d*d;}
        if(stale || d2>625. || dt>1000 || std::abs(now-time-offset_)>.75) {
            frames_.clear();time=now;offset_=0;
            cadence_=.050;jitter_=0;delay_=goal_=.100;
        } else {
            // Track the fast path (least transit delay); a late sample does not
            // shift the whole render clock. Slew slowly to allow oscillator drift.
            const double error=now-(time+offset_);
            // The first pose on late join can be a cached pose. If the next
            // captures appear more than a full buffer in the local future,
            // the clock anchor was late, not the player. A sample we already
            // received cannot be in transit: move the anchor forward in
            // playout time, retaining both samples, rather than spending
            // many 20 Hz ticks replaying that old backlog.
            if(error < -max_render_delay) offset_=now-time;
            else offset_+=std::clamp(error,-.015,(now-arrival_)*.001);
            delay_=render_delay(now);
            const auto gap=seq-seq_;
            if(gap&&dt){
                const double elapsed=double(dt)*.001;
                cadence_+=.12*(std::clamp(elapsed/gap,.025,.10)-cadence_);
                jitter_+=.12*(std::clamp(std::abs(now-arrival_-elapsed),0.,.20)-jitter_);
                // Warm up on four actual frames before leaving the conservative starting buffer.
                if(frames_.size()>=3)goal_=std::clamp(.009+cadence_+2.7*jitter_,.055,max_render_delay);
            }
        }
        if(!frames_.empty() && time<=frames_.back().time)frames_.pop_back();
        if(frames_.size()==16)frames_.pop_front();
        frames_.push_back({p,time});seq_=seq;stamp_=ms;arrival_=now;return true;
    }
    std::optional<MotionPoint> sample(double now,double delay)const {
        if(frames_.empty() || !std::isfinite(now) || now<arrival_ || age(now)>2.)return {};
        const auto emit=now-offset_-delay;
        if(emit<=frames_.front().time)return interpolate(frames_.front().pt,frames_.front().pt,0.);
        for(std::size_t n=1;n<frames_.size();++n)if(emit<frames_[n].time){
            const auto& a=frames_[n-1];const auto& b=frames_[n];
            return interpolate(a.pt,b.pt,(emit-a.time)/(b.time-a.time));
        }
        return interpolate(frames_.back().pt,frames_.back().pt,0.);
    }
};
}
