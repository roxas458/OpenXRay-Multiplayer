#pragma once
#include "oxrmp/appearance.hpp"
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include <bitset>
#include <cmath>
#include <memory>

namespace oxrmp::npc_scene {
// This optional, read-only stream cannot allocate a stock game object. No entity IDs,
// asset paths, binary engine updates, quest or inventory commands travel on this wire.
constexpr std::uint32_t capability=0x4e505331; // original read-only NPC-only peers
constexpr std::uint32_t camera_capability=0x4e505332; // opt-in camera + NPC observer
// A camera anchor contains only an actual host observation. No arbitrary matrix,
// clip distances, FOV, controls, room membership or engine packet.
struct Camera {std::array<std::int32_t,3> cm{};std::int16_t yaw{},pitch{};
    bool operator==(const Camera& o)const noexcept{return cm==o.cm&&yaw==o.yaw&&pitch==o.pitch;}
};
inline bool valid_camera(const Camera& p){
    for(auto x:p.cm)if(x < -100000000||x>100000000)return false;
    return p.yaw>=-18000&&p.yaw<=18000&&p.pitch>=-8900&&p.pitch<=8900;
}
inline std::optional<Camera> capture_camera(const std::array<float,3>& position,const std::array<float,3>& direction){
    Camera p;for(std::size_t i=0;i<3;++i){
        if(!std::isfinite(position[i])||std::abs(position[i])>1000000.f||!std::isfinite(direction[i]))return {};
        p.cm[i]=static_cast<std::int32_t>(std::llround(double(position[i])*100.));
    }
    const double x=direction[0],y=direction[1],z=direction[2];
    const double length=x*x+y*y+z*z;
    if(length<.8||length>1.2)return {}; // require an actual normalized native camera
    const double horizontal=std::hypot(x,z);
    if(horizontal<1e-4)return {}; // heading is undefined at the pole
    constexpr double rad_to_cdeg=5729.577951308232;
    p.yaw=static_cast<std::int16_t>(std::llround(std::atan2(x,z)*rad_to_cdeg));
    p.pitch=static_cast<std::int16_t>(std::llround(std::clamp(std::atan2(y,horizontal)*rad_to_cdeg,-8900.,8900.)));
    return valid_camera(p)?std::optional<Camera>(p):std::nullopt;
}
struct CameraFrame {bootstrap::Token token;std::uint32_t sequence{};std::optional<Camera> pose;};
struct CameraImage {std::uint32_t sequence{};Camera pose;};
class CameraMirror {
    std::uint32_t sequence_{};std::optional<CameraImage> view_;
public:
    bool apply(const bootstrap::Token& bound,const CameraFrame& f){
        if(!(bound==f.token)||!bootstrap::wire::codec::token_ok(f.token)||!f.sequence||f.sequence<=sequence_||
           (f.pose&&!valid_camera(*f.pose)))return false;
        sequence_=f.sequence;view_.reset();if(f.pose)view_=CameraImage{f.sequence,*f.pose};return true;
    }
    const std::optional<CameraImage>& view()const{return view_;}
};
constexpr unsigned page_size=20;
struct Row {std::uint64_t id{},model{};std::array<std::int32_t,3> cm{};std::int16_t yaw{};};
using Rows=std::vector<Row>;
struct Image {std::uint32_t sequence{};Rows rows;};
using View=std::shared_ptr<const Image>;
inline bool valid(const Row& r){
    if(!r.id||!r.model||r.yaw < -18000||r.yaw>18000)return false;
    for(auto x:r.cm)if(x < -100000000||x>100000000)return false;
    return true;
}
inline std::string model(std::string_view local){
    auto s=normalize_model(local);
    if(s.compare(0,7,"actors\\")!=0&&s.compare(0,9,"monsters\\")!=0)return {};
    return s;
}
struct Page {bootstrap::Token token;std::uint32_t sequence{};std::uint16_t size{},offset{};Rows rows;};
inline bool shape(const Page& f){return bootstrap::wire::codec::token_ok(f.token)&&f.sequence&&f.size<=max_campaign_agents&&
    f.offset%page_size==0&&(f.size?f.offset<f.size:f.offset==0)&&f.rows.size()==std::min<std::size_t>(page_size,f.size-f.offset);}
namespace wire {
namespace c=bootstrap::wire::codec;
inline bool camera_header(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='N'&&d[2]==1&&d[3]==2;}
inline Bytes camera_encode(const CameraFrame& f){
    if(!c::token_ok(f.token)||!f.sequence||(f.pose&&!valid_camera(*f.pose)))return {};
    Bytes b{'O','N',1,2};c::put_token(b,f.token);c::put(b,f.sequence,4);b.push_back(f.pose?1:0);
    if(f.pose){for(auto x:f.pose->cm)c::put(b,std::uint32_t(x),4);
        c::put(b,std::uint16_t(f.pose->yaw),2);c::put(b,std::uint16_t(f.pose->pitch),2);}
    return b;
}
inline std::optional<CameraFrame> camera_decode(const std::uint8_t* d,std::size_t n){
    if(!camera_header(d,n)||(n!=41&&n!=57))return {};
    c::Reader r{d+4,n-4};CameraFrame f{r.token(),std::uint32_t(r.get(4)),{}};
    const auto flag=r.get(1);if(!c::token_ok(f.token)||!f.sequence||flag>1||(flag?r.n!=16:r.n!=0))return {};
    if(flag){Camera p;
        for(auto& x:p.cm){const auto u=r.get(4);x=static_cast<std::int32_t>(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
        auto signed_angle=[&]{const auto a=r.get(2);return static_cast<std::int16_t>(a<=INT16_MAX?int(a):int(a)-65536);};
        p.yaw=signed_angle();p.pitch=signed_angle();if(!valid_camera(p))return {};f.pose=p;
    }
    return f;
}
inline bool header(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='N'&&d[2]==1&&d[3]==1;}
inline Bytes encode(const Page& f){
    if(!shape(f))return {};
    Bytes b{'O','N',1,1};c::put_token(b,f.token);c::put(b,f.sequence,4);c::put(b,f.size,2);c::put(b,f.offset,2);
    for(const auto& row:f.rows){if(!valid(row))return {};c::put(b,row.id,8);c::put(b,row.model,8);
        for(auto x:row.cm)c::put(b,std::uint32_t(x),4);
        c::put(b,std::uint16_t(row.yaw),2);}
    return b;
}
inline std::optional<Page> decode(const std::uint8_t* d,std::size_t n){
    constexpr unsigned head=44,width=30;
    if(!header(d,n)||n<head||n>head+width*page_size||(n-head)%width)return {};
    c::Reader r{d+4,n-4};Page f{r.token(),std::uint32_t(r.get(4)),std::uint16_t(r.get(2)),std::uint16_t(r.get(2)),{}};
    while(r.n){Row row;row.id=r.get(8);row.model=r.get(8);
        for(auto& x:row.cm){auto u=r.get(4);x=static_cast<std::int32_t>(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
        auto a=r.get(2);row.yaw=static_cast<std::int16_t>(a<=INT16_MAX?int(a):int(a)-65536);
        if(!valid(row))return {};
        f.rows.push_back(row);}
    return shape(f)?std::optional<Page>(std::move(f)):std::nullopt;
}
}
class Mirror {
    Rows work_;std::uint16_t size_{};std::uint32_t seq_{};std::bitset<max_campaign_agents> used_;View view_;
public:
    bool apply(const bootstrap::Token& bound,const Page& f){
        if(!shape(f)||!(bound==f.token))return false;
        if(!f.offset){if(seq_>=f.sequence)return false;seq_=f.sequence;size_=f.size;work_.clear();used_.reset();}
        if(f.sequence!=seq_||size_!=f.size||work_.size()!=f.offset)return false;
        // One current incarnation per physical campaign slot, even across a page boundary.
        // Validate the full fragment before mutating any staged row.
        auto used=used_;auto previous=work_.empty()?std::uint64_t(0):work_.back().id;
        for(const auto& row:f.rows){
            if(!valid(row)||row.id<=previous||used.test(campaign_agent_slot(row.id)))return false;
            previous=row.id;used.set(campaign_agent_slot(row.id));
        }
        used_=used;work_.insert(work_.end(),f.rows.begin(),f.rows.end());
        if(work_.size()==size_)view_=std::make_shared<const Image>(Image{seq_,std::move(work_)});
        return true;
    }
    const View& view()const{return view_;}
};
}
