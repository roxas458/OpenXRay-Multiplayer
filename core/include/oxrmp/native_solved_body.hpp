#pragma once
#include "oxrmp/native_guest_role.hpp"
#include "oxrmp/managed_metabolism.hpp"
#include <array>
#include <cmath>

namespace oxrmp::native_solved_body {
// This optional OV8 image is actual native host body observation on the
// exact pending managed-role channel. It carries no input, role admission,
// arbitrary section/asset, native packet, or client position claim.
enum class Stance:std::uint8_t {standing,crouch,low};
// Actual native CActor::g_State/AnyMove after the same stock solve. This
// is a read-only HUD selection, neither an input wish nor movement authority.
enum class HudMotion:std::uint8_t {unknown,idle,moving,sprint};
struct Sample{
    companion_input::BodyPose body;std::int16_t pitch{};
    std::array<float,3> dimensions{};float wheel_radius{};std::array<float,3> velocity{};
    std::uint64_t body_step{};float step_seconds{};double elapsed_seconds{};Stance stance=Stance::standing;
    bool jumping{},moving{},grounded{},at_wall{},support_contact{};
    std::optional<double> path_distance{}; // actual native cumulative foot path, negotiated OV8 extension
    std::optional<std::uint32_t> psy_health_bits{}; // current exact private V6 stock condition, never a peer claim
    HudMotion hud_motion=HudMotion::unknown; // signed checkpoint-only observed native movement
};
inline bool operator==(const Sample& a,const Sample& b){return a.body==b.body&&a.pitch==b.pitch&&a.dimensions==b.dimensions&&a.wheel_radius==b.wheel_radius&&
    a.velocity==b.velocity&&a.body_step==b.body_step&&a.step_seconds==b.step_seconds&&a.elapsed_seconds==b.elapsed_seconds&&a.stance==b.stance&&a.jumping==b.jumping&&a.moving==b.moving&&
    a.grounded==b.grounded&&a.at_wall==b.at_wall&&a.support_contact==b.support_contact&&a.path_distance==b.path_distance&&a.psy_health_bits==b.psy_health_bits&&a.hud_motion==b.hud_motion;}
inline bool valid_hud_motion(const Sample& s)noexcept{
    if(s.hud_motion>HudMotion::sprint)return false;
    if(s.hud_motion==HudMotion::moving)return s.moving;
    if(s.hud_motion==HudMotion::sprint)return s.moving&&s.grounded&&!s.jumping&&!s.at_wall&&s.stance==Stance::standing;
    return true; // actual idle may coexist with a passive native displacement
}
inline bool valid(const Sample& s,std::uint64_t step){
    if(!valid_hud_motion(s))return false;
    if((s.psy_health_bits&&!managed_metabolism::valid_psy(*s.psy_health_bits))||(s.path_distance&&(!std::isfinite(*s.path_distance)||*s.path_distance<0||*s.path_distance>1.e12))||!step||!s.body_step||s.body_step>step||s.stance>Stance::low||!companion_input::valid(s.body)||s.pitch<-8900||s.pitch>8900||
       !std::isfinite(s.step_seconds)||s.step_seconds<.0001f||s.step_seconds>.1f||!std::isfinite(s.elapsed_seconds)||s.elapsed_seconds<double(s.step_seconds)||s.elapsed_seconds>1.e12||!std::isfinite(s.wheel_radius)||s.wheel_radius<.05f||s.wheel_radius>1.f||
       (s.grounded&&s.at_wall)||(s.support_contact&&s.body_step!=step))return false;
    for(std::size_t n=0;n<3;++n)if(!std::isfinite(s.dimensions[n])||s.dimensions[n]<.1f||s.dimensions[n]>(n==1?3.2f:2.f)||!std::isfinite(s.velocity[n])||std::abs(s.velocity[n])>200.f)return false;
    double speed2=0;for(float v:s.velocity)speed2+=double(v)*v;
    return speed2<=40000.01&&std::abs(s.wheel_radius-std::min(s.dimensions[0],s.dimensions[2])*.5f)<=.0005f;
}
using Scope=native_guest_role::Scope;using Solved=native_guest_role::Solved;
enum class Op:std::uint8_t{subscribe=1,snapshot=2,subscribe_path=3,withdraw=4,subscribe_psy=5};
struct Frame {Op op;Scope scope;std::uint32_t sequence{};Solved solved;std::optional<Sample> sample;bool psyche_protocol{};};
inline bool valid(const Frame& f){
    if(!native_guest_role::valid(f.scope))return false;
    switch(f.op){case Op::subscribe_psy:case Op::subscribe_path:case Op::subscribe:return !f.sequence&&!f.solved.role&&!f.solved.step&&!f.sample&&!f.psyche_protocol;
        case Op::snapshot:return f.sequence&&native_guest_role::valid(f.solved)&&f.sample&&valid(*f.sample,f.solved.step)&&
            (f.psyche_protocol?f.sample->path_distance.has_value():!f.sample->psy_health_bits);
        case Op::withdraw:return f.sequence&&native_guest_role::valid(f.solved)&&!f.sample&&!f.psyche_protocol;}
    return false;
}
inline bool matches(const native_guest_actor::View& actor,const native_guest_actor::GameView& game,const Frame& f){
    return valid(f)&&f.op==Op::snapshot&&f.scope.actor_sequence==actor.sequence&&native_guest_role::matches(actor,game,f.scope)&&
        f.sample->body==actor.body&&f.sample->pitch==actor.pitch;
}
namespace wire {
namespace nr=native_guest_role;namespace c=bootstrap::wire::codec;namespace g=native_guest_actor::game_wire;
constexpr auto header=nr::wire::size;
constexpr std::size_t sample_size=68,size=header+sample_size,path_bytes=8,psy_bytes=5;
constexpr std::size_t psyche_size=size+path_bytes+psy_bytes;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==8;}
inline std::uint64_t double_bits(double v){static_assert(sizeof(v)==sizeof(std::uint64_t)&&std::numeric_limits<double>::is_iec559);std::uint64_t bits;std::memcpy(&bits,&v,sizeof(v));return bits;}
inline double double_value(std::uint64_t bits){double v;std::memcpy(&v,&bits,sizeof(v));return v;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    auto b=nr::wire::encode({(f.op==Op::subscribe_path||f.op==Op::subscribe_psy)?nr::Op::request:static_cast<nr::Op>(f.op),f.scope,f.sequence,f.solved});if(b.size()!=header)return {};
    b[2]=8;b[3]=std::uint8_t(f.op);
    if(f.sample){const auto& s=*f.sample;for(auto x:s.body.position)c::put(b,std::uint32_t(x),4);c::put(b,int(s.body.yaw)+18000,2);c::put(b,s.body.health,2);c::put(b,int(s.pitch)+8900,2);
        for(auto x:s.dimensions)c::put(b,g::float_bits(x),4);
        c::put(b,g::float_bits(s.wheel_radius),4);for(auto x:s.velocity)c::put(b,g::float_bits(x),4);
        c::put(b,s.body_step,8);c::put(b,g::float_bits(s.step_seconds),4);c::put(b,double_bits(s.elapsed_seconds),8);b.push_back(std::uint8_t(s.stance));
        b.push_back(std::uint8_t(s.jumping)|(s.moving?2:0)|(s.grounded?4:0)|(s.at_wall?8:0)|(s.support_contact?16:0)|(std::uint8_t(s.hud_motion)<<5));if(s.path_distance)c::put(b,double_bits(*s.path_distance),path_bytes);
        if(f.psyche_protocol){b.push_back(s.psy_health_bits?1u:0u);c::put(b,s.psy_health_bits.value_or(0),4);}}

    return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||d[3]<1||d[3]>5||(d[3]==2?(n!=size&&n!=size+path_bytes&&n!=psyche_size):n!=header))return {};
    std::array<std::uint8_t,header> base{};std::copy_n(d,header,base.begin());base[2]=4;if(base[3]==3||base[3]==5)base[3]=1;
    const auto f=nr::wire::decode(base.data(),base.size());if(!f)return {};
    Frame out{Op(d[3]),f->scope,f->sequence,f->solved,{}};
    if(out.op==Op::snapshot){c::Reader r{d+header,n-header};Sample s;
        for(auto& x:s.body.position){const auto v=r.get(4);x=std::int32_t(v<=INT32_MAX?std::int64_t(v):std::int64_t(v)-4294967296LL);}
        const auto yaw=r.get(2),hp=r.get(2),pitch=r.get(2);if(yaw>36000||pitch>17800||hp>1000)return {};
        s.body.yaw=std::int16_t(int(yaw)-18000);s.body.health=std::uint16_t(hp);s.pitch=std::int16_t(int(pitch)-8900);
        for(auto& x:s.dimensions)x=g::float_value(std::uint32_t(r.get(4)));
        s.wheel_radius=g::float_value(std::uint32_t(r.get(4)));
        for(auto& x:s.velocity)x=g::float_value(std::uint32_t(r.get(4)));
        s.body_step=r.get(8);s.step_seconds=g::float_value(std::uint32_t(r.get(4)));s.elapsed_seconds=double_value(r.get(8));
        const auto stance=r.get(1),flags=r.get(1);
        if(r.n==path_bytes||r.n==path_bytes+psy_bytes)s.path_distance=double_value(r.get(path_bytes));
        if(r.n==psy_bytes){
            const auto known=r.get(1);const auto word=static_cast<std::uint32_t>(r.get(4));
            if(known>1||(!known&&word)||(known&&!managed_metabolism::valid_psy(word)))return {};
            if(known)s.psy_health_bits=word;
            out.psyche_protocol=true; // explicit unknown clears the previous observed value
        }
        if(r.n||stance>2||flags>127)return {}; // bit 7 remains reserved
        s.stance=Stance(stance);s.jumping=flags&1;s.moving=flags&2;s.grounded=flags&4;s.at_wall=flags&8;s.support_contact=flags&16;s.hud_motion=HudMotion((flags>>5)&3);out.sample=s;}
    return valid(out)?std::optional<Frame>(out):std::nullopt;
}
}
// Privately minted native evidence: only actual Registry can read the real
// HostController/HostParticipant same-step sample. No gameplay capability.
class HostSource final{
    friend class HostEvidence;friend class ::oxrmp::native_guest::Registry;
    native_guest_actor::Source native_;lifetime::Mark role_,body_;
    HostSource(native_guest_actor::Source n,lifetime::Mark role,lifetime::Mark body):native_(n),role_(role),body_(body){}
public:
    bool alive()const noexcept{return native_.distinct(role_)&&native_.distinct(body_)&&!role_.same(body_);}
    bool same(const HostSource& s)const noexcept{return alive()&&s.alive()&&native_.same(s.native_)&&role_.same(s.role_)&&body_.same(s.body_);}
    bool native(const native_guest_actor::Source& s)const noexcept{return alive()&&native_.same(s);}
    bool role_lifetime_matches(const lifetime::Mark& mark)const noexcept{return alive()&&role_.same(mark);}
};
struct NativeSample{Solved solved;Sample sample;};
class HostEvidence final{
    friend class ::oxrmp::Endpoint;friend class ::oxrmp::native_guest::Registry;
    HostSource source_;observer_control::Lease lease_;personal::Binding member_;native_guest_actor::Observation identity_;std::uint64_t role_{};
    std::thread::id thread_;std::function<std::optional<NativeSample>()> inspect_;
    HostEvidence(HostSource source,const observer_control::Lease& lease,const personal::Binding& member,native_guest_actor::Observation identity,std::uint64_t role,
        std::function<std::optional<NativeSample>()> inspect):source_(source),lease_(lease),member_(member),identity_(std::move(identity)),role_(role),thread_(std::this_thread::get_id()),inspect_(std::move(inspect)){}
    std::optional<NativeSample> read()const noexcept{try{
        if(thread_!=std::this_thread::get_id()||!source_.alive()||!lease_.alive()||!native_guest_actor::valid(identity_)||!(identity_.offer==lease_.offer().token)||
           identity_.world!=lease_.world()||identity_.member!=member_.player()||!observer_action::matches(member_,lease_.offer())||!role_||!inspect_)return {};
        const auto s=inspect_();return s&&s->solved.role==role_&&valid(s->sample,s->solved.step)&&s->sample.body==identity_.body&&s->sample.pitch==identity_.pitch&&
            source_.alive()&&lease_.alive()?s:std::nullopt;
    }catch(...){return {};}}
};
// Exact centimetre wire endpoints have <3.5 cm combined Euclidean
// quantisation error. Keep a conservative 5 cm; never extrapolate.
inline bool follows_path(const Sample& old,const Sample& next){
    if(!old.path_distance)return true; // legacy or first upgraded sample
    if(!next.path_distance||*next.path_distance<*old.path_distance)return false;
    const auto delta=*next.path_distance-*old.path_distance;
    if(next.body_step==old.body_step&&delta!=0)return false;
    double d2=0;for(unsigned i=0;i<3;++i){const auto d=(double(next.body.position[i])-old.body.position[i])*.01;d2+=d*d;}
    return d2<=(delta+.05)*(delta+.05);
}
class Mirror final{
    std::optional<Frame> last_;bool retired_{};
public:
    bool apply(const Scope& current,const Frame& f){
        if(retired_||!valid(f)||!native_guest_role::follows(f.scope,current)||(f.op!=Op::snapshot&&f.op!=Op::withdraw)||
           (last_&&(!native_guest_role::follows(last_->scope,f.scope)||f.sequence<=last_->sequence||f.solved.role!=last_->solved.role||f.solved.step<last_->solved.step||
               (f.sample&&last_->sample&&((last_->psyche_protocol&&!f.psyche_protocol)||f.solved.step<=last_->solved.step||f.sample->body_step<last_->sample->body_step||f.sample->elapsed_seconds<=last_->sample->elapsed_seconds||!follows_path(*last_->sample,*f.sample))))))return false;
        last_=f;if(f.op==Op::withdraw)retired_=true;return true;
    }
    void expire(){retired_=true;}
    bool retired()const noexcept{return retired_;}
    std::uint32_t sequence()const noexcept{return last_?last_->sequence:0;}
    std::optional<Frame> view()const{return retired_?std::nullopt:last_;}
};
}
