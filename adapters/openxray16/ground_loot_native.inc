// Included ONCE by Level.cpp. Every operation runs on the stock game-owner thread.
#include "item_script_policy.hpp"
#include "ground_loot_hooks.hpp"
#include "ground_loot_tracking.hpp"
#include "ground_loot_transport.hpp"
#include "oxrmp/ground_loot.hpp"
#include "oxrmp/handoff.hpp"
#include "ground_loot_render.hpp"
#include "corpse_rig_native.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "host_agent_source.hpp"
#include <chrono>
#include <vector>

namespace oxrmp::ground_native {
namespace {
using Clock=std::chrono::steady_clock;
struct State {
    ground_tracking::Tracker<ground_loot::max_drops> items;
    ground_tracking::ManagedWorld<ground_loot::max_drops> public_items;
    std::map<std::uint16_t,lifetime::Owner> stock_births;
    ground_render::Pool visuals;
    Clock::time_point next{};
};
State& state() {static State s;return s;}
void scope(ground_tracking::Context c) {
    auto& s=state();
    if(s.items.enter(c)) {s.public_items={};s.stock_births.clear();s.visuals.clear();s.next={};}
}
bool sync_context() {
    if(!native::ground_enabled() || !native::session_ready() ||
       !native::shared_campaign() || (runtime::campaign_actions_blocked() && !runtime::campaign_loot_passive_seal()) ||
       checkpoints::travel_active() || !g_actor || !g_pGameLevel ||
       Level().CurrentEntity()!=g_actor || !g_actor->getReady() ||
       g_actor->getDestroy() || !g_actor->g_Alive()) {
        scope({});return false;
    }
    const ground_tracking::Context c{native::connection_epoch(),native::campaign_level(),native::ground_generation()};
    if(!c.epoch || !c.level || !c.generation) {scope({});return false;}
    scope(c);return true;
}
// A detached CSE in a private managed ruck is NOT an item in the world.
// Compare the two ordinary stock registry lookups first; never dereference
// retained pointers from a previous scan. Only the actual host's online,
// unparented stock supply can gain a public render token.
CSE_Abstract* public_server(CGameObject& obj){
    if(!Level().Server||!g_ai_space||!g_ai_space->get_alife()||!ai().get_game_graph()||
       obj.ID()==UINT16_MAX||obj.H_Parent()||Level().Objects.net_Find(obj.ID())!=&obj)return nullptr;
    auto& list=Level().Objects;const u32 count=list.o_count();if(count>8192)return nullptr;
    unsigned in_scene=0;for(u32 at=0;at<count;++at)if(list.o_get_by_iterator(at)==&obj)++in_scene;
    if(in_scene!=1)return nullptr; // a private map_NETID-only entry is not public
    auto& host=*Level().Server;auto* local=host.GetServerClient();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local)return nullptr;
    auto* item=dynamic_cast<CSE_ALifeItem*>(host.ID_to_entity(obj.ID()));
    const auto& sim=static_cast<const CALifeSimulator&>(ai().alife());
    return campaign_native::host_world_row(item,local,sim.objects().object(obj.ID(),true),ai().game_graph(),obj.ID(),
        obj.cNameSect().c_str(),INVALID_STORY_ID,Level().name().c_str())?item:nullptr;
}
bool actual(std::uint16_t id,std::uint64_t& section,std::array<std::int32_t,3>& position) {
    auto* obj=Level().Objects.net_Find(id);
    auto* item=obj?smart_cast<CInventoryItem*>(obj):nullptr;
    if(!item || !obj->getReady() || obj->getDestroy() || obj->H_Parent() || item->m_pInventory) return false;
    auto& object=item->object();if(&object!=obj||object.ID()!=id)return false;
    const auto name=object.cNameSect(),instance=object.cName();
    const char* type=name.c_str();
    if(!type || !instance.c_str() ||
       !pSettings || !pSettings->section_exist(type) || !pSettings->line_exist(type,"class")) return false;
    section=section_id(type);
    const char* exact=ground_loot::local_section(section);
    if(!exact || std::string_view(type)!=exact) return false;
    const auto* eat=item->cast_eatable_item();
    ground_tracking::Facts f;
    f.eatable=eat && eat->GetRemainingUses()>0 && eat->GetRemainingUses()<=eat->GetMaxUses();
    f.live=object.getVisible() && object.Visual() && std::isfinite(item->GetCondition()) && item->GetCondition()>=0.f && item->GetCondition()<=1.f;
    f.generated=handoff::generated_name(type,instance.c_str(),id);
    f.takeable=item->CanTake() && item->CanTrade();
    f.quest=item->IsQuestItem() || (pSettings->line_exist(type,"quest_item") && pSettings->r_bool(type,"quest_item"));
    f.story=object.story_id()!=INVALID_STORY_ID;
    f.script=object.GetScriptBinderObject()!=nullptr || object.spawn_ini()!=nullptr || item_script_policy::protected_section(pSettings,type);
    f.special=item->is_helper_item() || item->has_any_upgrades();
    return ground_tracking::ordinary(f) && inventory_native::ground_position(object,position);
}
// The actual independent world item has its own native rigid transform and
// installed config-backed mesh. A missing/mutated visual is explicitly
// withheld, never inferred from an inventory icon or a remote model path.
std::optional<native_ground_scene::Visual> actual_visual(std::uint16_t id,std::uint64_t section,const std::array<std::int32_t,3>& at){
    std::uint64_t check=0;std::array<std::int32_t,3> position{};
    if(!actual(id,check,position)||check!=section||position!=at)return {};
    auto* object=smart_cast<CGameObject*>(Level().Objects.net_Find(id));
    const auto* witness=state().public_items.get(id);
    if(!object||!witness||!witness->matches(object,public_server(*object)))return {};
    const auto* key=ground_loot::local_section(section);
    if(!object||!key||!pSettings->line_exist(key,"visual")||!object->Visual()||
       !Level().ObjectSpace.GetBoundingVolume().contains(object->Position())||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return {};
    const auto name=object->cNameVisual();const auto installed=pSettings->r_string(key,"visual");
    const auto host=normalize_model(name.c_str()?name.c_str():"");
    if(host.empty()||host!=normalize_model(installed?installed:""))return {};
    string_path file;if(!FS.exist(file,"$game_meshes$",(host+".ogf").c_str()))return {};
    const auto q=corpse_pose::native_rig::orientation(object->XFORM());if(!q)return {};
    const auto model=model_id(host);return model?std::optional<native_ground_scene::Visual>(native_ground_scene::Visual{model,*q}):std::nullopt;
}
} // namespace
std::optional<std::uint32_t> managed_drop(CGameObject& obj,CSE_Abstract& server,lifetime::Mark birth) noexcept {
    try{
        if(!birth.alive()||!native::is_host()||!sync_context()||public_server(obj)!=&server)return {};
        auto& s=state();const auto id=obj.ID();std::uint64_t section{};std::array<std::int32_t,3> at{};
        if(!actual(id,section,at)||!s.public_items.keep(id,&obj,&server,std::move(birth)))return {};
        if(!s.items.note(id,section)){s.public_items.gone(id);return {};}
        const auto* row=s.items.binding(id);if(!row)return {};
        s.next={};return row->token;
    }catch(...){return {};}
}
std::optional<std::uint16_t> managed_item(std::uint32_t token,const lifetime::Mark& birth) noexcept {
    try{
        if(!token||!birth.alive()||!native::is_host()||!sync_context())return {};
        const auto& s=state();const auto* row=s.items.by_token(token);if(!row)return {};
        const auto* owner=s.public_items.get(row->local);if(!owner||!owner->birth.same(birth))return {};
        auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(row->local));
        std::uint64_t section{};std::array<std::int32_t,3> at{};
        if(!obj||!owner->matches(obj,public_server(*obj))||!actual(row->local,section,at)||section!=row->section)return {};
        return row->local;
    }catch(...){return {};}
}
bool managed_gone(std::uint32_t token,const lifetime::Mark& birth) noexcept {
    auto& s=state();const auto* row=s.items.by_token(token);if(!row)return false;
    const auto* receipt=s.public_items.get(row->local);if(!receipt||!receipt->birth.same(birth))return false;
    gone(row->local);s.next={};return true;
}
void owner_drop(std::uint16_t id) noexcept {
    try {
        if(id==UINT16_MAX || !sync_context()) return;
        std::uint64_t section=0;
        std::array<std::int32_t,3> at{},actor{};
        if(!actual(id,section,at) || !inventory_native::ground_position(*g_actor,actor) ||
           !ground_loot::within_cm(actor,at,600)) return;
        if(native::is_host()){
            auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(id));auto* server=obj?public_server(*obj):nullptr;
            auto& births=state().stock_births;
            if(obj&&server&&(births.count(id)||births.size()<ground_loot::max_drops)){
                auto born=births.try_emplace(id);
                if(managed_drop(*obj,*server,born.first->second.mark()))return;
                if(born.second)births.erase(born.first);
            }
            // Preserve the established OX observation if the independent CSE
            // is not yet provable; OV5 must not invent a verified visual.

        }
        if(state().items.note(id,section))
            Msg("OXRMP: ground drop observed section=%s local=%u", ground_loot::local_section(section), static_cast<unsigned>(id));
        state().next={};
    } catch(...) { gone(id); }
}
void gone(std::uint16_t id) noexcept {
    state().items.gone(id);state().public_items.gone(id);state().stock_births.erase(id);
    // Do not touch render resources in GameObject::net_Destroy. A complete
    // authoritative snapshot on the next cadence retracts the projection.
}
void clear() { scope({}); }
void suspend() noexcept {
    // While the level still pumps (dead actor/travel), retract host-owned
    // projections too. Teardown separately destroys state without sending.
    try {clear(); if(native::ground_enabled()) native::ground_publish({});} catch(...) {}
}
void update(const Fvector& observer) {
    if(!sync_context()) {suspend();return;}
    auto& s=state();
    const auto now=Clock::now();
    if(now<s.next)return;
    s.next=now+std::chrono::milliseconds(100);
    std::map<std::uint16_t,std::array<std::int32_t,3>> positions;
    const auto rows=s.items.collect([&](const ground_tracking::Binding& b){
        std::uint64_t section=0;std::array<std::int32_t,3> p{};
        if(!actual(b.local,section,p)||section!=b.section){s.public_items.gone(b.local);s.stock_births.erase(b.local);return false;}
        if(const auto* witness=s.public_items.get(b.local)){
            auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(b.local));
            if(!obj||!witness->matches(obj,public_server(*obj))){
                s.public_items.gone(b.local);s.stock_births.erase(b.local);return false;
            }
        }
        positions.emplace(b.local,p);return true;
    });
    ground_loot::List local;local.reserve(rows.size());
    native_ground_scene::Rows visual;visual.reserve(rows.size());
    for(const auto& row:rows){
        const auto& at=positions.at(row.local);local.push_back({row.token,row.section,at});
        if(native::is_host())visual.push_back({row.token,row.section,at,actual_visual(row.local,row.section,at)});
    }
    native::ground_publish(local); // bridge retries latest state if the link is unavailable
    // Separate native actual observation. The endpoint also checks the exact
    // host canonical ground frame; a throttle/changed pose is not withdrawal.
    if(native::is_host())native::publish_native_ground_scene(visual);
    s.visuals.show(native::ground_peers(),observer,native::sync_self(),now);
}
}
