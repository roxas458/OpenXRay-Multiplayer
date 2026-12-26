#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace oxrmp::managed_zone_geometry {
// Value-only proof of the complete original shape list. It never performs
// collision detection or calculates a hit: the stock CCF_Shape and Actor
// contact/zone Power routines still own those decisions.
constexpr std::size_t max_parts=16;
using Matrix=std::array<float,16>;
using Sphere=std::array<float,4>;
inline bool finite_value(float v)noexcept{return std::isfinite(v)&&std::abs(v)<=1000000.f;}
inline bool valid_sphere(const Sphere& v)noexcept{
    return finite_value(v[0])&&finite_value(v[1])&&finite_value(v[2])&&finite_value(v[3])&&v[3]>0.f&&v[3]<=1000.f;
}
inline bool valid_matrix(const Matrix& m)noexcept{
    for(auto v:m)if(!finite_value(v))return false;
    if(m[3]!=0.f||m[7]!=0.f||m[11]!=0.f||m[15]!=1.f)return false;
    // The pinned stock Contact/prepare code builds six oriented planes
    // from these transformed corners. Reject reflected/collapsed/nearly
    // collinear boxes, not an invented containment or falloff formula.
    const double a=m[0],b=m[1],c=m[2],d=m[4],e=m[5],f=m[6],g=m[8],h=m[9],i=m[10];
    const double norm=std::sqrt((a*a+b*b+c*c)*(d*d+e*e+f*f)*(g*g+h*h+i*i));
    const double det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
    return std::isfinite(norm)&&std::isfinite(det)&&norm>0.&&det>1.e-7&&det/norm>1.e-4;
}
enum class Shape:std::uint8_t {sphere=0,box=1};
struct Part {
    Shape kind{Shape::sphere};Matrix values{};
    bool operator==(const Part& b)const noexcept{return kind==b.kind&&values==b.values;}
};
inline std::optional<Part> sphere(const Sphere& v)noexcept{
    if(!valid_sphere(v))return {};
    Part p;for(std::size_t n=0;n<v.size();++n)p.values[n]=v[n];return p;
}
inline std::optional<Part> box(const Matrix& m)noexcept{
    if(!valid_matrix(m))return {};
    return Part{Shape::box,m};
}
inline bool valid(const Part& p)noexcept{
    if(p.kind==Shape::box)return valid_matrix(p.values);
    if(p.kind!=Shape::sphere)return false;
    const Sphere v{p.values[0],p.values[1],p.values[2],p.values[3]};
    const auto canonical=sphere(v);return canonical&&*canonical==p;
}
struct Geometry {
    Matrix world{};Sphere bounds{};float radius{};std::uint8_t count{};std::array<Part,max_parts> parts{};
    bool operator==(const Geometry& b)const noexcept{
        return world==b.world&&bounds==b.bounds&&radius==b.radius&&count==b.count&&parts==b.parts;
    }
};
inline bool valid(const Geometry& g)noexcept{
    if(!g.count||g.count>max_parts||!valid_matrix(g.world)||!valid_sphere(g.bounds)||g.radius!=g.bounds[3])return false;
    for(std::size_t n=0;n<g.count;++n)if(!valid(g.parts[n]))return false;
    for(std::size_t n=g.count;n<g.parts.size();++n)if(!(g.parts[n]==Part{}))return false;
    return true;
}
// Exact pinned CRadioactiveZone::nearest_shape_radius: one native shape
// uses the stock bound; more than one reads the FIRST sphere's radius.
// A mixed list with a first box would reinterpret the union in stock code;
// refuse that unsupported case instead of guessing a nearest radius.
inline std::optional<float> radio_radius(const Geometry& g)noexcept{
    if(!valid(g))return {};
    if(g.count==1)return g.radius;
    if(g.parts[0].kind!=Shape::sphere)return {};
    return g.parts[0].values[3];
}
}
