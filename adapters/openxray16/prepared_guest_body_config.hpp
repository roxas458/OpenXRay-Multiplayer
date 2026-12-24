#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>

namespace oxrmp::guest_actor::body_config {
// This is a read-only capture of the installed stock actor section. No
// transport fields, arbitrary actor section, body creation or world proof.
using Vec3=std::array<float,3>;
struct Box {
    Vec3 center{},half{},minimum{},maximum{}; // half is the unshifted LTX value
    bool operator==(const Box& b)const noexcept{return std::tie(center,half,minimum,maximum)==std::tie(b.center,b.half,b.minimum,b.maximum);}
};
struct Config {
    std::array<Box,3> boxes{};
    float camera_collision_shift{},mass{},crash_min{},crash_max{},air_control{},jump_speed{};
    std::optional<float> collision_damage_factor;
    std::array<std::optional<float>,3> restrictor_radius{}; // stalker, small stalker, medium monster
    std::string material_name;
    Vec3 standing_size()const noexcept{
        const auto& b=boxes[0];return {b.maximum[0]-b.minimum[0],b.maximum[1]-b.minimum[1],b.maximum[2]-b.minimum[2]};
    }
    float standing_radius()const noexcept{const auto size=standing_size();return std::min(size[0],size[2])/2.f;}
    float standing_height()const noexcept{return standing_size()[1];}
    bool operator==(const Config& b)const noexcept{
        return std::tie(boxes,camera_collision_shift,mass,crash_min,crash_max,air_control,jump_speed,collision_damage_factor,restrictor_radius,material_name)==
            std::tie(b.boxes,b.camera_collision_shift,b.mass,b.crash_min,b.crash_max,b.air_control,b.jump_speed,b.collision_damage_factor,b.restrictor_radius,b.material_name);
    }
    bool operator!=(const Config& b)const noexcept{return !(*this==b);}
};
namespace detail {
inline bool finite_in(float x,float low,float high)noexcept{return std::isfinite(x)&&x>=low&&x<=high;}
inline const char* space(const char* x)noexcept{while(*x==' '||*x=='\t'||*x=='\r'||*x=='\n')++x;return x;}
inline bool bounded_text(std::string_view s)noexcept{return !s.empty()&&s.size()<=128&&s.find('\0')==std::string_view::npos;}
inline std::optional<float> scalar(std::string_view s){
    if(!bounded_text(s))return {};
    // Match stock CInifile::r_float's atof(double) then float conversion,
    // while rejecting truncated tokens, nonfinite values and trailing junk.
    const std::string local(s);const char* start=local.c_str();char* end=nullptr;
    const double n=std::strtod(start,&end);
    if(end==start||*space(end)||!std::isfinite(n)||std::abs(n)>std::numeric_limits<float>::max())return {};
    const float value=static_cast<float>(n);return std::isfinite(value)?std::optional<float>(value):std::nullopt;
}
inline std::optional<Vec3> vector(std::string_view s){
    if(!bounded_text(s))return {};
    const std::string local(s);const char* at=local.c_str();Vec3 ret{};
    // Stock r_fvector3 scans "%f,%f,%f". A space before a comma is not
    // allowed by that literal, and the complete three tokens must parse.
    for(std::size_t n=0;n<ret.size();++n){
        char* end=nullptr;const float value=std::strtof(at,&end);
        if(end==at||!std::isfinite(value))return {};
        ret[n]=value;at=end;
        if(n+1<ret.size()){if(*at!=',')return {}; ++at;}
    }
    return *space(at)?std::nullopt:std::optional<Vec3>(ret);
}
inline bool actor_restrictor(std::string_view value)noexcept{
    constexpr std::string_view allowed="actor";
    if(value.size()!=allowed.size())return false;
    for(std::size_t i=0;i<allowed.size();++i){char c=value[i];if(c>='A'&&c<='Z')c=static_cast<char>(c-'A'+'a');if(c!=allowed[i])return false;}
    return true;
}
inline bool material_key(std::string_view name)noexcept{
    if(!bounded_text(name))return false;
    for(unsigned char c:name)if(c<0x20||c==0x7f)return false;
    return true;
}
}
// Reader accepts only these literal local LTX key names. A legacy optional
// value absent in [actor] is represented as nullopt; caller preserves and
// verifies the genuine stock controller default instead of inventing one.
template<class Read>std::optional<Config> read_actor(Read&& read,float camera_shift){
    using detail::finite_in;
    if(!finite_in(camera_shift,0.f,.2f))return {};
    Config out;out.camera_collision_shift=camera_shift;
    constexpr const char* centers[]={"ph_box0_center","ph_box1_center","ph_box2_center"};
    constexpr const char* sizes[]={"ph_box0_size","ph_box1_size","ph_box2_size"};
    for(std::size_t n=0;n<out.boxes.size();++n){
        const auto ctext=read(centers[n]),stext=read(sizes[n]);if(!ctext||!stext)return {};
        const auto center=detail::vector(*ctext),half=detail::vector(*stext);if(!center||!half)return {};
        auto& b=out.boxes[n];b.center=*center;b.half=*half;
        for(std::size_t k=0;k<3;++k){
            if(!finite_in(b.center[k],-2.f,2.f)||!finite_in(b.half[k],.05f,k==1?1.5f:1.f))return {};
            const float grown=b.half[k]+(k==1?camera_shift/2.f:0.f); // stock CActor::set_box
            b.minimum[k]=b.center[k]-grown;b.maximum[k]=b.center[k]+grown;
        }
    }
    if(out.standing_height()<2.f*out.standing_radius())return {}; // never shrink a standing body to fit
    auto required=[&](const char* key,float low,float high,float& target){
        const auto raw=read(key);if(!raw)return false;
        const auto value=detail::scalar(*raw);if(!value||!finite_in(*value,low,high))return false;
        target=*value;return true;
    };
    auto optional=[&](const char* key,float low,float high,std::optional<float>& target){
        const auto raw=read(key);if(!raw)return true;
        const auto value=detail::scalar(*raw);if(!value||!finite_in(*value,low,high))return false;
        target=*value;return true;
    };
    if(!required("ph_mass",1.f,500.f,out.mass)||!required("ph_crash_speed_min",.01f,1000.f,out.crash_min)||
       !required("ph_crash_speed_max",out.crash_min,1000.f,out.crash_max)||!required("air_control_param",0.f,1.f,out.air_control)||
       !required("jump_speed",.01f,20.f,out.jump_speed)||!optional("ph_collision_damage_factor",0.f,1.f,out.collision_damage_factor))return {};
    if(const auto role=read("actor_restrictor");role&&!detail::actor_restrictor(*role))return {};
    constexpr const char* restrictors[]={"stalker_restrictor_radius","stalker_small_restrictor_radius","medium_monster_restrictor_radius"};
    for(std::size_t n=0;n<out.restrictor_radius.size();++n)if(!optional(restrictors[n],.01f,3.f,out.restrictor_radius[n]))return {};
    const auto material=read("material");if(!material||!detail::material_key(*material))return {};
    out.material_name=*material;
    return out;
}
// Only the standing collider's exterior bounding envelope. This is NOT a
// CFORM clearance/capsule collision proof; the actual native owner must check
// local geometry at the exact host-approved foot before body registration.
inline bool standing_fits_bounds(const Config& c,const Vec3& foot,const Vec3& lo,const Vec3& hi)noexcept{
    const float r=c.standing_radius(),h=c.standing_height();
    if(!detail::finite_in(r,.05f,1.f)||!detail::finite_in(h,2.f*r,3.2f))return false;
    for(std::size_t i=0;i<3;++i)if(!detail::finite_in(foot[i],-100000.f,100000.f)||
        !detail::finite_in(lo[i],-100000.f,100000.f)||!detail::finite_in(hi[i],-100000.f,100000.f)||lo[i]>=hi[i])return false;
    return foot[0]-r>=lo[0]&&foot[0]+r<=hi[0]&&foot[2]-r>=lo[2]&&foot[2]+r<=hi[2]&&foot[1]>=lo[1]&&foot[1]+h<=hi[1];
}
}
