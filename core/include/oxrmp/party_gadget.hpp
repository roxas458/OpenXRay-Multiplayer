#pragma once
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include "oxrmp/appearance.hpp"
#include <array>
#include <cmath>
#include <tuple>
#include <optional>
#include <string_view>

namespace oxrmp::party_gadget {
// Exact observed stock visual, installed rig and authored relative mount.
// No native IDs, paths, arbitrary matrices, item activation or gameplay.
struct Mount {
    std::uint64_t section{},model{},rig{},offset{};std::uint8_t bone{};
    bool present()const noexcept{return section!=0;}
    bool operator==(const Mount& m)const noexcept{return std::tie(section,model,rig,offset,bone)==std::tie(m.section,m.model,m.rig,m.offset,m.bone);}
    bool operator!=(const Mount& m)const noexcept{return !(*this==m);}
};
struct Torch {
    Mount item;bool on{};std::array<std::int16_t,3> beam{}; // actual stock emitter direction; zero means unavailable
    bool has_beam()const noexcept{return beam!=std::array<std::int16_t,3>{};}
    bool operator==(const Torch& t)const noexcept{return item==t.item&&on==t.on&&beam==t.beam;}
};
struct Host {
    Mount detector;Torch torch;
    bool known()const noexcept{return detector.present()||torch.item.present();}
    bool operator==(const Host& h)const noexcept{return detector==h.detector&&torch==h.torch;}
};
inline bool valid(const Mount& m){return m.present()?m.model&&m.rig&&m.offset&&m.bone<64:!m.model&&!m.rig&&!m.offset&&!m.bone;}
// Host singleton may use every original authored CoP detector. Private
// managed guest custody currently provisions only the Echo; its existing
// signed companion row deliberately retains the smaller allowlist.
inline bool host_detector_section(std::uint64_t section){
    return section==section_id("detector_simple")||section==section_id("detector_advanced")||
        section==section_id("detector_elite")||section==section_id("detector_scientific");
}
inline bool host_detector_class(std::uint64_t section,std::string_view cls){
    while(!cls.empty()&&cls.back()==' ')cls.remove_suffix(1);
    if(section==section_id("detector_simple"))return cls=="DET_SIMP"||cls=="D_SIMDET";
    if(section==section_id("detector_advanced"))return cls=="DET_ADVA"||cls=="D_ADVANC";
    if(section==section_id("detector_elite"))return cls=="DET_ELIT"||cls=="D_ELITE";
    if(section==section_id("detector_scientific"))return cls=="DET_SCIE"||cls=="D_SCIENT";
    return false;
}
inline bool detector(const Mount& m){return valid(m)&&(!m.present()||m.section==section_id("detector_simple"));}
inline bool host_detector(const Mount& m){return valid(m)&&(!m.present()||host_detector_section(m.section));}
inline bool valid_beam(const std::array<std::int16_t,3>& beam){
    double v=0;for(auto x:beam){if(x< -10000||x>10000)return false;v+=double(x)*x;}
    return v>=99960000.&&v<=100040000.;
}
inline bool valid(const Torch& t){
    if(!valid(t.item)||(!t.item.present()&&(t.on||t.has_beam()))||
       (t.item.present()&&t.item.section!=section_id("device_torch"))||(!t.on&&t.has_beam()))return false;
    return !t.has_beam()||valid_beam(t.beam);
}
inline bool valid(const Host& h){return host_detector(h.detector)&&valid(h.torch);}
inline std::optional<std::array<std::int16_t,3>> capture_beam(const std::array<float,3>& v){
    double n=0;for(auto f:v){if(!std::isfinite(f)||std::abs(f)>1.0001f)return {};n+=double(f)*f;}
    if(n<.999||n>1.001)return {};
    std::array<std::int16_t,3> q{};for(unsigned i=0;i<3;++i)q[i]=std::int16_t(std::lround(v[i]*10000.f));
    return valid_beam(q)?std::optional<std::array<std::int16_t,3>>(q):std::nullopt;
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t mount_width=33,torch_width=mount_width+1+6,host_width=mount_width+torch_width;
inline void mount_put(Bytes& out,const Mount& m){
    for(auto x:{m.section,m.model,m.rig,m.offset})c::put(out,x,8);
    out.push_back(m.bone);
}
inline std::optional<Mount> mount_get(c::Reader& r){
    if(r.n<mount_width)return {};
    Mount m{r.get(8),r.get(8),r.get(8),r.get(8),std::uint8_t(r.get(1))};
    return valid(m)?std::optional<Mount>(m):std::nullopt;
}
inline void host_put(Bytes& out,const Host& h){
    mount_put(out,h.detector);mount_put(out,h.torch.item);out.push_back(h.torch.on?1u:0u);
    for(auto x:h.torch.beam)c::put(out,std::uint16_t(x),2);
}
inline std::optional<Host> host_get(c::Reader& r){
    if(r.n<host_width)return {};
    const auto d=mount_get(r),t=mount_get(r);const auto on=r.get(1);
    if(!d||!t||on>1)return {};
    Host h{*d,{*t,on!=0,{}}};
    for(auto& q:h.torch.beam){const auto x=r.get(2);q=std::int16_t(x<=32767?int(x):int(x)-65536);}
    return valid(h)?std::optional<Host>(h):std::nullopt;
}
}
}
