#pragma once
#include "bridge.hpp"
#include "Actor.h"
#include "Inventory.h"
#include "inventory_item.h"
#include "xrEngine/IGame_Level.h"
#include "Level.h"
#include "xrServer_Objects_ALife_All.h"
#include "xrAICore/Navigation/ai_object_location.h"
#include "xrAICore/Navigation/ai_object_location_impl.h"
#include "ai_space.h"
#include "xrAICore/Navigation/level_graph.h"
#include <cstdlib>
#include <map>
#include <string>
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
inline constexpr const char* test_name="oxrmp_test_native_item";
inline bool ground_position(const IGameObject& object,std::array<std::int32_t,3>& result) {
    const auto p=object.Position();
    const float values[]={p.x,p.y,p.z};
    for(unsigned i=0;i<3;++i) {
        if(!std::isfinite(values[i]) || std::abs(values[i])>1000000.f) return false;
        result[i]=static_cast<std::int32_t>(std::lround(double(values[i])*100));
    }
    return true;
}
inline void spawn_test_item(CActor& actor) {
    // Explicit, local host-only request. At most one attempt per process;
    // never spawn in response to a packet, an item snapshot or a reconnect.
    static bool attempted=false;
    const char* section=std::getenv("OXRMP_SPAWN_TEST_SECTION");
    if(attempted || !section || !*section || !native::is_host() || !actor.getReady() || !actor.g_Alive()) return;
    attempted=true;
    if(!section_id(section) || !pSettings->section_exist(section) || !pSettings->line_exist(section,"class")
       || (pSettings->line_exist(section,"quest_item") && pSettings->r_bool(section,"quest_item"))) {
        Msg("OXRMP: test spawn refused: invalid or quest section"); return;
    }
    for(u32 i=0;i<g_pGameLevel->Objects.o_count();++i) {
        auto* object=g_pGameLevel->Objects.o_get_by_iterator(i);
        if(object && object->cName().c_str() && std::string_view(object->cName().c_str())==test_name) {
            Msg("OXRMP: existing test item found; spawn skipped"); return;
        }
    }
    if(!ai().get_level_graph()) return;
    const auto vertex=actor.ai_location().level_vertex_id();
    if(!ai().level_graph().valid_vertex_id(vertex)) return;
    const auto pos=actor.Position();
    auto* entity=Level().spawn_item(section,pos,vertex,u16(-1),true);
    if(!entity) return;
    auto* inventory_item=smart_cast<CSE_ALifeInventoryItem*>(entity);
    if(!inventory_item) { F_entity_Destroy(entity); Msg("OXRMP: test spawn refused: not an inventory entity"); return; }
    entity->set_name_replace(test_name);
    NET_Packet packet;
    entity->Spawn_Write(packet,TRUE);
    Level().Send(packet,net_flags(TRUE));
    F_entity_Destroy(entity);
    Msg("OXRMP: requested one tagged native test item; awaiting engine spawn");
}
inline void compare_client(const char* level) {
    const auto host=native::native_item_snapshots();
    std::vector<LocalItemIdentity> local;
    for(u32 i=0;i<g_pGameLevel->Objects.o_count();++i) {
        auto* object=g_pGameLevel->Objects.o_get_by_iterator(i);
        if(!object || !object->getReady() || object->getDestroy() || !smart_cast<CInventoryItem*>(object)) continue;
        const auto name=object->cName(),section=object->cNameSect();
        const auto key=identity(level,name.c_str(),section.c_str());
        const auto type=section.c_str()?section_id(section.c_str()):0;
        if(key && type) local.push_back({object->ID(),key,type});
        if(local.size()>4096) return; // do not infer unique matches from a truncated scan
    }
    struct Comparison { std::uint32_t revision; std::uint16_t local; bool condition_equal; };
    static std::uint64_t epoch=0;
    static std::map<std::uint64_t,Comparison> previous;
    if(epoch!=native::connection_epoch()) { epoch=native::connection_epoch(); previous.clear(); }
    for(const auto& item:host) {
        auto id=unique_native_match(item,host,local);
        bool equal=false;
        if(id) {
            auto* object=g_pGameLevel->Objects.net_Find(*id);
            auto* inv=object?smart_cast<CInventoryItem*>(object):nullptr;
            if(inv && std::isfinite(inv->GetCondition())) equal=std::abs(inv->GetCondition()-item.condition/1000.f)<=0.005f;
        }
        const auto local_id=id.value_or(0xffffu);
        auto it=previous.find(item.token);
        if(it==previous.end() || it->second.revision!=item.revision || it->second.local!=local_id || it->second.condition_equal!=equal) {
            previous[item.token]={item.revision,local_id,equal};
            Msg("OXRMP: native item comparison token=%llu revision=%u matched=%d condition_match=%d",
                static_cast<unsigned long long>(item.token),static_cast<unsigned>(item.revision),int(bool(id)),int(equal));
        }
    }
}
// Observe actual native items. Never replay ownership events or modify lists.
inline void update(CActor& actor,const char* level) {
    if(!g_pGameLevel || !native::native_inventory_enabled()) return;
    using Clock=std::chrono::steady_clock;
    static std::uint64_t epoch=0;
    static Clock::time_point next{};
    const auto now=Clock::now();
    if(epoch!=native::connection_epoch()) { epoch=native::connection_epoch(); next={}; }
    if(now<next) return;
    next=now+std::chrono::milliseconds(500);
    if(!native::is_host()) { compare_client(level); return; }
    spawn_test_item(actor);
    std::set<std::uint16_t> owned,candidates;
    if(const char* section=std::getenv("OXRMP_SPAWN_TEST_SECTION"); section && *section) {
        for(u32 i=0;i<g_pGameLevel->Objects.o_count();++i) {
            auto* obj=g_pGameLevel->Objects.o_get_by_iterator(i);
            if(obj && obj->cName().c_str() && obj->cNameSect().c_str() && std::string_view(obj->cName().c_str())==test_name
                && std::string_view(obj->cNameSect().c_str())==section) candidates.insert(obj->ID());
        }
    }
    const auto& inventory=actor.inventory();
    if(inventory.m_all.size()>1024) return;
    for(auto id:native::native_item_candidates()) candidates.insert(id);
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
        std::array<std::int32_t,3> position{};
        if(where==NativeLocation::ground && !ground_position(*object,position)) continue;
        native::observe_native_item(id,key,type,where,quantized,position);
    }
}
}
