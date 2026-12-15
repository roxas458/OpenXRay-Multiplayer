#pragma once
// Experimental private IGameObject with a native collision form. It must not
// enter Objects, ALife, script binding, the scheduler, or the dynamic solver.
#include "PhysicsShellHolder.h"
#include "PHMovementControl.h"
#include <memory>
#include <cstdlib>
#include "xrEngine/xr_collide_form.h"
#include "xrEngine/IGame_Level.h"
#include "oxrmp/actor_bounds.hpp"
#include <cstdint>
namespace oxrmp::visual {
class NativeQueryBody final : public CPhysicsShellHolder {
    float height_=0.f, radius_=0.f;
    std::unique_ptr<CPHMovementControl> movement_;
    float movement_height_=0.f, movement_radius_=0.f;
public:
    NativeQueryBody() {
        setID(u16(-1)); // deliberately not an engine network object ID
        setLocal(false); setReady(false); setEnabled(false); setVisible(false);
        cName_set("oxrmp_private_query"); cNameSect_set("oxrmp_private_query");
        spatial.type=0;
    }
    // Allocate the native character controller only on explicit request. Do not
    // create a solver body or bind callbacks before ownership is validated.
    ~NativeQueryBody() override { movement_.reset(); }
    void update_movement(const ActorBounds& b) {
        const char* enabled=std::getenv("OXRMP_NATIVE_MOVEMENT");
        if(!enabled || enabled[0]!='1' || enabled[1]!='\0') { movement_.reset(); movement_height_=movement_radius_=0.f; return; }
        // Keep unverified native allocations inside the actual loaded level.
        Fvector pos; pos.set(b.feet[0],b.feet[1],b.feet[2]);
        if(!b.valid() || !g_pGameLevel || !g_pGameLevel->ObjectSpace.GetBoundingVolume().contains(pos)) {
            movement_.reset(); movement_height_=movement_radius_=0.f; return;
        }
        if(!movement_) {
            movement_=std::make_unique<CPHMovementControl>(this);
            movement_->AllocateCharacterObject(CPHMovementControl::ai);
            Msg("OXRMP: private movement controller allocated; solver inactive");
        }
        if(movement_height_!=b.height || movement_radius_!=b.radius) {
            Fbox box;
            box.set(-b.radius,0.f,-b.radius,b.radius,b.height,b.radius);
            movement_->SetBox(0,box);
            movement_->ActivateBox(0);
            movement_height_=b.height; movement_radius_=b.radius;
        }
        movement_->SetPosition(pos);
    }
    bool register_schedule() const override { return false; }
    bool IsVisibleForZones() override { return false; }
    bool UsedAI_Locations() override { return false; }
    bool net_Relevant() override { return false; }
    bool net_Spawn(CSE_Abstract*) override { return false; }
    void OnEvent(NET_Packet&,u16) override {}
    void update_shape(const ActorBounds& b,float yaw) {
        XFORM().rotateY(yaw);
        XFORM().c.set(b.feet[0],b.feet[1],b.feet[2]);
        update_movement(b);
        if(height_==b.height && radius_==b.radius && CForm) return;
        // A bounded chain of spheres approximates an upright capsule for queries.
        auto* shape=xr_new<CCF_Shape>(this);
        for(unsigned i=0;i<4;++i) {
            Fsphere sphere;
            sphere.P.set(0.f,b.radius+(b.height-2*b.radius)*float(i)/3.f,0.f);
            sphere.R=b.radius;
            shape->add_sphere(sphere);
        }
        shape->ComputeBounds();
        xr_delete(CForm); SetCForm(shape);
        height_=b.height; radius_=b.radius;
    }
    bool probe(const ActorBounds& b) {
        if(!CForm || !g_pGameLevel) return false;
        Fvector origin,down;
        origin.set(b.feet[0],b.feet[1]+b.height+0.5f,b.feet[2]);
        down.set(0.f,-1.f,0.f);
        collide::ray_defs ray(origin,down,b.height+1.f,CDB::OPT_ONLYNEAREST,collide::rqtShape);
        collide::rq_results result;
        // Explicit query of this private collision form, not a global spatial query.
        return g_pGameLevel->ObjectSpace.RayQuery(result,CForm,ray);
    }
};
}
