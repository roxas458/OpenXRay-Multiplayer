#pragma once
#include "oxrmp/observer_scene.hpp"
#include "oxrmp/scene_motion.hpp"
#include <array>
#include <chrono>
#include <optional>

namespace oxrmp::observer_scene::presentation {
using Clock=std::chrono::steady_clock;
using Pose=npc_scene::Pose;
struct Sample {Pose pose;bool moving{};Direction direction=Direction::forward;};
// One local, display-only track for each actual companion visual serial.
// ON4 sends changed rows no faster than 80 ms; authenticated OG uses its
// own 100 ms period and signed aggregate age. Independent packets can
// arrive in bursts after a slow link or missing frame. Keep the current real
// interpolation leg instead of restarting it at every burst. Pace only the
// bounded future legs; no authoritative body, input, or extrapolation here.
class Track final {
    struct Point {Pose pose;bool moving{};Direction direction=Direction::forward;};
    struct Leg {Point from,to;Clock::time_point begin,end;};
    static constexpr std::size_t max_legs=4;
    static constexpr auto max_playout=std::chrono::milliseconds(320);
    static constexpr auto max_leg=std::chrono::milliseconds(220);
    static constexpr auto minimum_leg=legacy_presentation_period;
    static constexpr auto source_ttl=std::chrono::milliseconds(750);
    std::array<Leg,max_legs> legs_{};
    std::size_t count_{};
    Point settled_{},latest_{};
    Row latest_row_{};
    std::uint32_t sequence_{};
    Clock::time_point received_{},render_at_{},settled_at_{}; // actual completed interpolation leg, never a new receipt
    float cadence_=.080f;
    std::uint16_t source_age_ms_{};std::chrono::milliseconds nominal_{};
    static std::optional<Point> point(const Row& row)noexcept{
        if(!row.visual||!row.model||row.direction>Direction::right||
           !companion_input::valid(companion_input::BodyPose{row.cm,row.yaw,1000}))return {};
        // Equivalent signed 180-degree encodings cannot queue a dummy
        // turn or delay another real source leg.
        const auto yaw=(row.yaw==18000||row.yaw==-18000)?npc_scene::tau*.5f:row.yaw*npc_scene::radians_per_cdeg;
        Point p{{{row.cm[0]*.01f,row.cm[1]*.01f,row.cm[2]*.01f},yaw,0.f},row.moving,row.direction};
        return npc_scene::finite_pose(p.pose)?std::optional<Point>(p):std::nullopt;
    }
    void drain(Clock::time_point now)noexcept{
        while(count_&&now>=legs_[0].end){
            settled_=legs_[0].to;settled_at_=legs_[0].end;
            for(std::size_t i=1;i<count_;++i)legs_[i-1]=legs_[i];
            --count_;
        }
    }
    static Sample sample_leg(const Leg& leg,Clock::time_point now)noexcept{
        const auto duration=std::chrono::duration<float>(leg.end-leg.begin).count();
        const auto t=std::clamp(std::chrono::duration<float>(now-leg.begin).count()/duration,0.f,1.f);
        const auto& from=leg.from;const auto& to=leg.to;
        Pose p{};
        for(unsigned n=0;n<3;++n)p.metres[n]=from.pose.metres[n]+(to.pose.metres[n]-from.pose.metres[n])*t;
        p.yaw=std::remainder(from.pose.yaw+npc_scene::angular_delta(from.pose.yaw,to.pose.yaw)*t,npc_scene::tau);
        p.pitch=from.pose.pitch+(to.pose.pitch-from.pose.pitch)*t;
        const float dx=to.pose.metres[0]-from.pose.metres[0],dz=to.pose.metres[2]-from.pose.metres[2];
        // Real source gait is bound to the leg's observed endpoints, not a
        // sign guessed from the changing interpolated yaw. Keep a last walk
        // cue while settling into an actual idle endpoint. Sub-centimetre
        // or pure rotation is not a walk; a passive slide stays idle.
        const bool moving=t<1.f&&dx*dx+dz*dz>.000025f&&(from.moving||to.moving);
        return {p,moving,moving?(to.moving?to.direction:from.direction):Direction::forward};
    }
    void commit(const Row& row,const Point& p,std::uint32_t seq,Clock::time_point received,Clock::time_point now,
                std::uint16_t source_age_ms,std::chrono::milliseconds nominal)noexcept{
        latest_=p;latest_row_=row;sequence_=seq;received_=received;render_at_=now;source_age_ms_=source_age_ms;nominal_=nominal;
    }
public:
    void clear()noexcept{*this={};}
    std::uint32_t sequence()const noexcept{return sequence_;}
    std::optional<Sample> sample(Clock::time_point now)const noexcept{
        if(!sequence_||now<received_||now-received_+std::chrono::milliseconds(source_age_ms_)>=source_ttl)return {};
        for(std::size_t i=0;i<count_;++i)if(now<legs_[i].end)return sample_leg(legs_[i],now);
        if(count_)return Sample{legs_[count_-1].to.pose,false,Direction::forward};
        return Sample{settled_.pose,false,Direction::forward};
    }
    bool accept(std::uint32_t seq,const Row& row,Clock::time_point received,Clock::time_point now,
                std::uint16_t source_age_ms=0,std::chrono::milliseconds nominal=legacy_presentation_period)noexcept{
        const auto next=point(row);
        if(!seq||!next||received==Clock::time_point{}||now<received||
           now-received+std::chrono::milliseconds(source_age_ms)>=source_ttl||nominal<minimum_leg||nominal>std::chrono::milliseconds(180)||
           (sequence_&&(seq<sequence_||received<received_||now<render_at_||row.visual!=latest_row_.visual||row.model!=latest_row_.model||nominal!=nominal_)))return false;
        // The render loop repeatedly reads the same immutable transport
        // image. Its receipt time and actual contents cannot change, and an
        // old repeat never creates an extra keyframe or a newer deadline.
        if(seq==sequence_)return latest_row_==row&&received==received_&&source_age_ms==source_age_ms_;
        const auto shown=sample(now);
        const bool continuous=sequence_&&shown&&received-received_<std::chrono::milliseconds(650)&&
            now-received+std::chrono::milliseconds(source_age_ms)<max_playout&&
            npc_scene::distance_sq(latest_.pose,next->pose)<=36.f&&npc_scene::distance_sq(shown->pose,next->pose)<=36.f;
        if(!continuous){
            // Old but still valid signed sample snaps the exact endpoint;
            // do not append another full playout delay to its source age.
            count_=0;settled_=*next;settled_at_={};cadence_=std::chrono::duration<float>(nominal).count();
            commit(row,*next,seq,received,now,source_age_ms,nominal);return true;
        }
        drain(now);
        const auto gap=seq-sequence_;
        // A genuine unchanged newer image can advance receipt order and
        // source gait, never interrupt/extend a currently playing leg.
        if(npc_scene::same_pose(latest_.pose,next->pose)){
            if(!count_)settled_=*next;
            commit(row,*next,seq,received,now,source_age_ms,nominal);return true;
        }
        const auto spacing=std::chrono::duration<float>(received-received_).count()/float(gap);
        // Ignore an arrival burst as a source timing signal; allow a stable
        // slow capture cadence without interpreting unchanged 250ms heartbeats
        // or unrelated peer membership churn as an actual moving source rate.
        const auto min_seconds=std::chrono::duration<float>(nominal_).count();
        if(latest_.moving&&next->moving&&spacing>=.04f&&spacing<=.25f)
            cadence_+=.15f*(std::clamp(spacing,min_seconds,.180f)-cadence_);
        const auto planned=std::chrono::duration_cast<Clock::duration>(std::chrono::duration<float>(
            std::clamp(cadence_*float(std::min<std::uint32_t>(gap,3)),min_seconds,.220f)));
        const auto horizon=now+max_playout;
        auto begin=count_?legs_[count_-1].end:now;
        const auto floor=std::chrono::duration_cast<Clock::duration>(nominal_);
        auto duration=(std::max)(planned,floor);
        // Signed OG normally starts another 100ms leg just as the earlier
        // one ends. After loss the displayed track may already have held
        // the settled endpoint for some of the missing time. Credit only
        // that spent idle interval against the NEXT new leg, not a queued
        // or already visible leg. Otherwise one lost packet persistently
        // adds another nominal interval to every subsequent position.
        // Never credit a mere first/snap pose or the renderer's own stall.
        if(gap>1&&!count_&&nominal_>minimum_leg&&settled_at_!=Clock::time_point{}){
            const auto idle_since=(std::max)(settled_at_,received_);
            if(received>idle_since)duration=(std::max)(floor,duration-(received-idle_since));
        }
        if(count_==max_legs||begin+duration>horizon){
            // Preserve the currently active leg and its real destination.
            // Coalesce only unplayed intermediate poses when queued jitter
            // would exceed the render horizon. Never accelerate/rewind an
            // already visible segment or pretend those poses were received.
            const auto prior_tail=begin;
            if(count_>1)count_=1;
            begin=count_?legs_[count_-1].end:now;
            duration=std::min({std::chrono::duration_cast<Clock::duration>(max_leg),horizon-begin,
                               std::max(duration,prior_tail+duration-begin)});
        }
        Point from=count_?legs_[count_-1].to:settled_;
        // An unchanged heartbeat may have delivered the current actual
        // gait after that endpoint was queued. Use its exact new source
        // fact for this next leg without changing already visible motion.
        if(npc_scene::same_pose(from.pose,latest_.pose))from=latest_;
        if(!npc_scene::same_pose(from.pose,next->pose)){
            if(count_>=max_legs||duration<=Clock::duration::zero()||npc_scene::distance_sq(from.pose,next->pose)>36.f){
                // No safe bounded interpolation through a discontinuity.
                count_=0;settled_=*next;settled_at_={};
            }else legs_[count_++]={from,*next,begin,begin+duration};
        }else if(!count_)settled_=*next;
        commit(row,*next,seq,received,now,source_age_ms,nominal);return true;
    }
};
}
