#pragma once
#include "oxrmp/scene_motion.hpp"
#include <array>
#include <chrono>
#include <optional>

namespace oxrmp::npc_scene::presentation {
struct Sample {Pose pose;bool moving{};Direction direction=Direction::forward;};
// One visual-only track per exact canonical living NPC incarnation/model.
// ON is a complete paged image with a real first-receipt clock; its source
// captures are at least 120 ms apart during continuous movement, and a
// recipient normally starts each new cursor 180 ms apart. Page completion,
// packet bursts and unchanged heartbeats are not new trajectory time.
class Track final {
    struct Leg{Pose from,to;Clock::time_point begin,end;};
    static constexpr std::size_t max_legs=3;
    static constexpr auto max_playout=std::chrono::milliseconds(380);
    static constexpr auto max_leg=std::chrono::milliseconds(260);
    static constexpr auto minimum_leg=std::chrono::milliseconds(120);
    std::array<Leg,max_legs> legs_{};std::size_t count_{};
    Pose settled_{},latest_{};Row latest_row_{};
    std::uint32_t sequence_{};Clock::time_point received_{},render_at_{};
    float cadence_=.120f;
    static Pose canonical(const Row& row)noexcept{
        auto p=npc_scene::pose(row);
        if(row.yaw==18000||row.yaw==-18000)p.yaw=tau*.5f;
        return p;
    }
    void drain(Clock::time_point now)noexcept{
        while(count_&&now>=legs_[0].end){settled_=legs_[0].to;
            for(std::size_t n=1;n<count_;++n)legs_[n-1]=legs_[n];--count_;}
    }
    void commit(std::uint32_t seq,const Row& row,const Pose& next,Clock::time_point first,Clock::time_point now)noexcept{
        sequence_=seq;latest_row_=row;latest_=next;received_=first;render_at_=now;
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
        if(!sequence_||now<received_||now-received_>=std::chrono::milliseconds(1400))return {};
        for(std::size_t n=0;n<count_;++n)if(now<legs_[n].end)return sample_leg(legs_[n],now);
        if(count_)return Sample{legs_[count_-1].to,false,Direction::forward};
        return Sample{settled_,false,Direction::forward};
    }
    bool accept(std::uint32_t seq,const Row& row,Clock::time_point first,Clock::time_point now)noexcept{
        const auto next=canonical(row);
        if(!seq||!npc_scene::valid(row)||!finite_pose(next)||first==Clock::time_point{}||now<first||now-first>=std::chrono::milliseconds(1400)||
           (sequence_&&(seq<sequence_||first<received_||now<render_at_||row.id!=latest_row_.id||row.model!=latest_row_.model)))return false;
        if(seq==sequence_)return first==received_&&latest_row_==row;
        const auto shown=sample(now);
        const bool continuous=sequence_&&shown&&first-received_<std::chrono::milliseconds(650)&&now-first<max_playout&&
            distance_sq(latest_,next)<=36.f&&distance_sq(shown->pose,next)<=36.f;
        // A late final fragment still owns only its original first arrival.
        // Do not play an additional interpolation backlog for already old ON
        // rows or cross a real native discontinuity; snap the exact endpoint.
        if(!continuous){count_=0;settled_=next;cadence_=.120f;commit(seq,row,next,first,now);return true;}
        drain(now);
        const auto gap=seq-sequence_;
        if(same_pose(latest_,next)){
            if(!count_)settled_=next;
            commit(seq,row,next,first,now);return true;
        }
        const auto spacing=std::chrono::duration<float>(first-received_).count()/float(gap);
        if(spacing>=.06f&&spacing<=.35f)cadence_+=.15f*(std::clamp(spacing,.120f,.220f)-cadence_);
        const auto nominal=std::chrono::duration_cast<Clock::duration>(std::chrono::duration<float>(std::clamp(
            cadence_*float(std::min<std::uint32_t>(gap,3)),.120f,.260f)));
        auto duration=(std::max)(nominal,std::chrono::duration_cast<Clock::duration>(minimum_leg));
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
        commit(seq,row,next,first,now);return true;
    }
};
}
