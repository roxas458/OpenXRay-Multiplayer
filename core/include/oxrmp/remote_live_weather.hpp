#pragma once
#include "oxrmp/remote_native_scene.hpp"
#include "oxrmp/environment.hpp"

namespace oxrmp::remote_live_weather {
// Dedicated signed weather presentation. A guest can only subscribe; no
// arbitrary payload, weather command, Lua call or clock mutation is exposed.
namespace nr=native_guest_role;namespace rs=remote_live_scene;
using Clock=std::chrono::steady_clock;
using Digest=checkpoint_transfer::Digest;
constexpr auto ttl=std::chrono::milliseconds(1250);
constexpr std::uint16_t max_source_age=200;
enum class Op:std::uint8_t {subscribe=1,snapshot=2};
// Observed stock manager flags, not inferred from weather countdown.
constexpr std::uint16_t stage_ttl_ms=1750;
enum class RumbleGain:std::uint8_t {unknown,initial,phase};
struct Stage {std::uint16_t phase{},age{};std::uint8_t flags{};RumbleGain rumble=RumbleGain::unknown;};
inline bool valid(const Stage& s){return s.phase<190&&s.age<stage_ttl_ms&&!(s.flags&~31u)&&
    s.rumble<=RumbleGain::phase&&(s.rumble==RumbleGain::unknown||(s.flags&2));}
// Two exact stock setters: newly started loop gets .25; an already active
// loop receives the current original phase / 180. No elapsed extrapolation.
inline std::optional<float> rumble_gain(const Stage& s)noexcept{
    if(!valid(s)||s.rumble==RumbleGain::unknown)return {};
    return s.rumble==RumbleGain::initial?.25f:static_cast<float>(double(s.phase)/180.);
}
enum class OutcomeKind:std::uint8_t{covered=1,exposed_repeat=2,exposed_final=3};
struct Outcome {std::uint32_t serial{};std::uint64_t step{};OutcomeKind kind{};std::uint16_t age{};};
inline bool valid(const Outcome& o){return o.serial&&o.step&&o.age<stage_ttl_ms&&o.kind>=OutcomeKind::covered&&o.kind<=OutcomeKind::exposed_final;}
struct HostOutcome {std::array<std::uint64_t,2> member{};std::uint64_t birth{};std::uint32_t client{};std::uint16_t actor{};Outcome observation;};
struct HostExtras {std::optional<Stage> stage;std::array<std::optional<HostOutcome>,bootstrap::max_managed_guests> outcomes{};};
inline std::optional<Outcome> personal(const HostExtras& source,const nr::Frame& role){
    const auto& id=role.scope.identity;std::optional<Outcome> result;
    for(const auto& row:source.outcomes)if(row&&row->member==id.member&&row->birth==id.birth&&row->client==id.native_client&&row->actor==id.id){
        if(result||!valid(row->observation)||row->observation.step>role.solved.step)return {};
        result=row->observation;
    }
    return result;
}
struct Frame {
    Op op;bootstrap::Token checkpoint;std::uint64_t request{},serial{};
    nr::Frame role;std::optional<EnvironmentState> sky;std::uint16_t source_age{};Digest tag{};
    bool stage_protocol{};std::optional<Stage> stage;std::optional<Outcome> outcome;bool av_protocol{};
};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||f.checkpoint==f.role.scope.token||!f.request||!f.serial||
       !nr::valid(f.role)||f.role.op!=nr::Op::grant)return false;
    if(!f.stage_protocol&&(f.stage||f.outcome||f.av_protocol))return false;
    if(!f.av_protocol&&f.stage&&f.stage->rumble!=RumbleGain::unknown)return false;
    if(f.op==Op::subscribe)return !f.sky&&!f.source_age&&!f.stage&&!f.outcome;
    return f.op==Op::snapshot&&f.sky&&valid_environment(*f.sky)&&f.source_age<=max_source_age&&
        (!f.stage||(valid(*f.stage)&&f.sky->effect=="fx_surge_day_3"))&&
        (!f.outcome||(valid(*f.outcome)&&f.outcome->step<=f.role.solved.step));
}
inline constexpr unsigned channel(Op op)noexcept{return op==Op::snapshot?checkpoint_transfer::weather_channel:checkpoint_transfer::control_channel;}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+8+8+nr::wire::size;
constexpr std::size_t limit=header+2+2+environment_payload_max+1+6+15+32;
static_assert(limit<checkpoint_transfer::packet_limit);
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='Z'&&(d[2]==1||d[2]==2||d[2]==3);}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','Z',std::uint8_t(f.av_protocol?3:f.stage_protocol?2:1),std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put(b,f.request,8);c::put(b,f.serial,8);
    const auto role=nr::wire::encode(f.role);if(role.size()!=nr::wire::size)return {};b.insert(b.end(),role.begin(),role.end());
    if(f.sky){
        c::put(b,f.source_age,2);
        if(!f.stage_protocol){if(!encode_environment(b,*f.sky))return {};}
        else{
            Bytes sky;if(!encode_environment(sky,*f.sky))return {};c::put(b,sky.size(),2);b.insert(b.end(),sky.begin(),sky.end());
            c::put(b,(f.stage?1:0)|(f.outcome?2:0),1);
            if(f.stage){c::put(b,f.stage->phase,2);c::put(b,f.stage->age,2);c::put(b,f.stage->flags,1);if(f.av_protocol)c::put(b,std::uint8_t(f.stage->rumble),1);}
            if(f.outcome){c::put(b,f.outcome->serial,4);c::put(b,f.outcome->step,8);c::put(b,std::uint8_t(f.outcome->kind),1);c::put(b,f.outcome->age,2);}
        }
    }
    return b.size()+32<=limit?std::move(b):Bytes{};
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+32||n>limit||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4-32};const auto checkpoint=r.token();const auto request=r.get(8),serial=r.get(8);
    const auto role=nr::wire::decode(r.d,nr::wire::size);if(!role)return {};
    r.d+=nr::wire::size;r.n-=nr::wire::size;Frame f{Op(d[3]),checkpoint,request,serial,*role};f.stage_protocol=d[2]>=2;f.av_protocol=d[2]==3;
    if(f.op==Op::snapshot){
        if(r.n<2)return {};f.source_age=static_cast<std::uint16_t>(r.get(2));
        EnvironmentState out;
        if(!f.stage_protocol){if(!decode_environment(r.d,r.n,out))return {};r.n=0;}
        else{
            if(r.n<2)return {};const auto size=r.get(2);if(size>=r.n||!decode_environment(r.d,size,out))return {};
            r.d+=size;r.n-=size;const auto flags=r.get(1);if(flags>3)return {};
            if(flags&1){if(r.n<(f.av_protocol?6u:5u))return {};f.stage=Stage{std::uint16_t(r.get(2)),std::uint16_t(r.get(2)),std::uint8_t(r.get(1))};
                if(f.av_protocol)f.stage->rumble=RumbleGain(r.get(1));}
            if(flags&2){if(r.n<15)return {};f.outcome=Outcome{std::uint32_t(r.get(4)),r.get(8),OutcomeKind(r.get(1)),std::uint16_t(r.get(2))};}
        }
        f.sky=std::move(out);
    }
    if(r.n)return {};
    std::copy(d+n-32,d+n,f.tag.begin());if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
struct Presentation {EnvironmentState state;EnvironmentView timing;std::optional<Stage> stage;std::optional<Outcome> outcome;};
class Mirror final {
    std::optional<Frame> latest_;Clock::time_point received_{};
public:
    std::uint64_t sequence()const noexcept{return latest_?latest_->serial:0;}
    bool apply(const Frame& f,std::uint64_t level,Clock::time_point now){
        if(!valid(f)||f.op!=Op::snapshot||f.sky->level!=level||
           (latest_&&(f.serial<=latest_->serial||f.sky->revision<=latest_->sky->revision||now<received_||
            !rs::follows_grant(latest_->role,f.role))))return false;
        latest_=f;received_=now;return true;
    }
    std::optional<Presentation> fresh(Clock::time_point now)const{
        if(!latest_||now<received_)return {};
        const auto dt=std::chrono::duration_cast<std::chrono::milliseconds>(now-received_).count()+latest_->source_age;
        if(dt>=ttl.count())return {};
        const auto& s=*latest_->sky;
        const auto sky=static_cast<std::uint32_t>(dt*std::uint64_t(s.factor_milli)/1000);
        const auto clock=static_cast<std::uint32_t>(dt*std::uint64_t(s.clock_factor_milli)/1000);
        const EnvironmentView timing{(sky+s.sky_ms)%environment_day,(clock+s.clock_ms)%environment_day,
            s.remaining_ms>sky?s.remaining_ms-sky:0};
        auto stage=latest_->stage;auto outcome=latest_->outcome;
        // Do not advance the original script phase or keep an old per-owner
        // result alive merely because a later sky sample was received.
        if(stage&&(dt+stage->age>=stage_ttl_ms||!environment_visual_current(s,timing)))stage.reset();
        if(outcome&&dt+outcome->age>=stage_ttl_ms)outcome.reset();
        return Presentation{s,timing,stage,outcome};
    }
};
}
