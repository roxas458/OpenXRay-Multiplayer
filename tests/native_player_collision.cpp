// Asset-free pinned xrODE integration test. The actual engine Actor.cpp hook
// separately instantiates constrain() with CPHMovementControl. Here an ODE
// body allows us to step and inspect the same solver-facing writes without
// pretending a CActor can be constructed outside a live level.
#include "player_collision.hpp"
#include <ode/ode.h>
#include <cstdio>
#include <vector>
namespace pc=oxrmp::player_collision;
namespace {
struct V {
    float x=0,y=0,z=0;
    V& set(float a,float b,float c) { x=a; y=b; z=c; return *this; }
};
struct Local {
    dBodyID body;
    bool bNonInteractiveMode=false;
    struct { float y1=0.f,y2=1.8f; } box;
    bool CharacterExist() const { return body!=nullptr; }
    float FootRadius() const { return .35f; }
    const auto& Box() const { return box; }
    void GetCharacterPosition(V& v) { auto p=dBodyGetPosition(body); v.set(p[0],p[1]-FootRadius(),p[2]); }
    void GetCharacterVelocity(V& v) { auto p=dBodyGetLinearVel(body); v.set(p[0],p[1],p[2]); }
    void SetPosition(const V& v) { dBodySetPosition(body,v.x,v.y+FootRadius(),v.z); }
    void SetVelocity(const V& v) { dBodySetLinearVel(body,v.x,v.y,v.z); }
};
struct View {
    std::uint64_t id; pc::Point position; oxrmp::Motion motion=oxrmp::Motion::idle;
    oxrmp::Direction direction=oxrmp::Direction::forward; std::uint16_t health=1000; double pose_age_s=0;
};
bool run(dWorldID world) {
    auto body=dBodyCreate(world); Local local{body,false,{}};
    dMass mass; dMassSetSphereTotal(&mass,80.f,.35f); dBodySetMass(body,&mass);
    const auto now=pc::Clock::now();
    pc::publish(std::vector<View>{{31,{0,0,0}}},4,world,body,now);
    auto f=pc::current(world,body);
    V from{-2,0,0},p{},v{};
    local.SetPosition(from); local.SetVelocity({80,0,0});
    dWorldStep(world,.05f); // passes all the way through without our solver response
    local.GetCharacterPosition(p); if (p.x<1.9f) return false;
    if (pc::constrain(f,4,from,local,now)!=31) return false;
    local.GetCharacterPosition(p); local.GetCharacterVelocity(v);
    if (p.x>-.699f || p.x<-.705f || v.x!=0.f) return false;
    for (unsigned i=0;i<20;++i) {
        local.GetCharacterPosition(from);
        local.SetVelocity({5,0,0}); // keep pushing into same remote
        dWorldStep(world,.02f);
        if (!pc::constrain(f,4,from,local,now)) return false;
        local.GetCharacterPosition(p);
        if (p.x>-.699f || p.x<-.705f) return false;
    }
    // Tear down the remote. The very same body/world can now cross freely.
    pc::clear(); f=pc::current(world,body); if (f) return false;
    local.SetVelocity({45,0,0}); dWorldStep(world,.05f);
    if (pc::constrain(f,4,p,local,now)) return false;
    local.GetCharacterPosition(p);
    return p.x>1.f;
}
}
int main() {
    auto world=dWorldCreate(); if (!world) return 1;
    dWorldSetGravity(world,0,0,0);
    const bool ok=run(world); dWorldDestroy(world);
    std::puts(ok?"native xrODE: body halted for 20 steps; disconnect restored movement":
        "native xrODE: movement contact FAILED");
    return ok?0:1;
}
