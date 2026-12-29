#pragma once
#include <array>
#include <cstdint>
#include <cmath>
#include <limits>
#include <optional>
#include <algorithm>
namespace oxrmp::managed_ai_attention {
using Vec=std::array<double,3>;
enum class Purpose {hostile_action,stock_sight};
struct IdleFacts {
    bool host{},exact_npc{},free_idle{},no_enemy{},no_script{},no_conversation{},hostile{},exact_body{},nonhostile{},primary_visible{};
};
inline bool eligible(const IdleFacts& f,Purpose purpose=Purpose::hostile_action){
    // Stock actor0 retains its actual selected/visible sight path. Both
    // supported guest extensions run only when that stock path is free.
    if(f.primary_visible)return false;
    const bool relation=(f.hostile&&!f.nonhostile)||(purpose==Purpose::stock_sight&&f.nonhostile&&!f.hostile);
    return f.host&&f.exact_npc&&f.free_idle&&f.no_enemy&&f.no_script&&f.no_conversation&&relation&&f.exact_body;
}
// A retained paid-contact hint is not an ordinary enemy. Outside the
// original short contact window, only the exact nonzero live native stock
// hit revision permits the hint. A Hitted substate without that receipt
// must stay entirely stock, even if a different companion is visible.
inline constexpr bool same_paid_hit(std::uint64_t actual,std::uint64_t confirmed)noexcept{return actual&&actual==confirmed;}
inline constexpr bool paid_contact_current(bool short_window,std::uint64_t actual,std::uint64_t confirmed)noexcept{
    return short_window||same_paid_hit(actual,confirmed);
}
inline constexpr bool paid_hit_reaction(bool has_hit,bool hitted_substate,std::uint64_t actual,std::uint64_t confirmed)noexcept{
    return has_hit?same_paid_hit(actual,confirmed):!hitted_substate;
}
struct View {
    Vec eye,forward;double fov_degrees,range;
    // Actual visual-memory edge range (stock linear angular falloff). No
    // supplied edge range preserves the legacy constant-range pure fixture.
    std::optional<double> edge_range{};
    double cap=24.;
};
struct Ray {Vec origin,direction;double distance,range;};
// A point has already passed exact local native visibility. Compare only
// these actual observations, never a peer coordinate, slot or packet order.
// Hostility is preferred to an ordinary friendly glance at the same NPC.
using MemberSight=std::array<std::uint64_t,2>;
struct SightRank {MemberSight member{};double squared{};bool hostile{};};
inline bool valid(const SightRank& r){return r.member!=MemberSight{}&&std::isfinite(r.squared)&&r.squared>0.&&r.squared<=26.*26.;}
inline bool better(const SightRank& candidate,const SightRank& selected){
    if(!valid(candidate))return false;
    if(!valid(selected))return true;
    if(candidate.hostile!=selected.hostile)return candidate.hostile;
    if(candidate.squared!=selected.squared)return candidate.squared<selected.squared;
    return candidate.member<selected.member;
}
inline bool finite(const Vec& v){return std::all_of(v.begin(),v.end(),[](double x){return std::isfinite(x)&&std::abs(x)<1000000.;});}
inline std::optional<Ray> cone(const View& v,const Vec& center,double radius){
    if(!finite(v.eye)||!finite(v.forward)||!finite(center)||!std::isfinite(v.fov_degrees)||v.fov_degrees<=0||v.fov_degrees>=180||
       !std::isfinite(v.range)||v.range<=0||!std::isfinite(v.cap)||v.cap<=0||!std::isfinite(radius)||radius<=0||radius>3)return {};
    Vec d{};double squared=0.,forward2=0.,dot=0.;for(unsigned i=0;i<3;++i){d[i]=center[i]-v.eye[i];squared+=d[i]*d[i];forward2+=v.forward[i]*v.forward[i];dot+=d[i]*v.forward[i];}
    const auto distance=std::sqrt(squared);if(distance<=radius+.05||forward2<.99||forward2>1.01)return {};
    constexpr double pi=3.14159265358979323846;
    const auto half_fov=v.fov_degrees*pi/360.;
    const auto cosine=dot/(distance*std::sqrt(forward2));
    if(cosine<std::cos(half_fov))return {};
    double allowed=v.range;
    if(v.edge_range){
        if(!std::isfinite(*v.edge_range)||*v.edge_range<0||*v.edge_range>v.range)return {};
        const auto angle=std::acos((std::max)(-1.,(std::min)(1.,cosine)));
        // Same angular falloff as native CVisualMemoryManager. Keep the
        // private geometric observation conservative: no actual memory
        // enrollment, light/velocity timer or guessed visibility history.
        allowed=(1.-angle/half_fov)*(v.range-*v.edge_range)+*v.edge_range;
    }
    allowed=(std::min)(allowed,(std::min)(v.cap,24.));
    if(distance>allowed)return {};
    for(auto& x:d)x/=distance;
    return Ray{v.eye,d,distance,(std::min)(allowed,distance+radius)};
}
// Pure eligibility and geometry only; the engine supplies the actual CForm
// intersection and ordinary-world obstruction test. No hit or target is
// synthesized from a radius, guessed location or network coordinate.
template<class ActualIntersection,class ActualBlocked>
std::optional<Vec> observe(const IdleFacts& facts,const View& view,const Vec& center,double radius,ActualIntersection intersect,ActualBlocked blocked,Purpose purpose=Purpose::hostile_action){
    if(!eligible(facts,purpose))return {};
    const auto ray=cone(view,center,radius);if(!ray)return {};
    const auto hit=intersect(*ray);
    if(!hit||!std::isfinite(*hit)||*hit<=.05||*hit<ray->distance-radius-.05||*hit>ray->range||blocked(*ray,*hit))return {};
    Vec point{};for(unsigned i=0;i<3;++i)point[i]=ray->origin[i]+ray->direction[i]* *hit;
    return finite(point)?std::optional<Vec>(point):std::nullopt;
}
}
