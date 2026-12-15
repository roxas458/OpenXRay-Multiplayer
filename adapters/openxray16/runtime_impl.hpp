#pragma once
// Only Level.cpp includes this implementation. Level_network.cpp sees the API
// declarations, avoiding a second compilation of every engine-specific header.
#include "runtime_api.hpp"
#include "Actor.h"
#include "Inventory.h"
#include "inventory_item.h"
#include "xrServerEntities/inventory_space.h"
#include "Level.h"
#include "xrEngine/CameraBase.h"
#include "visual_proxy.hpp"
#include "world_binding.hpp"
#include "native_inventory.hpp"
namespace oxrmp::runtime {
namespace {
bool local_bound=false, faulted=false;
u16 local_id=u16(-1);
void clear_components() {
    world_native::clear();
    visual::clear();
}
}
void shutdown() noexcept {
    clear_components();
    native::stop();
    local_bound=false; faulted=false;
    local_id=u16(-1);
}
void frame(CActor* actor,const char* level) {
    if(!actor || !level || !*level || !actor->getReady() || actor->getDestroy() || !actor->cam_Active()) {
        shutdown(); return;
    }
    if(local_bound && local_id!=actor->ID()) shutdown();
    local_bound=true; local_id=actor->ID();
    if(faulted) return;
    try {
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
        oxrmp::native::tick([](const char* s) { Msg("%s", s); }, level, p, d, body.x, body.z, motion, direction, moving, actor->cNameVisual().c_str(), equipment, actor->GetfHealth());
        if(!native::session_ready()) { clear_components(); return; }
        oxrmp::visual::update(actor->cNameVisual().c_str(), pos, motion, equipment);
        oxrmp::world_native::update(level, actor->inventory());
        oxrmp::inventory_native::update(*actor, level);
    } catch(...) {
        Msg("OXRMP: native frame stopped after C++ exception; reload level to retry");
        clear_components();
        native::stop();
        faulted=true;
    }
}
}
