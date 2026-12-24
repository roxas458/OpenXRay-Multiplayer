#pragma once
#include "prepared_guest_body_config.hpp"
#include "native_guest_orientation.hpp"
#include "oxrmp/native_guest_actor.hpp"
#include "oxrmp/npc_scene.hpp"
#include <array>
#include <cmath>
#include <optional>
#include <string_view>

namespace oxrmp::guest_actor::view_contract {
using Vec3=std::array<float,3>;
struct Height {float factor{},box{},shift{},height{};};
// Use only the exact local stock [actor] value and native movement Box().
// The separately scoped owner performs real CInifile/CameraHeight readback.
inline std::optional<Height> height_config(std::string_view local,float box,float shift){
    const auto f=body_config::detail::scalar(local);
    if(!f||*f<=0.f||*f>1.f||!std::isfinite(box)||box<=0.f||box>3.1f||
       !std::isfinite(shift)||shift<0.f||shift>.2f||box<=shift)return {};
    const float h=*f*(box-shift);
    return std::isfinite(h)&&h>=.2f&&h<box?std::optional<Height>(Height{*f,box,shift,h}):std::nullopt;
}
struct Bounds{Vec3 minimum{},maximum{};};
// Neither sampled camera nor body transform may be sourced from desired
// local input. NativeSample is read from the exact actor and native camera.
struct NativeSample{Vec3 foot{},model_forward{},camera{},direction{},top{};};
struct CameraFrame{Vec3 position{},direction{},top{};};
inline bool vectors_close(const Vec3& a,const Vec3& b)noexcept{
    float d=0.f;for(unsigned i=0;i<3;++i){if(!std::isfinite(a[i])||!std::isfinite(b[i]))return false;const auto x=a[i]-b[i];d+=x*x;}
    return d<=.0005f*.0005f;
}
inline bool contains(const Bounds& b,const Vec3& p)noexcept{
    for(unsigned i=0;i<3;++i)if(!std::isfinite(p[i])||!std::isfinite(b.minimum[i])||!std::isfinite(b.maximum[i])||
        b.minimum[i]>=b.maximum[i]||p[i]<b.minimum[i]||p[i]>b.maximum[i])return false;
    return true;
}
inline std::optional<CameraFrame> verify_camera(const native_guest_actor::View& host,const Height& cfg,const Bounds& bounds,const NativeSample& n){
    if(!native_guest_actor::valid(host)||!host.sequence||!host.grant||!host.body.health||
       !std::isfinite(cfg.factor)||cfg.factor<=0.f||cfg.factor>1.f||!std::isfinite(cfg.box)||cfg.box<=0.f||cfg.box>3.1f||
       !std::isfinite(cfg.shift)||cfg.shift<0.f||cfg.shift>.2f||cfg.box<=cfg.shift||!std::isfinite(cfg.height)||
       cfg.height<.2f||cfg.height>=cfg.box||cfg.height!=cfg.factor*(cfg.box-cfg.shift))return {};
    const Vec3 foot{host.body.position[0]*.01f,host.body.position[1]*.01f,host.body.position[2]*.01f};
    const Vec3 eye{foot[0],foot[1]+cfg.height,foot[2]};
    const auto y=static_cast<float>(host.body.yaw*native_guest::orientation::rad),p=static_cast<float>(host.pitch*native_guest::orientation::rad);
    const float sy=std::sin(y),cy=std::cos(y),sp=std::sin(p),cp=std::cos(p);
    const Vec3 root{sy,0.f,cy},forward{sy*cp,sp,cy*cp},up{-sy*sp,cp,-cy*sp};
    if(!contains(bounds,foot)||!contains(bounds,eye)||!vectors_close(n.foot,foot)||!vectors_close(n.model_forward,root)||
       !vectors_close(n.camera,eye)||!contains(bounds,n.camera)||!vectors_close(n.direction,forward)||!vectors_close(n.top,up))return {};
    return CameraFrame{n.camera,n.direction,n.top}; // actual native readback, not desired pose
}
inline std::string local_model(std::string_view installed){return npc_scene::host_model(installed);}
}
