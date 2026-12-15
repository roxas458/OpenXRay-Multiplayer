#pragma once
#include "bridge.hpp"
#include "Actor.h"
#include "Inventory.h"
#include "inventory_item.h"
#include "xrEngine/IGame_Level.h"
#include <chrono>
#include <set>
#include <string_view>
#include <cmath>
namespace oxrmp::inventory_native {
inline std::uint64_t identity(const char* level,const char* name,const char* section) {
    if(!level || !name || !section) return 0;
    std::uint64_t result=14695981039346656037ull;
    for(const char* field:{level,name,section}) {
        std::string_view value(field);
        if(value.empty() || value.size()>160) return 0;
        for(unsigned char c:value) {
            if(c<33 || c>126) return 0;
            result^=c; result*=1099511628211ull;
        }
        result^=0; result*=1099511628211ull;
    }
    return result;
}
// Observe only the host's actual inventory and previously picked/dropped
// objects. Never send native ownership events or modify inventory lists.
inline void update(CActor& actor,const char* level) {
    if(!g_pGameLevel || !native::native_inventory_enabled() || !native::is_host()) return;
    using Clock=std::chrono::steady_clock;
    static std::uint64_t epoch=0;
    static Clock::time_point next{};
    const auto now=Clock::now();
    if(epoch!=native::connection_epoch()) { epoch=native::connection_epoch(); next={}; }
    if(now<next) return;
    next=now+std::chrono::milliseconds(500);
    std::set<std::uint16_t> owned,candidates;
    for(auto id:native::native_item_candidates()) candidates.insert(id);
    const auto& inventory=actor.inventory();
    if(inventory.m_all.size()>1024) return;
    for(const auto* item:inventory.m_all) {
        if(!item) continue;
        const auto id=item->object().ID();
        owned.insert(id);
        if(candidates.size()<1024) candidates.insert(id);
    }
    for(auto id:candidates) {
        auto* object=g_pGameLevel->Objects.net_Find(id);
        if(!object || object->getDestroy()) { native::retire_native_item(id); continue; }
        if(!object->getReady()) continue;
        auto* item=smart_cast<CInventoryItem*>(object);
        if(!item) { native::retire_native_item(id); continue; }
        NativeLocation where;
        if(object->H_Parent()==smart_cast<IGameObject*>(&actor) && owned.count(id)) where=NativeLocation::host_inventory;
        else if(!object->H_Parent() && !owned.count(id)) where=NativeLocation::ground;
        else { native::retire_native_item(id); continue; }
        const auto name=object->cName(),section=object->cNameSect();
        const auto key=identity(level,name.c_str(),section.c_str());
        const auto type=section.c_str()?section_id(section.c_str()):0;
        const float condition=item->GetCondition();
        if(!key || !type || !std::isfinite(condition)) continue;
        const auto quantized=static_cast<std::uint16_t>(std::lround((condition<0.f?0.f:condition>1.f?1.f:condition)*1000.f));
        native::observe_native_item(id,key,type,where,quantized);
    }
}
}
