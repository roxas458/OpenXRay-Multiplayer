// Included ONCE by Level.cpp. Every operation runs on the stock game-owner thread.
#include "item_script_policy.hpp"
#include "ground_loot_hooks.hpp"
#include "managed_world_drop.hpp"
#include "ground_loot_tracking.hpp"
#include "ground_loot_transport.hpp"
#include "oxrmp/ground_loot.hpp"
#include "oxrmp/handoff.hpp"
#include "ground_loot_render.hpp"
#include "corpse_rig_native.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "host_ground_source.hpp"
#include "InventoryBox.h"
#include <chrono>
#include <vector>

namespace oxrmp::ground_native {
namespace {
using Clock=std::chrono::steady_clock;
struct State {
    ground_tracking::Tracker<ground_loot::max_drops> items;
    ground_tracking::ManagedWorld<ground_loot::max_drops> public_items;
    std::map<std::uint16_t,lifetime::Owner> stock_births;
    ground_tracking::StockEdges<8192> stock_edges;
    const void* level_instance{};const void* server_instance{};
    ground_render::Pool visuals;
    Clock::time_point next{};
};
State& state() {static State s;return s;}
void scope(ground_tracking::Context c) {
    auto& s=state();
    if(s.items.enter(c)) {s.public_items={};s.stock_births.clear();s.visuals.clear();s.next={};}
}
void stock_scope(){
    auto& s=state();const void* scene=g_pGameLevel;const void* server=scene?Level().Server:nullptr;
    if(s.level_instance!=scene||s.server_instance!=server){s.stock_edges.reset();s.level_instance=scene;s.server_instance=server;}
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
CSE_Abstract* public_server(CGameObject& obj,bool check_scene=true){
    if(!Level().Server||!g_ai_space||!g_ai_space->get_alife()||!ai().get_game_graph()||
       obj.ID()==UINT16_MAX||obj.H_Parent()||Level().Objects.net_Find(obj.ID())!=&obj)return nullptr;
    auto& list=Level().Objects;const u32 count=list.o_count();if(count>8192)return nullptr;
    if(check_scene){unsigned in_scene=0;for(u32 at=0;at<count;++at)if(list.o_get_by_iterator(at)==&obj)++in_scene;
        if(in_scene!=1)return nullptr;} // a private map_NETID-only entry is not public
    auto& host=*Level().Server;auto* local=host.GetServerClient();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local)return nullptr;
    auto* item=dynamic_cast<CSE_ALifeItem*>(host.ID_to_entity(obj.ID()));
    const auto& sim=static_cast<const CALifeSimulator&>(ai().alife());
    return campaign_native::host_world_row(item,local,sim.objects().object(obj.ID(),true),ai().game_graph(),obj.ID(),
        obj.cNameSect().c_str(),INVALID_STORY_ID,Level().name().c_str())?item:nullptr;
}
std::uint64_t ordinary_metadata(CGameObject& object,CInventoryItem& item){
    if(object.ID()==UINT16_MAX||&item.object()!=&object)return 0;
    const auto name=object.cNameSect(),instance=object.cName();const char* type=name.c_str();
    if(!type||!instance.c_str()||!pSettings||!pSettings->section_exist(type)||!pSettings->line_exist(type,"class"))return 0;
    const auto section=section_id(type);const char* exact=ground_loot::local_section(section);
    if(!exact||std::string_view(type)!=exact||!item.cast_eatable_item()||!handoff::generated_name(type,instance.c_str(),object.ID())||
       item.IsQuestItem()||(pSettings->line_exist(type,"quest_item")&&pSettings->r_bool(type,"quest_item"))||
       object.story_id()!=INVALID_STORY_ID||object.GetScriptBinderObject()!=nullptr||object.spawn_ini()!=nullptr||
       item_script_policy::protected_section(pSettings,type)||item.is_helper_item()||item.has_any_upgrades())return 0;
    return section;
}
bool actual(std::uint16_t id,std::uint64_t& section,std::array<std::int32_t,3>& position) {
    auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(id));
    auto* item=obj?smart_cast<CInventoryItem*>(obj):nullptr;
    if(!item||!obj->getReady()||obj->getDestroy()||obj->ID()!=id||obj->H_Parent()||item->m_pInventory)return false;
    section=ordinary_metadata(*obj,*item);if(!section)return false;
    const auto* eat=item->cast_eatable_item();
    return eat->GetRemainingUses()>0&&eat->GetRemainingUses()<=eat->GetMaxUses()&&obj->getVisible()&&obj->Visual()&&
        std::isfinite(item->GetCondition())&&item->GetCondition()>=0.f&&item->GetCondition()<=1.f&&item->CanTake()&&item->CanTrade()&&inventory_native::ground_position(*obj,position);
}
bool custody(CGameObject& obj){
    auto* item=smart_cast<CInventoryItem*>(&obj);if(!item||!obj.getReady()||obj.getDestroy()||!Level().Server||!g_ai_space||!g_ai_space->get_alife())return false;
    auto& host=*Level().Server;auto* local=host.GetServerClient();if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local)return false;
    auto* record=dynamic_cast<CSE_ALifeItem*>(host.ID_to_entity(obj.ID()));if(!record||Level().Objects.net_Find(obj.ID())!=&obj)return false;
    auto* parent=obj.H_Parent();const auto parent_id=parent?parent->ID():UINT16_MAX;
    const auto& sim=static_cast<const CALifeSimulator&>(ai().alife());
    if(!server_custody(*record,*local,sim.objects().object(obj.ID(),true),parent?host.ID_to_entity(parent_id):nullptr,obj.ID(),obj.cNameSect().c_str(),parent_id))return false;
    if(!parent)return !item->m_pInventory&&public_server(obj)==record;
    if(Level().Objects.net_Find(parent_id)!=parent||!parent->getReady()||parent->getDestroy())return false;
    if(auto* owner=smart_cast<CInventoryOwner*>(parent))return item->m_pInventory==&owner->inventory()&&
        std::count(owner->inventory().m_all.begin(),owner->inventory().m_all.end(),item)==1;
    if(auto* box=smart_cast<CInventoryBox*>(parent))return !item->m_pInventory&&std::count(box->m_items.begin(),box->m_items.end(),obj.ID())==1;
    return false;
}
bool reconcile_stock(){
    stock_scope();auto& s=state();if(!g_pGameLevel||!Level().Server||!g_ai_space||!g_ai_space->get_alife())return s.stock_edges.clear();
    const auto& sim=static_cast<const CALifeSimulator&>(ai().alife());
    return s.stock_edges.reconcile([&](const ground_tracking::PlacementEdge& edge){
        auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(edge.local));
        // A genuine net_Destroy may leave the object's ALife record offline
        // for later reactivation, not a public world copy or online child.
        if(!obj||obj!=edge.object){
            if(!edge.destroyed)return false;
            const auto* registered=sim.objects().object(edge.local,true);
            if(!obj&&!Level().Server->ID_to_entity(edge.local)&&(!registered||!registered->m_bOnline))return true;
            return obj&&obj!=edge.object&&custody(*obj); // old destroy followed by independently registered replacement
        }
        if(edge.destroyed)return false;
        auto* parent=obj->H_Parent();return (parent?parent->ID():UINT16_MAX)==edge.parent&&custody(*obj);
    });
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
// A stock projection has its own public-placement birth even if the same
// native inventory item is later dropped again with the same server ID.
bool stock_admit(std::uint16_t id){
    auto& s=state();auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(id));auto* server=obj?public_server(*obj):nullptr;
    if(!obj||!server)return false;
    const auto* old=s.public_items.get(id);
    if(old&&old->matches(obj,server))return s.items.binding(id)!=nullptr;
    if(old||s.items.binding(id))gone(id);
    if(s.stock_births.size()>=ground_loot::max_drops)return false;
    auto born=s.stock_births.try_emplace(id);
    if(managed_drop(*obj,*server,born.first->second.mark()))return true;
    if(born.second)s.stock_births.erase(born.first);
    return false;
}
bool ready_promoted(std::uint16_t id) noexcept {
    try{
        if(!id||id==UINT16_MAX||!native::is_host()||!sync_context())return false;
        const auto& s=state();return !s.items.binding(id)&&!s.public_items.get(id)&&!s.stock_edges.pending(id)&&!s.stock_births.count(id)&&
            s.stock_births.size()<ground_loot::max_drops;
    }catch(...){return false;}
}
std::optional<std::uint32_t> confirm_promoted(std::uint16_t id,const void* registry,const void* exact_cse,const lifetime::Mark& birth,const std::array<std::int32_t,3>& origin) noexcept {
    try{
        if(!birth.alive()||!exact_cse||!registry||!id||id==UINT16_MAX||!native::is_host()||!sync_context()||
           !g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||!Level().Server)return {};
        const auto& actual_registry=ai().alife().objects();
        if(&actual_registry!=registry||static_cast<const CSE_Abstract*>(actual_registry.object(id,true))!=exact_cse||
           Level().Server->ID_to_entity(id)!=exact_cse)return {};
        auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(id));
        if(!obj||public_server(*obj)!=exact_cse)return {};
        std::uint64_t section{};std::array<std::int32_t,3> at{};
        if(!actual(id,section,at)||section!=section_id("medkit")||!ground_loot::within_cm(origin,at,300)||
           !stock_admit(id)||!actual_visual(id,section,at))return {};
        const auto* row=state().items.binding(id);return row?std::optional<std::uint32_t>{row->token}:std::nullopt;
    }catch(...){return {};}
}
void retire_pending_promotion(const CGameObject& obj){
    if(!managed_supply::world_drop::journal().blocked()||!g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized())return;
    const auto& registry=ai().alife().objects();const auto* e=registry.object(obj.ID(),true);
    if(e)managed_supply::world_drop::journal().stock_transition(&registry,obj.ID(),static_cast<const CSE_Abstract*>(e));
}
void stock_parent_changing(CGameObject& obj,IGameObject* target) noexcept {
    try{
        if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel)return;
        retire_pending_promotion(obj);stock_scope();auto* item=smart_cast<CInventoryItem*>(&obj);
        if(!item||(!state().items.binding(obj.ID())&&!state().stock_edges.pending(obj.ID())&&!ordinary_metadata(obj,*item)))return;
        state().stock_edges.note(obj.ID(),target?target->ID():UINT16_MAX,&obj);
        // Before stock callbacks, retirement prevents a pickup/drop of this
        // same engine ID from coalescing into its previous public identity.
        gone(obj.ID());state().next={};
    }catch(...){state().stock_edges.invalidate();gone(obj.ID());}
}
void stock_destroying(CGameObject& obj) noexcept {
    try{
        if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel)return;
        retire_pending_promotion(obj);stock_scope();auto* item=smart_cast<CInventoryItem*>(&obj);
        if(item&&(state().items.binding(obj.ID())||state().stock_edges.pending(obj.ID())||ordinary_metadata(obj,*item)))state().stock_edges.retire(obj.ID(),&obj);
    }catch(...){state().stock_edges.invalidate();gone(obj.ID());}
}
bool checkpoint_clear() noexcept {
    try{
        if(!native::is_host()||!native::shared_campaign())return false;
        if(!g_pGameLevel||!Level().Server||!g_ai_space||!g_ai_space->get_alife()||!reconcile_stock())return false;
        auto& objects=Level().Objects;const u32 count=objects.o_count();if(count>8192)return false;
        std::set<u16> ids;
        for(u32 n=0;n<count;++n){
            auto* obj=smart_cast<CGameObject*>(objects.o_get_by_iterator(n));auto* item=obj?smart_cast<CInventoryItem*>(obj):nullptr;
            if(item&&ordinary_metadata(*obj,*item)&&(!ids.insert(obj->ID()).second||!custody(*obj)))return false;
        }
        return true;
    }catch(...){return false;}
}
void reset_stock_world() noexcept {auto& s=state();s.stock_edges.reset();s.items.enter({});s.public_items={};s.stock_births.clear();s.level_instance=nullptr;s.server_instance=nullptr;s.next={};}
void owner_drop(std::uint16_t id) noexcept {
    try {
        if(id==UINT16_MAX || !sync_context()) return;
        std::uint64_t section=0;std::array<std::int32_t,3> at{},actor{};
        if(!actual(id,section,at)||!inventory_native::ground_position(*g_actor,actor)||!ground_loot::within_cm(actor,at,600))return;
        if(native::is_host())stock_admit(id);
        else if(state().items.note(id,section))Msg("OXRMP: ground drop observed section=%s local=%u",ground_loot::local_section(section),unsigned(id));
        state().next={};
    }catch(...){gone(id);}
}
void gone(std::uint16_t id) noexcept {
    state().items.gone(id);state().public_items.gone(id);state().stock_births.erase(id);
    // Owner-thread logical retirement only: render objects are withdrawn by the next snapshot.
}
void discover_stock(std::vector<std::array<std::int32_t,3>> centers){
    auto& s=state();reconcile_stock();
    std::array<std::int32_t,3> story{};
    if(!inventory_native::ground_position(*g_actor,story))return;
    centers.push_back(story);
    constexpr std::uint32_t radius=3000;
    auto& list=Level().Objects;const auto count=list.o_count();if(count>8192)return;
    std::vector<ground_tracking::NearCandidate> candidates;std::set<u16> seen;
    for(u32 i=0;i<count;++i){
        auto* obj=smart_cast<CGameObject*>(list.o_get_by_iterator(i));if(!obj||!obj->getReady()||obj->getDestroy()||obj->ID()==UINT16_MAX||obj->H_Parent())continue;
        auto* item=smart_cast<CInventoryItem*>(obj);if(!item||!item->cast_eatable_item())continue;
        if(!seen.insert(obj->ID()).second)return;
        // No network-provided pose or private ruck can add a candidate.
        std::array<std::int32_t,3> cm{};if(!inventory_native::ground_position(*obj,cm)||
            std::none_of(centers.begin(),centers.end(),[&](const auto& c){return ground_loot::within_cm(c,cm,radius);}))continue;
        const auto id=obj->ID();if(s.stock_edges.pending(id)||(s.public_items.get(id)&&!s.stock_births.count(id)))continue;
        std::uint64_t section=0;if(actual(id,section,cm)&&public_server(*obj,false))candidates.push_back({id,cm});
    }
    std::size_t protected_count=0;s.items.collect([&](const auto& b){if(!s.stock_births.count(b.local))++protected_count;return true;});
    const auto selected=ground_tracking::nearest(candidates,centers,ground_loot::max_drops-protected_count,radius);
    for(auto at=s.stock_births.begin();at!=s.stock_births.end();){const auto id=at++->first;if(std::find(selected.begin(),selected.end(),id)==selected.end())gone(id);}
    for(const auto id:selected)stock_admit(id);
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
    auto centers=native::native_ground_interests();const bool project=!centers.empty()&&native::is_host();
    if(native::is_host())discover_stock(std::move(centers));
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
    native_ground_scene::Rows visual;if(project)visual.reserve(rows.size());
    for(const auto& row:rows){
        const auto& at=positions.at(row.local);local.push_back({row.token,row.section,at});
        if(project)visual.push_back({row.token,row.section,at,actual_visual(row.local,row.section,at)});
    }
    native::ground_publish(local); // bridge retries latest state if the link is unavailable
    // Separate native actual observation. The endpoint also checks the exact
    // host canonical ground frame; a throttle/changed pose is not withdrawal.
    if(project)native::publish_native_ground_scene(visual);
    s.visuals.show(native::ground_peers(),observer,native::sync_self(),now);
}
}
