#pragma once
#include "oxrmp/actor_bounds.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace oxrmp::player_collision {
using Point = std::array<float, 3>;
struct Hit {
    double time = 1.;
    Point normal{}; // points out of the peer
    std::uint64_t id = 0;
};
inline bool finite(const Point& p) noexcept {
    return std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]);
}

// Intersection of the open radial disc and the vertical open interval. Using
// BOTH entry/exit times (rather than just height at the endpoints) also covers
// jumping, walking under a crouched player and fast head-on crossings.
inline Hit sweep(const ActorBounds& from, const Point& to, const ActorBounds& peer, std::uint64_t id) noexcept {
    if (!id || !from.valid() || !peer.valid() || !finite(to)) return {};
    const auto& p = from.feet;
    const double x = double(p[0])-peer.feet[0], z = double(p[2])-peer.feet[2], y = double(p[1])-peer.feet[1];
    const double dx = double(to[0])-p[0], dy = double(to[1])-p[1], dz = double(to[2])-p[2];
    const double radius = double(from.radius)+peer.radius;
    const double radial = x*x+z*z-radius*radius, a = dx*dx+dz*dz, b = x*dx+z*dz;
    const double bottom = -double(from.height), top = double(peer.height);
    auto side = [&](double t) {
        const double nx=x+t*dx, nz=z+t*dz, len=std::hypot(nx,nz);
        return len>0. ? Point{float(nx/len),0.f,float(nz/len)} : Point{};
    };
    if (radial<0. && y>bottom && y<top) {
        // A remote pose can move into us. Never push the local actor, and never
        // trap exact co-spawns. Horizontal movement must start outward/tangent;
        // purely vertical movement may escape towards the nearer cap.
        if (a>0.) return b<0. ? Hit{0.,side(0.),id} : Hit{};
        if (!dy || (2.*y-bottom-top)*dy>=0.) return {};
        return {0.,{0.f,dy>0.?-1.f:1.f,0.f},id};
    }
    double he=-1.e100, hx=1.e100, ve=-1.e100, vx=1.e100;
    if (a==0.) {
        if (radial>=0.) return {};
    } else {
        const double d=b*b-a*radial;
        if (!(d>0.)) return {}; // grazing along a tangent never penetrates
        const double root=std::sqrt(d);
        he=(-b-root)/a; hx=(-b+root)/a;
    }
    if (dy==0.) {
        if (y<=bottom || y>=top) return {};
    } else {
        ve=(bottom-y)/dy; vx=(top-y)/dy;
        if (ve>vx) std::swap(ve,vx);
    }
    const double t=std::max(0.,std::max(he,ve));
    if (!(t<std::min(1.,std::min(hx,vx)))) return {};
    return {t, ve>he ? Point{0.f,dy>0.?-1.f:1.f,0.f} : side(t),id};
}

inline Point truncate(const Point& p, const Point& q, double t) noexcept {
    const double dx=double(q[0])-p[0], dy=double(q[1])-p[1], dz=double(q[2])-p[2];
    const double len=std::sqrt(dx*dx+dy*dy+dz*dz);
    const double k=len>0. ? std::max(0.,t-0.001/len) : 0.;
    return {float(p[0]+k*dx),float(p[1]+k*dy),float(p[2]+k*dz)};
}
inline Point outward_velocity(Point v, const Point& n) noexcept {
    const double along=double(v[0])*n[0]+double(v[1])*n[1]+double(v[2])*n[2];
    if (along<0.) for (unsigned i=0;i<3;++i) v[i]=float(v[i]-along*n[i]);
    return v;
}
}
