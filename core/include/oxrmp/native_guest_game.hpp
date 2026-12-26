#pragma once
#include "oxrmp/native_guest_actor.hpp"
#include "oxrmp/native_guest_clock.hpp"
#include <cstring>
#include <limits>

namespace oxrmp::native_guest_actor {
struct GameIdentity {
    std::uint16_t id{};std::uint32_t native_client{};std::uint64_t birth{};personal::Guid member{};
};
inline GameIdentity game_identity(const Observation& r){return {r.id,r.native_client,r.birth,r.member};}
inline bool operator==(const GameIdentity& a,const GameIdentity& b){return a.id==b.id&&a.native_client==b.native_client&&a.birth==b.birth&&a.member==b.member;}
inline bool valid(const GameIdentity& i){return i.id!=UINT16_MAX&&i.native_client&&i.birth&&i.member!=personal::Guid{};}
// All of these identify one live native incarnation within one host world;
// duplicate values are ambiguous even when the remaining fields differ.
inline bool same_party_actor(const GameIdentity& a,const GameIdentity& b)noexcept{
    return a.id==b.id||a.native_client==b.native_client||a.birth==b.birth||a.member==b.member;
}
enum class GameOp:std::uint8_t {subscribe=1,context=2,withdraw=3};
struct GameFrame {
    GameOp op;bootstrap::Token token;std::uint64_t grant{};std::uint32_t world{},actor_sequence{},sequence{};
    GameIdentity identity;std::optional<GameClock> clock;
};
struct GameView:GameIdentity {
    bootstrap::Token offer;std::uint64_t grant{};std::uint32_t world{},actor_sequence{},sequence{};GameClock clock;
};
inline bool matches_game(const View& own,const GameFrame& f){
    return own.offer==f.token&&own.grant==f.grant&&own.world==f.world&&f.actor_sequence&&f.actor_sequence<=own.sequence&&
        game_identity(own)==f.identity;
}
inline bool valid(const GameFrame& f){
    if(!bootstrap::wire::codec::token_ok(f.token)||!f.grant||!(f.world&1u)||!f.actor_sequence||!valid(f.identity))return false;
    switch(f.op){case GameOp::subscribe:return !f.sequence&&!f.clock;
        case GameOp::context:return f.sequence&&f.clock&&valid(*f.clock);
        case GameOp::withdraw:return f.sequence&&!f.clock;}
    return false;
}
// OV2 is an optional observation-only substream on existing NPSB/OV.
// A legacy host ignores inbound OV before decoding; a legacy viewer never
// requests this substream, so it only receives the unchanged OV1 descriptor.
// Subscription is merely an exact current-own-row equality check, not a
// native installation acknowledgement or arbitrary actor/object command.
namespace game_wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=86,clock_size=45;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==2;}
inline std::uint32_t float_bits(float f){static_assert(sizeof(float)==sizeof(std::uint32_t)&&std::numeric_limits<float>::is_iec559);std::uint32_t v;std::memcpy(&v,&f,sizeof(v));return v;}
inline float float_value(std::uint32_t v){float f;std::memcpy(&f,&v,sizeof(f));return f;}
inline Bytes encode(const GameFrame& f){
    if(!valid(f))return {};
    Bytes b{'O','V',2,std::uint8_t(f.op)};c::put_token(b,f.token);c::put(b,f.grant,8);c::put(b,f.world,4);
    c::put(b,f.actor_sequence,4);c::put(b,f.sequence,4);c::put(b,f.identity.id,2);c::put(b,f.identity.native_client,4);
    c::put(b,f.identity.birth,8);for(auto x:f.identity.member)c::put(b,x,8);
    if(f.clock){const auto& t=*f.clock;c::put(b,t.campaign_start_ms,8);c::put(b,t.game_ms,8);c::put(b,t.environment_ms,8);
        c::put(b,float_bits(t.game_factor),4);c::put(b,float_bits(t.environment_factor),4);c::put(b,t.phase_elapsed_ms,4);
        c::put(b,static_cast<std::uint32_t>(t.round),4);c::put(b,t.phase,2);c::put(b,t.game_type,1);c::put(b,t.difficulty,1);c::put(b,t.paused?1u:0u,1);}
    return b;
}
inline std::optional<GameFrame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||d[3]<1||d[3]>3||n!=(d[3]==std::uint8_t(GameOp::context)?header+clock_size:header))return {};
    c::Reader r{d+4,n-4};GameFrame f{GameOp(d[3]),r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}, {}};
    f.identity.id=std::uint16_t(r.get(2));f.identity.native_client=std::uint32_t(r.get(4));f.identity.birth=r.get(8);
    for(auto& x:f.identity.member)x=r.get(8);
    if(f.op==GameOp::context){GameClock t;t.campaign_start_ms=r.get(8);t.game_ms=r.get(8);t.environment_ms=r.get(8);
        t.game_factor=float_value(std::uint32_t(r.get(4)));t.environment_factor=float_value(std::uint32_t(r.get(4)));
        t.phase_elapsed_ms=std::uint32_t(r.get(4));const auto round=r.get(4);t.round=std::int32_t(round<=INT32_MAX?std::int64_t(round):std::int64_t(round)-4294967296LL);
        t.phase=std::uint16_t(r.get(2));t.game_type=std::uint8_t(r.get(1));t.difficulty=std::uint8_t(r.get(1));const auto paused=r.get(1);
        if(paused>1)return {};
        t.paused=paused!=0;f.clock=t;}
    return r.n==0&&valid(f)?std::optional<GameFrame>(f):std::nullopt;
}
}
class GameMirror final{
    std::optional<GameFrame> view_;
    std::optional<GameFrame> anchor_;
    std::uint32_t sequence_{};bool retired_=false;
public:
    bool apply(const View& own,const GameFrame& f){
        if(!valid(f)||f.op==GameOp::subscribe||retired_||!matches_game(own,f)||f.sequence<=sequence_||
           (anchor_&&(!(anchor_->token==f.token)||anchor_->grant!=f.grant||anchor_->world!=f.world||!(anchor_->identity==f.identity)||
                     f.actor_sequence<anchor_->actor_sequence))||
           (f.clock&&view_&&(!view_->clock||!follows(*view_->clock,*f.clock))))return false;
        anchor_=f;sequence_=f.sequence;
        if(f.op==GameOp::withdraw){view_.reset();retired_=true;}
        else view_=f;
        return true;
    }
    void expire(){if(sequence_){view_.reset();retired_=true;}}
    std::uint32_t sequence()const noexcept{return sequence_;}
    bool retired()const noexcept{return retired_;}
    const std::optional<GameFrame>& view()const noexcept{return view_;}
};
}
