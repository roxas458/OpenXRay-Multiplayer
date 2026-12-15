#!/usr/bin/env python3
"""Opt-in local source integration; never rewrite upstream history."""
import pathlib
import subprocess
import sys
ROOT = pathlib.Path(__file__).resolve().parents[1]
ENGINE = ROOT / "engines" / "openxray16"
PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"
def main():
    if subprocess.check_output(["git","-C",str(ENGINE),"rev-parse","HEAD"],text=True).strip() != PIN:
        raise SystemExit("Unexpected OpenXRay revision")
    if subprocess.check_output(["git","-C",str(ENGINE),"status","--porcelain"],text=True).strip():
        raise SystemExit("OpenXRay working tree must be clean")
    level=ENGINE/"src/xrGame/Level.cpp"
    network=ENGINE/"src/xrGame/Level_network.cpp"
    cmake=ENGINE/"src/xrGame/CMakeLists.txt"
    door_header=ENGINE/"src/xrGame/PhysicObject.h"
    door_source=ENGINE/"src/xrGame/PhysicObject.cpp"
    actor_events=ENGINE/"src/xrGame/Actor_Events.cpp"
    game_object=ENGINE/"src/xrGame/GameObject.cpp"
    data=level.read_bytes()
    nl=b"\r\n" if b"\r\n" in data else b"\n"
    edits=[
        (b'#include "Actor.h"',b'#include "Actor.h"'+nl+b'#include "Inventory.h"'+nl+b'#include "oxrmp_visual_proxy.hpp"'+nl+b'#include "world_binding.hpp"'+nl+b'#include "native_inventory.hpp"'),
        (b'#include "pch_script.h"',b'#include "pch_script.h"'+nl+b'#include "oxrmp_native_bridge.hpp"'+nl+b'#include "xrEngine/CameraBase.h"'),
        (b"inherited::OnFrame();",b"inherited::OnFrame();"+nl+b'''    if (!GEnv.isDedicatedServer && bReady && GameID() == eGameIDSingle)
    {
        auto* actor = smart_cast<CActor*>(CurrentEntity());
        if (actor && actor->cam_Active())
        {
            const auto pos = actor->Position();
            const auto dir = actor->cam_Active()->Direction();
            const float p[] = {pos.x, pos.y, pos.z};
            const float d[] = {dir.x, dir.y, dir.z};
            const auto body = actor->XFORM().k;
            const auto state = actor->MovingState();
            const bool moving = (state & mcAnyMove) != 0;
            auto motion = oxrmp::Motion::idle;
            if (state & mcClimb) motion = oxrmp::Motion::climb;
            else if (state & (mcLanding | mcLanding2)) motion = oxrmp::Motion::landing;
            else if (state & mcFall) motion = oxrmp::Motion::fall;
            else if (state & mcJump) motion = oxrmp::Motion::jump;
            else if (state & mcCrouch) motion = moving ? oxrmp::Motion::crouch_walk : oxrmp::Motion::crouch_idle;
            else if (moving) {
                if (state & mcSprint) motion = oxrmp::Motion::sprint;
                else motion = isActorAccelerated(state, actor->IsZoomAimingMode()) ? oxrmp::Motion::run : oxrmp::Motion::walk;
            }
            auto direction = oxrmp::Direction::forward;
            if (state & mcBack) direction = oxrmp::Direction::backward;
            else if (!(state & mcFwd) && (state & mcLStrafe)) direction = oxrmp::Direction::left;
            else if (!(state & mcFwd) && (state & mcRStrafe)) direction = oxrmp::Direction::right;
            oxrmp::Equipment equipment{};
            const u16 slots[] = {OUTFIT_SLOT, HELMET_SLOT, BACKPACK_SLOT};
            for (unsigned index = 0; index < equipment.size(); ++index) {
                if (auto* item = actor->inventory().ItemFromSlot(slots[index])) {
                    const char* section = item->object().cNameSect().c_str();
                    if (section) equipment[index] = oxrmp::section_id(section);
                }
            }
            oxrmp::native::tick([](const char* s) { Msg("%s", s); }, name().c_str(), p, d, body.x, body.z, motion, direction, moving, actor->cNameVisual().c_str(), equipment, actor->GetfHealth());
            oxrmp::visual::update(actor->cNameVisual().c_str(), pos, motion, equipment);
            oxrmp::world_native::update(name().c_str(), actor->inventory());
            oxrmp::inventory_native::update(*actor, name().c_str());
        }
        else
        {
            oxrmp::world_native::clear();
            oxrmp::visual::clear();
            oxrmp::native::stop();
        }
    }
    else
    {
        oxrmp::world_native::clear();
        oxrmp::visual::clear();
        oxrmp::native::stop();
    }'''.replace(b"\n",nl)),
        (b"CLevel::~CLevel()"+nl+b"{",b"CLevel::~CLevel()"+nl+b"{"+nl+b"    oxrmp::world_native::clear();"+nl+b"    oxrmp::visual::clear();"+nl+b"    oxrmp::native::stop();"),
    ]
    for old,new in edits:
        if data.count(old)!=1: raise SystemExit("Unexpected Level.cpp context")
        data=data.replace(old,new,1)
    net=network.read_bytes()
    nn=b"\r\n" if b"\r\n" in net else b"\n"
    old=b"void CLevel::net_Stop()"+nn+b"{"
    if net.count(old)!=1 or net.count(b'#include "pch_script.h"')!=1:
        raise SystemExit("Unexpected Level_network.cpp context")
    net=net.replace(b'#include "pch_script.h"',b'#include "pch_script.h"'+nn+b'#include "oxrmp_visual_proxy.hpp"'+nn+b'#include "world_binding.hpp"',1)
    net=net.replace(old,old+nn+b"    oxrmp::world_native::clear();"+nn+b"    oxrmp::visual::clear();"+nn+b"    oxrmp::native::stop();",1)
    # Add a narrowly scoped animation endpoint API to the pinned engine class.
    dh=door_header.read_bytes()
    hn=b"\r\n" if b"\r\n" in dh else b"\n"
    old=b"    void anim_time_set(float time);"
    if dh.count(old)!=1: raise SystemExit("Unexpected PhysicObject.h context")
    dh=dh.replace(old,old+hn+b"    bool oxrmp_door_state(bool& forward);"+hn+b"    bool oxrmp_apply_door_state(bool forward);",1)
    ds=door_source.read_bytes()
    dn=b"\r\n" if b"\r\n" in ds else b"\n"
    old=b"void CPhysicObject::run_anim_forward()"
    if ds.count(old)!=1: raise SystemExit("Unexpected PhysicObject.cpp context")
    methods=b'''bool CPhysicObject::oxrmp_door_state(bool& forward)
{
    if (!m_anim_blend || !Visual() || !Visual()->dcast_PKinematics() || !PPhysicsShell()) return false;
    const float total=m_anim_blend->timeTotal, current=m_anim_blend->timeCurrent;
    if (!(total>0.f && total<=3600.f && current>=0.f && current<=total)) return false;
    // Only stable endpoints are representable by the current boolean wire state.
    if (current<=total*0.01f) { forward=false; return true; }
    if (current>=total*0.99f) { forward=true; return true; }
    return false;
}
bool CPhysicObject::oxrmp_apply_door_state(bool forward)
{
    if (!m_anim_blend || !Visual() || !Visual()->dcast_PKinematics() || !PPhysicsShell()) return false;
    const float total=m_anim_blend->timeTotal;
    if (!(total>0.f && total<=3600.f)) return false;
    bool current=false;
    if (oxrmp_door_state(current) && current==forward) return true;
    stop_anim();
    anim_time_set(forward?total:0.f);
    return oxrmp_door_state(current) && current==forward;
}
'''.replace(b"\n",dn)
    ds=ds.replace(old,methods+dn+old,1)
    # Observe successful ownership events without consuming or changing the packet.
    ae=actor_events.read_bytes()
    an=b"\r\n" if b"\r\n" in ae else b"\n"
    take=b"            inventory().Take(_GO, false, true);"
    drop=b"        if (!Obj->getDestroy() && inventory().DropItem(GO, just_before_destroy, dont_create_shell))"+an+b"        {"
    include=b'#include "Inventory.h"'
    if any(ae.count(key)!=1 for key in (take,drop,include)):
        raise SystemExit("Unexpected Actor_Events.cpp context")
    ae=ae.replace(include,include+an+b'#include "oxrmp_native_bridge.hpp"',1)
    ae=ae.replace(take,take+an+b'''            if (type == GE_OWNERSHIP_TAKE && Level().CurrentEntity() == this && oxrmp::native::native_inventory_enabled())
            {
                oxrmp::native::note_ownership(id);
                Msg("OXRMP: observed local ownership take item=%u", unsigned(id));
            }'''.replace(b"\n",an),1)
    ae=ae.replace(drop,drop+an+b'''            if (type == GE_OWNERSHIP_REJECT && Level().CurrentEntity() == this && oxrmp::native::native_inventory_enabled())
            {
                if (just_before_destroy) oxrmp::native::retire_native_item(id);
                else oxrmp::native::note_ownership(id);
                Msg("OXRMP: observed local ownership reject item=%u destroy=%d", unsigned(id), int(just_before_destroy));
            }'''.replace(b"\n",an),1)
    go=game_object.read_bytes()
    gn=b"\r\n" if b"\r\n" in go else b"\n"
    include=b'#include "GameObject.h"'
    destroy=b"void CGameObject::net_Destroy()"+gn+b"{"
    if go.count(include)!=1 or go.count(destroy)!=1:
        raise SystemExit("Unexpected GameObject.cpp context")
    go=go.replace(include,include+gn+b'#include "oxrmp_native_bridge.hpp"',1)
    go=go.replace(destroy,destroy+gn+b"    oxrmp::native::retire_native_item(ID());",1)
    cm=cmake.read_bytes()
    append=b"""
# OXRMP experimental integration (local overlay)
set(OXRMP_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(OXRMP_ENET ON CACHE BOOL "" FORCE)
set(OXRMP_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${OXRMP_ROOT}" "${CMAKE_BINARY_DIR}/oxrmp")
target_include_directories(xrGame PRIVATE "${OXRMP_ROOT}/adapters/openxray16")
target_link_libraries(xrGame PRIVATE oxrmp_net)
"""
    # xrGame is at engines/openxray16/src/xrGame; four parents reach project root.
    if not (ROOT/"third_party/enet/CMakeLists.txt").exists(): raise SystemExit("Initialize ENet first")
    # Use a unique include name to avoid colliding with an engine header.
    level.write_bytes(data)
    network.write_bytes(net)
    cmake.write_bytes(cm+append)
    door_header.write_bytes(dh)
    door_source.write_bytes(ds)
    actor_events.write_bytes(ae)
    game_object.write_bytes(go)
    print("Local overlay applied; build with upstream CMake instructions.")
if __name__=="__main__":
    main()
