#pragma once
#include "bridge.hpp"
#include "oxrmp/world_binding.hpp"
#include "PhysicObject.h"
#include "InventoryBox.h"
#include "Inventory.h"
#include "inventory_item.h"
#include "xrEngine/IGame_Level.h"
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <map>
#include <set>
#include <algorithm>
namespace oxrmp::world_native {
using Clock=std::chrono::steady_clock;
struct LocalState {
    AppliedWorldRevision applied;
    bool inventory_known=false;
    std::uint64_t inventory_signature=0;
    std::uint32_t compared_revision=0;
    bool contents_equal=false, compared=false;
};
struct Runtime {
    std::uint64_t epoch=0;
    std::string level;
    std::vector<WorldBinding> catalog;
    std::map<std::uint64_t,LocalState> states;
    std::set<std::uint64_t> discovered;
    Clock::time_point next{};
    bool initialized=false,discover=false,apply_world=false;
    LocalState actor_inventory;
};
inline Runtime& runtime() { static Runtime value; return value; }
inline void clear() { runtime()=Runtime{}; }
inline bool describe(CGameObject* object,ObjectKind kind,const char* level,WorldBinding& out) {
    if(!object || !object->getReady() || object->getDestroy()) return false;
    const auto n=object->cName(), s=object->cNameSect(), v=object->cNameVisual();
    if(!n.c_str() || !s.c_str() || !v.c_str()) return false;
    out={level,n.c_str(),s.c_str(),v.c_str(),kind,false};
    return binding_id(out)!=0;
}
inline bool observe(CGameObject* object,const WorldBinding& binding,bool& open,bool& locked) {
    if(binding.kind==ObjectKind::door) {
        auto* door=smart_cast<CPhysicObject*>(object);
        bool forward=false;
        if(!door || !door->oxrmp_door_state(forward)) return false;
        open=binding.reverse?!forward:forward;
        locked=false; // Door lock/script state is not represented by this API.
        return true;
    }
    auto* box=smart_cast<CInventoryBox*>(object);
    if(!box) return false;
    open=!box->closed(); locked=!box->can_take();
    return true;
}
inline bool apply(CGameObject* object,const WorldBinding& binding,const WorldObject& state) {
    if(state.kind!=binding.kind) return false;
    if(binding.kind==ObjectKind::door) {
        auto* door=smart_cast<CPhysicObject*>(object);
        if(!door) return false;
        const bool forward=binding.reverse?!state.open:state.open;
        return door->oxrmp_apply_door_state(forward);
    }
    auto* box=smart_cast<CInventoryBox*>(object);
    if(!box || box->in_use()) return false;
    // Explicitly selected experimental container status only. Do not send
    // ownership events, add items, or overwrite the open inventory UI.
    if(box->can_take()==state.locked) box->set_can_take(!state.locked);
    if(box->closed()==state.open) {
        const char* tip=box->tip_text();
        const std::string reason=tip?tip:"";
        box->set_closed(!state.open,state.open?nullptr:reason.c_str());
    }
    return box->closed()!=state.open && box->can_take()!=state.locked;
}
inline bool position_cm(const Fvector& p,std::array<std::int32_t,3>& result) {
    const float values[]={p.x,p.y,p.z};
    for(unsigned i=0;i<3;++i) {
        if(!std::isfinite(values[i]) || std::abs(values[i])>1000000.f) return false;
        result[i]=static_cast<std::int32_t>(std::lround(double(values[i])*100));
    }
    return true;
}
inline void inventory_probe(CInventoryBox* box,LocalState& local,std::uint64_t id) {
    if(!box || !g_pGameLevel || box->m_items.size()>1024) return;
    std::vector<std::uint64_t> sections;
    for(const auto item:box->m_items) {
        auto* obj=g_pGameLevel->Objects.net_Find(item);
        if(!obj || obj->getDestroy()) return;
        const auto section=obj->cNameSect();
        if(!section.c_str()) return;
        auto hash=section_id(section.c_str()); if(!hash) return;
        sections.push_back(hash);
    }
    std::sort(sections.begin(),sections.end());
    std::vector<SectionCount> counts;
    for(auto hash:sections) {
        if(counts.empty() || counts.back().section!=hash) counts.push_back({hash,1});
        else ++counts.back().count;
    }
    // Fail closed on oversized inventories; never transmit a truncated snapshot.
    if(counts.size()<=24) {
        if(native::is_host()) native::observe_contents(id,counts);
        else if(auto state=native::container_contents(id)) {
            const bool equal=state->sections==counts;
            if(!local.compared || local.compared_revision!=state->revision || local.contents_equal!=equal) {
                local.compared=true; local.compared_revision=state->revision; local.contents_equal=equal;
                Msg("OXRMP: native contents comparison id=%llu revision=%u match=%d",
                    static_cast<unsigned long long>(id),static_cast<unsigned>(state->revision),int(equal));
            }
        }
    }
    std::uint64_t signature=14695981039346656037ull;
    for(auto hash:sections) for(unsigned i=0;i<8;++i) { signature^=(hash>>(8*i))&255u; signature*=1099511628211ull; }
    if(!local.inventory_known || local.inventory_signature!=signature) {
        local.inventory_known=true; local.inventory_signature=signature;
        Msg("OXRMP: container inventory probe id=%llu count=%u signature=%llu",
            static_cast<unsigned long long>(id),static_cast<unsigned>(sections.size()),static_cast<unsigned long long>(signature));
    }
}
inline void probe_actor_inventory(const CInventory& inventory) {
    auto& local=runtime().actor_inventory;
    if(inventory.m_all.size()>1024) return;
    std::vector<std::uint64_t> sections;
    for(const auto* item:inventory.m_all) {
        if(!item || item->object().getDestroy()) return;
        const auto section=item->object().cNameSect();
        if(!section.c_str()) return;
        auto id=section_id(section.c_str()); if(!id) return;
        sections.push_back(id);
    }
    std::sort(sections.begin(),sections.end());
    std::uint64_t signature=14695981039346656037ull;
    for(auto hash:sections) for(unsigned i=0;i<8;++i) { signature^=(hash>>(8*i))&255u; signature*=1099511628211ull; }
    if(!local.inventory_known || local.inventory_signature!=signature) {
        local.inventory_known=true; local.inventory_signature=signature;
        Msg("OXRMP: local actor inventory count=%u signature=%llu",
            static_cast<unsigned>(sections.size()),static_cast<unsigned long long>(signature));
    }
}
inline void update(const char* level,const CInventory& inventory) {
    if(!native::session_ready() || !level || !*level || !g_pGameLevel) { clear(); return; }
    auto& r=runtime();
    const auto epoch=native::connection_epoch();
    if(!r.initialized || r.epoch!=epoch || r.level!=level) {
        clear(); r.initialized=true; r.epoch=epoch; r.level=level;
        const char* catalog=std::getenv("OXRMP_WORLD_CATALOG");
        if(catalog && *catalog) {
            r.catalog=parse_bindings(catalog);
            if(r.catalog.empty()) Msg("OXRMP: invalid world catalog; all bindings disabled");
        }
        const char* discovery=std::getenv("OXRMP_WORLD_DISCOVERY");
        r.discover=discovery && std::string(discovery)=="1";
        const char* apply=std::getenv("OXRMP_APPLY_WORLD");
        r.apply_world=apply && std::string(apply)=="1";
    }
    if(r.catalog.empty() && !r.discover) return;
    const auto now=Clock::now();
    if(now<r.next) return;
    r.next=now+std::chrono::milliseconds(500);
    probe_actor_inventory(inventory);
    // Re-resolve every scan. No engine pointer persists beyond this frame.
    std::map<std::uint64_t,CGameObject*> matches;
    std::set<std::uint64_t> ambiguous;
    for(u32 i=0;i<g_pGameLevel->Objects.o_count();++i) {
        auto* object=smart_cast<CGameObject*>(g_pGameLevel->Objects.o_get_by_iterator(i));
        if(!object || !object->getReady() || object->getDestroy()) continue;
        const bool is_box=smart_cast<CInventoryBox*>(object)!=nullptr;
        if(!is_box && !smart_cast<CPhysicObject*>(object)) continue;
        const auto kind=is_box?ObjectKind::container:ObjectKind::door;
        WorldBinding observed;
        if(!describe(object,kind,level,observed)) continue;
        if(r.discover && r.discovered.size()<32) {
            bool open=false,locked=false;
            const auto id=binding_id(observed);
            if(observe(object,observed,open,locked) && r.discovered.insert(id).second)
                Msg("OXRMP: world candidate %s|%s|%s|%s|%s",level,is_box?"container":"door",observed.name.c_str(),observed.section.c_str(),observed.visual.c_str());
        }
        for(const auto& binding:r.catalog) {
            if(binding.level!=level || binding.name!=observed.name) continue;
            const auto id=binding_id(binding);
            if(binding.kind!=kind || binding.section!=observed.section || binding.visual!=observed.visual || matches.count(id)) {
                ambiguous.insert(id); continue;
            }
            matches.emplace(id,object);
        }
    }
    for(const auto& binding:r.catalog) {
        if(binding.level!=level) continue;
        const auto id=binding_id(binding);
        auto& local=r.states[id];
        auto it=matches.find(id);
        if(it==matches.end() || ambiguous.count(id)) { local=LocalState{}; continue; }
        auto* object=it->second;
        if(native::is_host()) {
            bool open=false,locked=false;
            if(!observe(object,binding,open,locked)) continue;
            if(!native::world_object(id)) {
                std::array<std::int32_t,3> position{};
                if(position_cm(object->Position(),position) && native::register_world_object(id,binding.kind,position,open,locked,false))
                    Msg("OXRMP: native world binding registered id=%llu name=%s",static_cast<unsigned long long>(id),binding.name.c_str());
            } else native::observe_world_object(id,open,locked);
        } else {
            auto state=native::world_object(id);
            if(r.apply_world && state && local.applied.needs(epoch,object->ID(),state->revision) && apply(object,binding,*state)) {
                local.applied.applied(epoch,object->ID(),state->revision);
                Msg("OXRMP: native world revision applied id=%llu revision=%u",static_cast<unsigned long long>(id),static_cast<unsigned>(state->revision));
            }
        }
        if(binding.kind==ObjectKind::container) inventory_probe(smart_cast<CInventoryBox*>(object),local,id);
    }
}
}
