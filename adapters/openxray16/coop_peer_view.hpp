#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <string_view>
namespace oxrmp::peer_view {
using Clock=std::chrono::steady_clock;
using Point=std::array<float,3>;
struct Peer { std::uint64_t id{}; Point pos{}; Clock::time_point sampled{}; std::uint16_t health{}; };
struct Frame {
    std::array<char,96> level{};
    Point actor{};
    std::array<Peer,8> peers{};
    std::size_t count{};
    std::uint64_t epoch{};
};
inline bool finite(const Point& p) { return std::isfinite(p[0])&&std::isfinite(p[1])&&std::isfinite(p[2]); }
inline bool current(const Frame& f,std::string_view level) {
    return f.epoch && !level.empty() && level==f.level.data();
}
inline bool fresh(const Peer& p,Clock::time_point now,unsigned ms) {
    return p.id && now>=p.sampled && now-p.sampled<=std::chrono::milliseconds(ms);
}
template<class Range>
Frame capture(std::uint64_t epoch,std::string_view level,Point actor,const Range& visible,Clock::time_point now) {
    Frame f{};
    if(!epoch || level.empty() || level.size()>=f.level.size() || !finite(actor)) return f;
    std::copy(level.begin(),level.end(),f.level.begin());
    f.epoch=epoch; f.actor=actor;
    for(const auto& v:visible) {
        if(f.count==f.peers.size()) break;
        if(!v.id || !finite(v.position) || !std::isfinite(v.pose_age_s) || v.pose_age_s<0. || v.pose_age_s>2.) continue;
        f.peers[f.count++]={v.id,v.position,now-std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(v.pose_age_s)),v.health};
    }
    return f;
}
class Mailbox {
    Frame frame_{};
    std::mutex guard_;
public:
    void publish(const Frame& f) { std::lock_guard<std::mutex> lock(guard_); frame_=f; }
    Frame read() { std::lock_guard<std::mutex> lock(guard_); return frame_; }
};
inline Mailbox& mailbox() { static Mailbox box; return box; }
inline bool nearby(const Point& a,const Peer& p,Clock::time_point now) {
    if(!p.health||!finite(a)||!finite(p.pos)||!fresh(p,now,350)) return false;
    double d=0.;for(unsigned i=0;i<3;++i){const double dx=double(a[i])-p.pos[i];d+=dx*dx;}
    return d<=9.; // true 3 m in 3D, not X/Z (floors matter)
}
inline std::uint32_t color(std::uint64_t id) {
    constexpr std::uint32_t colors[]={0xff66eeffu,0xffffbd62u,0xffa4fb7du,0xffd5a5ffu,
                                      0xff75b1ffu,0xffff92b4u,0xffe6f38au,0xff88e7c2u};
    return colors[(id-1u)%8u];
}
struct Clip { float x1,y1,x2,y2; };
inline bool inside(Clip c,bool round,float kx,float x,float y,float half_w,float half_h) {
    if(!(c.x1<c.x2 && c.y1<c.y2 && kx>0.f && half_w>=0 && half_h>=0 && std::isfinite(x)&&std::isfinite(y)))return false;
    if(!round) return x-half_w>=c.x1 && x+half_w<=c.x2 && y-half_h>=c.y1 && y+half_h<=c.y2;
    // The pinned renderer draws a 20-sided polygon of radius width/2, with
    // horizontal radii scaled by kx. The incircle keeps even label corners in it.
    const double r=(c.x2-c.x1)*0.5*0.987688340595;
    const double dx=(std::abs(x-(c.x1+c.x2)*.5)+half_w)/kx,dy=std::abs(y-(c.y1+c.y2)*.5)+half_h;
    return dx*dx+dy*dy<=r*r;
}
}
