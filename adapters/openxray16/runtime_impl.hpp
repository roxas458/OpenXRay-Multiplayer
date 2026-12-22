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
#include "campaign_native.hpp"
#include "native_inventory.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
namespace oxrmp::runtime {
namespace {
bool local_bound=false, faulted=false;
u16 local_id=u16(-1);
using FrameClock=std::chrono::steady_clock;
FrameClock::time_point last_valid{}, last_frame_report{}, last_visual_error{};
bool background_override=false;
unsigned frames=0;
bool playtest_enabled() {
    const char* mode=std::getenv("OXRMP_MODE");
    return mode && (std::strcmp(mode,"host")==0 || std::strcmp(mode,"client")==0);
}
void diagnostic(const char* line) {
    Msg("%s",line);
    // Independent per-launch file, even if both copies share engine log paths.
    try {
        if(const char* path=std::getenv("OXRMP_DIAGNOSTIC_LOG")) {
            std::ofstream out(path,std::ios::app);
            if(out) out << line << '\n';
        }
    } catch(...) {}
}
void clear_components() {
    campaign_native::clear();
    world_native::clear();
    visual::clear();
}
}
void campaign_destroyed(std::uint16_t id) noexcept { campaign_native::destroyed(id); }
void draw_campaign() { campaign_native::draw(); }
void shutdown() noexcept {
    if(local_bound) diagnostic("OXRMP: level runtime shutdown");
    clear_components();
    native::stop();
    if(background_override) {
        psDeviceFlags.set(rsAlwaysActive,false);
        background_override=false;
    }
    local_bound=false; faulted=false;
    local_id=u16(-1); last_valid={}; last_frame_report={}; last_visual_error={}; frames=0;
}
void frame(CActor* actor,const char* level) {
    if(!playtest_enabled()) return;
    const auto now=FrameClock::now();
    if(faulted) return;
    if(!level || !*level) { shutdown(); return; }
    if(!actor || !actor->getReady() || actor->getDestroy()) {
        if(now-last_frame_report>=std::chrono::seconds(2)) {
            diagnostic("OXRMP: frame waiting for ready local actor");
            last_frame_report=now;
        }
        // Do not tear down the transport for a single transient invalid frame.
        if(local_bound && now-last_valid>=std::chrono::seconds(3)) shutdown();
        else if(local_bound) {
            const auto epoch=native::connection_epoch();
            native::tick(diagnostic,level,nullptr,nullptr,0.f,0.f,Motion::idle,Direction::forward,false,nullptr,Equipment{},0.f);
            if(!native::session_ready() || epoch!=native::connection_epoch()) clear_components();
        }
        return;
    }
    if(local_bound && local_id!=actor->ID()) shutdown();
    if(!local_bound) {
        diagnostic("OXRMP: level runtime bound to local actor");
        if(!psDeviceFlags.test(rsAlwaysActive)) {
            psDeviceFlags.set(rsAlwaysActive,true);
            background_override=true;
        }
    }
    local_bound=true; local_id=actor->ID(); last_valid=now; ++frames;
    if(now-last_frame_report>=std::chrono::seconds(2)) {
        char status[256];
        std::snprintf(status,sizeof status,"OXRMP: frame heartbeat level=%s frames=%u focused=%d active=%d paused=%d always_active=%d",
            level,frames,int(Device.b_is_InFocus),int(Device.b_is_Active),int(Device.Paused()),int(psDeviceFlags.test(rsAlwaysActive)));
        diagnostic(status); frames=0; last_frame_report=now;
    }
    try {
        const auto pos = actor->Position();
        // Camera can be transiently unavailable; use local actor orientation instead.
        auto dir = actor->cam_Active()?actor->cam_Active()->Direction():actor->XFORM().k;
        if(!std::isfinite(dir.x) || !std::isfinite(dir.y) || !std::isfinite(dir.z) ||
            double(dir.x)*dir.x+double(dir.y)*dir.y+double(dir.z)*dir.z<0.0001)
            dir=actor->XFORM().k;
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
        oxrmp::native::tick(diagnostic, level, p, d, body.x, body.z, motion, direction, moving, actor->cNameVisual().c_str(), equipment, actor->GetfHealth());
        if(!native::session_ready()) { clear_components(); return; }
        // Presentation failure must not stop transport or discard session state.
        try {
            const auto base_outfit=actor->GetDefaultVisualOutfit();
            oxrmp::visual::update(actor->cNameVisual().c_str(), base_outfit.c_str(), pos, motion, equipment);
        } catch(...) {
            if(now-last_visual_error>=std::chrono::seconds(2)) {
                diagnostic("OXRMP: visual update exception; transport retained");
                last_visual_error=now;
            }
            visual::clear();
        }
        try { campaign_native::update(*actor); }
        catch(...) {
            // Failure in the optional observer must not stop co-op or reseed incarnation IDs mid-session.
            campaign_native::state().enabled=false;
            std::atomic_store(&campaign_native::display(),std::shared_ptr<const campaign_view::Lines>{});
            diagnostic("OXRMP: campaign observer disabled for this session; player transport retained");
        }
        oxrmp::world_native::update(level, actor->inventory());
        oxrmp::inventory_native::update(*actor, level);
    } catch(...) {
        diagnostic("OXRMP: native frame stopped after C++ exception; reload level to retry");
        clear_components();
        native::stop();
        faulted=true;
    }
}
}
