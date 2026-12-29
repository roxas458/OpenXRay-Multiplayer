#pragma once
#include "oxrmp/scene_motion.hpp"
#include <array>
#include <chrono>
#include <optional>
#include <type_traits>

namespace oxrmp::npc_scene::presentation {
struct Sample {Pose pose;bool moving{};Direction direction=Direction::forward;};
inline constexpr auto legacy_living_period=std::chrono::milliseconds(120);
inline constexpr auto signed_living_period=std::chrono::milliseconds(200);
// One visual-only track per exact canonical living NPC incarnation/model
// or the separate singleton native host model.
// ON is a complete paged image with a real first-receipt clock; its source
// captures are at least 120 ms apart during continuous movement, and a
// recipient normally starts each new cursor 180 ms apart. The signed
// cross-computer OY image has its own 200 ms publisher cadence and native
// source age; do not time it as the old ON pages. Page completion, packet
// bursts and unchanged heartbeats are not new trajectory time.
template<class Source>class BasicTrack final {
    static constexpr bool host_body=std::is_same_v<Source,HostActor>;
    static_assert(host_body||std::is_same_v<Source,Row>,"Only real host or canonical NPC presentation bodies");
    struct Leg{Pose from,to;Clock::time_point begin,end;};
    static constexpr std::size_t max_legs=3;
    static constexpr auto max_playout=std::chrono::milliseconds(380);
    static constexpr auto max_leg=std::chrono::milliseconds(260);
    static constexpr auto minimum_leg=host_body?host_preview_period:legacy_living_period;
    static constexpr auto source_ttl=host_body?std::chrono::milliseconds(750):std::chrono::milliseconds(1400);
    std::array<Leg,max_legs> legs_{};std::size_t count_{};
    Pose settled_{},latest_{};Source latest_row_{};
    std::uint32_t sequence_{};Clock::time_point received_{},render_at_{};
    float cadence_=.120f;
    std::chrono::milliseconds nominal_{},source_age_{};
    static bool valid_source(const Source& row)noexcept{
        if constexpr(host_body)return npc_scene::valid_host(row);
        else return npc_scene::valid(row);
    }
    static bool same_source(const Source& a,const Source& b)noexcept{
        if constexpr(host_body)return a.model==b.model;
        else return a.id==b.id&&a.model==b.model;
    }
    static Pose canonical(const Source& row)noexcept{
        auto p=npc_scene::pose(row);
        if(row.yaw==18000||row.yaw==-18000)p.yaw=tau*.5f;
        return p;
    }
    void drain(Clock::time_point now)noexcept{
        while(count_&&now>=legs_[0].end){settled_=legs_[0].to;
            for(std::size_t n=1;n<count_;++n)legs_[n-1]=legs_[n];--count_;}
    }
    void commit(std::uint32_t seq,const Source& row,const Pose& next,Clock::time_point first,Clock::time_point now,
                std::chrono::milliseconds source_age)noexcept{
        sequence_=seq;latest_row_=row;latest_=next;received_=first;render_at_=now;source_age_=source_age;
    }
    static Sample sample_leg(const Leg& leg,Clock::time_point now)noexcept{
        const auto span=std::chrono::duration<float>(leg.end-leg.begin).count();
        const auto t=std::clamp(std::chrono::duration<float>(now-leg.begin).count()/span,0.f,1.f);
        Pose p{};
        for(unsigned n=0;n<3;++n)p.metres[n]=leg.from.metres[n]+(leg.to.metres[n]-leg.from.metres[n])*t;
        p.yaw=std::remainder(leg.from.yaw+angular_delta(leg.from.yaw,leg.to.yaw)*t,tau);
        p.pitch=leg.from.pitch+(leg.to.pitch-leg.from.pitch)*t;
        const float dx=leg.to.metres[0]-leg.from.metres[0],dz=leg.to.metres[2]-leg.from.metres[2];
        // ON exposes position/yaw, not a held/attack/gait command. Only the
        // actual played displacement can drive this old visual fallback;
        // exact OV10 creature/parts still take precedence in the native rig.
        const bool moving=t<1.f&&dx*dx+dz*dz>.0025f;
        if(!moving)return {p,false,Direction::forward};
        const auto s=std::sin(p.yaw),c=std::cos(p.yaw);
        const auto forward=dx*s+dz*c,right=dx*c-dz*s;
        return {p,true,std::abs(forward)>=std::abs(right)?(forward<0?Direction::backward:Direction::forward):
             (right<0?Direction::left:Direction::right)};
    }
public:
    std::optional<Sample> sample(Clock::time_point now)const noexcept{
        if(!sequence_||now<received_||now-received_+source_age_>=source_ttl)return {};
        for(std::size_t n=0;n<count_;++n)if(now<legs_[n].end)return sample_leg(legs_[n],now);
        if(count_)return Sample{legs_[count_-1].to,false,Direction::forward};
        return Sample{settled_,false,Direction::forward};
    }
    bool accept(std::uint32_t seq,const Source& row,Clock::time_point first,Clock::time_point now,
                std::chrono::milliseconds nominal=legacy_living_period,std::uint16_t source_age_ms=0)noexcept{
        const auto source_age=std::chrono::milliseconds(source_age_ms);
        const auto next=canonical(row);
        if(!seq||!valid_source(row)||!finite_pose(next)||first==Clock::time_point{}||now<first||now-first+source_age>=source_ttl||
           nominal<minimum_leg||nominal>std::chrono::milliseconds(220)||
           (!host_body&&nominal!=legacy_living_period&&nominal!=signed_living_period)||
           (!host_body&&nominal==legacy_living_period&&source_age_ms)||
           (sequence_&&(seq<sequence_||first<received_||now<render_at_||!same_source(row,latest_row_)||nominal!=nominal_)))return false;
        if(seq==sequence_)return first==received_&&latest_row_==row&&source_age_==source_age;
        const auto shown=sample(now);
        const bool continuous=sequence_&&shown&&first-received_<std::chrono::milliseconds(650)&&now-first+source_age<max_playout&&
            distance_sq(latest_,next)<=36.f&&distance_sq(shown->pose,next)<=36.f;
        // A late final fragment still owns only its original first arrival.
        // Do not play an additional interpolation backlog for already old ON
        // rows or cross a real native discontinuity; snap the exact endpoint.
        if(!continuous){count_=0;settled_=next;nominal_=nominal;cadence_=std::chrono::duration<float>(nominal).count();commit(seq,row,next,first,now,source_age);return true;}
        drain(now);
        const auto gap=seq-sequence_;
        if(same_pose(latest_,next)){
            if(!count_)settled_=next;
            commit(seq,row,next,first,now,source_age);return true;
        }
        const auto spacing=std::chrono::duration<float>(first-received_).count()/float(gap);
        // Do not learn a sub-capture cadence from a congested host burst:
        // both actual OY and legacy ON/host preview have explicit local
        // pacing floors. Source age shortens lifetime, not the interarrival
        // interval (which must never be backdated into a fabricated receipt).
        const auto min_seconds=std::chrono::duration<float>(nominal_).count();
        if(spacing>=(host_body?.04f:.06f)&&spacing<=.35f)cadence_+=.15f*(std::clamp(spacing,min_seconds,.220f)-cadence_);
        const auto planned=std::chrono::duration_cast<Clock::duration>(std::chrono::duration<float>(std::clamp(
            cadence_*float(std::min<std::uint32_t>(gap,3)),min_seconds,.260f)));
        auto duration=(std::max)(planned,std::chrono::duration_cast<Clock::duration>(nominal_));
        auto begin=count_?legs_[count_-1].end:now;
        const auto horizon=now+max_playout;
        if(count_==max_legs||begin+duration>horizon){
            // Do not touch the presently visible leg. Only a not-yet-played
            // suffix can coalesce to the latest real canonical endpoint.
            const auto prior_tail=begin;if(count_>1)count_=1;
            begin=count_?legs_[count_-1].end:now;
            duration=std::min({std::chrono::duration_cast<Clock::duration>(max_leg),horizon-begin,
                               (std::max)(duration,prior_tail+duration-begin)});
        }
        const auto from=count_?legs_[count_-1].to:settled_;
        if(!same_pose(from,next)){
            if(count_>=max_legs||duration<=Clock::duration::zero()||distance_sq(from,next)>36.f){count_=0;settled_=next;}
            else legs_[count_++]={from,next,begin,begin+duration};
        }else if(!count_)settled_=next;
        commit(seq,row,next,first,now,source_age);return true;
    }
};
using Track=BasicTrack<Row>;
using HostTrack=BasicTrack<HostActor>;
}
