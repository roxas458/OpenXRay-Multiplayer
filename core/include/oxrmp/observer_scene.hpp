#pragma once
#include "oxrmp/observer_control.hpp"
#include "oxrmp/appearance.hpp"
#include "oxrmp/motion.hpp"
#include <vector>
#include <chrono>

namespace oxrmp::observer_scene {
// NPS8 is movement-only controlled scene: NPC, host body, read-only journal,
// and other verified private companion models. Older 1..7 do not get ON type 4.
constexpr std::uint32_t capability=0x4e505338;
constexpr std::size_t max_others=bootstrap::max_guests-1;
struct Observation {
    observer_control::Lease lease;
    companion_input::BodyPose body;
    std::uint64_t model{};
    bool moving{};
    Direction direction=Direction::forward;
};
// Identity is a session-unique render serial assigned by the transport for a
// live private body grant. It is not a native ID, OX player or NPC incarnation.
struct Row {
    std::uint64_t visual{},model{};
    std::array<std::int32_t,3> cm{};
    std::int16_t yaw{};
    bool moving{};
    Direction direction=Direction::forward;
    bool operator==(const Row& x)const{return std::tie(visual,model,cm,yaw,moving,direction)==std::tie(x.visual,x.model,x.cm,x.yaw,x.moving,x.direction);}
};
using Rows=std::vector<Row>;
struct Frame {bootstrap::Token token;std::uint64_t grant{};std::uint32_t sequence{};Rows rows;};
constexpr auto legacy_presentation_period=std::chrono::milliseconds(80);
// Local presentation receipt only. Never encoded as ON4: retain the exact
// accepted complete frame's local arrival, actual source age if provided by
// signed OG, and the matching local publisher's nominal minimum cadence.
struct TimedFrame {Frame frame;std::chrono::steady_clock::time_point received;
    std::uint16_t source_age_ms{};std::chrono::milliseconds nominal=legacy_presentation_period;};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.token)||!f.grant||!f.sequence||f.rows.size()>max_others)return false;
    std::uint64_t prev=0;
    for(const auto& r:f.rows){
        if(!r.visual||r.visual<=prev||r.visual==f.grant||!r.model||r.direction>Direction::right||
           !companion_input::valid(companion_input::BodyPose{r.cm,r.yaw,1000}))return false;
        prev=r.visual;
    }
    return true;
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=49,row_size=32;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='N'&&d[2]==1&&d[3]==4;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    Bytes out{'O','N',1,4};c::put_token(out,f.token);c::put(out,f.grant,8);c::put(out,f.sequence,4);out.push_back(std::uint8_t(f.rows.size()));
    for(const auto& r:f.rows){
        c::put(out,r.visual,8);c::put(out,r.model,8);
        for(auto x:r.cm)c::put(out,std::uint32_t(x),4);
        c::put(out,std::uint16_t(r.yaw),2);out.push_back(r.moving?1:0);out.push_back(std::uint8_t(r.direction));
    }
    return out;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>header+row_size*max_others||(n-header)%row_size)return {};
    c::Reader r{d+4,n-4};Frame f{r.token(),r.get(8),std::uint32_t(r.get(4)),{}};
    const auto count=r.get(1);if(count>max_others||r.n!=count*row_size)return {};
    for(std::size_t i=0;i<count;++i){
        Row row;row.visual=r.get(8);row.model=r.get(8);
        for(auto& x:row.cm){const auto u=r.get(4);x=static_cast<std::int32_t>(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
        const auto yaw=r.get(2);row.yaw=static_cast<std::int16_t>(yaw<=INT16_MAX?int(yaw):int(yaw)-65536);
        const auto moving=r.get(1);const auto direction=r.get(1);
        if(moving>1||direction>static_cast<unsigned>(Direction::right))return {};
        row.moving=moving!=0;row.direction=static_cast<Direction>(direction);f.rows.push_back(row);
    }
    return valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
}
class Mirror{
    std::optional<Frame> state_;
public:
    bool apply(const bootstrap::Token& bound,std::uint64_t own,const Frame& f){
        if(!(f.token==bound)||!own||f.grant!=own||!valid(f)||
           (state_&&state_->sequence>=f.sequence))return false;
        state_=f;return true;
    }
    const std::optional<Frame>& view()const{return state_;}
};
}
