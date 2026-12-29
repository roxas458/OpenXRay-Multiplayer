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
#include "native_world_props_capture.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "xrServerEntities/xrServer_Space.h"
#include "host_ground_source.hpp"
#include "InventoryBox.h"
#include "Inventory.h" // original const available-items and slot witnesses
#include "resident_medkit.hpp"
#include "cop_world_supply_script.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_stock_jacket.hpp"
#include "managed_stock_pm.hpp"
#include "managed_stock_ammo.hpp"
#include "managed_stock_echo.hpp"
#include "managed_stock_medusa.hpp"
#include "cop_medusa_script.hpp"
#include "cop_equipment_world_script.hpp"
#include "cop_box_script.hpp"
#include "cop_host_credit_script.hpp"
#endif
#include "medkit.h"
#include "antirad.h"
#include "FoodItem.h"
#include "pending_observer_reach.hpp"
#include "prepared_guest_view_contract.hpp"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrEngine/CameraBase.h"
#include "alife_simulator.h"
#include "host_medkit_credit.hpp"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
// Exactly the existing stock online/offline original Lua create wrapper.
// Same native factory/Process_spawn implementation; not a new packet path.
CSE_Abstract* CALifeSimulator__spawn_item2(CALifeSimulator*,LPCSTR,const Fvector&,u32,GameGraph::_GRAPH_ID,ALife::_OBJECT_ID);
CSE_Abstract* CALifeSimulator__spawn_ammo(CALifeSimulator*,LPCSTR,const Fvector&,u32,GameGraph::_GRAPH_ID,ALife::_OBJECT_ID,int);
CSE_Abstract* CALifeSimulator__spawn_item3(CALifeSimulator*,pcstr,const Fvector&,u32,GameGraph::_GRAPH_ID,ALife::_OBJECT_ID,bool);
CSE_Abstract* reprocess_spawn(CALifeSimulator*,CSE_Abstract*);
#endif
#include "alife_graph_registry.h"
#include "alife_level_registry.h"
#include "alife_object_registry.h"
#include "ai/stalker/ai_stalker.h"
#include "UIGameCustom.h"
#include "ui/UIActorMenu.h"
extern float cammera_into_collision_shift;
#include <chrono>
#include <vector>

#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
#include "xrScriptEngine/script_callback_ex.h"
// The supplied original CoP actor-binder on_item_drop is a two-argument
// empty Lua function. Verify the ACTUAL registered callback's full leaf
// bytecode, arity and receiver; never invoke it as an eligibility test.
bool CGameObject::OXRMP_EmptyItemDropCallback() const noexcept{
    namespace cop=oxrmp::ground_native::cop_supply;
    try{
        if(!m_callbacks||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
        const auto it=m_callbacks->find(GameObject::eOnItemDrop);
        if(it==m_callbacks->end()||!it->second)return true;
        const auto& fn=it->second.OXRMP_CallbackFunctor();const auto& receiver=it->second.OXRMP_CallbackReceiver();
        auto* vm=GEnv.ScriptEngine->lua();
        if(!vm||lua_gethook(vm)||!fn.is_valid()||fn.interpreter()!=vm||!receiver.is_valid()||receiver.interpreter()!=vm)return false;
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        constexpr char empty[]="return function(self,item) end";
        if(!scratch.vm||luaL_loadbuffer(scratch.vm,empty,sizeof(empty)-1,"=oxrmp_empty_stock_drop")||lua_pcall(scratch.vm,0,1,0))return false;
        const auto expected=cop::code(scratch.vm,1,0);if(!expected)return false;
        struct Probe{const luabind::object* fn;const luabind::object* receiver;const cop::Bytes* expected;bool ok;};
        Probe probe{&fn,&receiver,&*expected,false};const auto top=lua_gettop(vm);
        const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;lua_gc(vm,LUA_GCSTOP,0);
        const auto result=lua_cpcall(vm,[](lua_State* state)->int{
            auto* p=static_cast<Probe*>(lua_touserdata(state,1));if(!p)return 0;
            p->fn->push(state);const auto actual=cop::code(state,lua_gettop(state),0);
            if(!actual||!(*actual==*p->expected))return 0;
            p->receiver->push(state);p->ok=lua_isuserdata(state,-1)||lua_istable(state,-1);return 0;
        },&probe);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !result&&probe.ok;
    }catch(...){return false;}
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
bool CGameObject::OXRMP_OriginalMedkitTakeCallback(CLASS_ID cls) noexcept{
    try{
        if(!m_callbacks||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
        const auto it=m_callbacks->find(GameObject::eOnItemTake);
        if(it==m_callbacks->end()||!it->second)return false;
        return oxrmp::ground_native::cop_host_credit::eligible(*this,it->second.OXRMP_CallbackFunctor(),
            it->second.OXRMP_CallbackReceiver(),cls);
    }catch(...){return false;}
}
#endif
#endif

namespace oxrmp::ground_native {
namespace {
using Clock=std::chrono::steady_clock;
struct State {
    ground_tracking::Tracker<ground_loot::max_drops> items;
    ground_tracking::ManagedWorld<ground_loot::max_drops> public_items;
    std::map<std::uint16_t,lifetime::Owner> stock_births;
    // Brief publication priority for a real just-promoted public stock item.
    // The observation mark is not the former inventory/transaction lifetime.
    struct Recent {std::uint32_t token; lifetime::Mark placement; Clock::time_point until;};
    std::map<std::uint16_t,Recent> recent;
    ground_tracking::StockEdges<8192> stock_edges;
    const void* level_instance{};const void* server_instance{};
    ground_render::Pool visuals;
    Clock::time_point next{};
};
State& state() {static State s;return s;}
void scope(ground_tracking::Context c) {
    auto& s=state();
    if(s.items.enter(c)) {s.public_items={};s.stock_births.clear();s.recent.clear();s.visuals.clear();s.next={};}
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
// A 12-row presentation budget is NOT stock inventory custody. A real
// exact promotion/pickup may retire an unrelated *passive projection* to
// obtain one bounded public observation slot. Never destroy/reparent a stock
// entity or evict an independently held non-stock witness here.
bool recent_current(const State& s,u16 id,Clock::time_point now){
    const auto at=s.recent.find(id);const auto* row=s.items.binding(id);const auto* life=s.public_items.get(id);
    return at!=s.recent.end()&&now<at->second.until&&row&&life&&row->token==at->second.token&&life->birth.same(at->second.placement);
}
bool projection_room_possible(const State& s,u16 id){
    return s.items.binding(id)||s.items.size()<ground_loot::max_drops||
        std::any_of(s.stock_births.begin(),s.stock_births.end(),[&](const auto& entry){return entry.first!=id&&s.items.binding(entry.first);});
}
bool make_projection_room(u16 id){
    auto& s=state();if(s.items.binding(id)||s.items.size()<ground_loot::max_drops)return true;
    const auto now=Clock::now();std::optional<ground_tracking::Binding> victim;
    for(const auto& entry:s.stock_births){
        const auto* row=s.items.binding(entry.first);if(!row||row->local==id)continue;
        // Prefer a passive item; if the full bound consists of recent drops,
        // retire only the oldest prior projection. It still exists in ALife.
        const bool priority=recent_current(s,row->local,now);
        if(!victim||(!priority&&recent_current(s,victim->local,now))||
           (priority==recent_current(s,victim->local,now)&&row->token<victim->token))victim=*row;
    }
    if(!victim)return false;
    gone(victim->local);return s.items.size()<ground_loot::max_drops;
}
bool remember_promoted(u16 id){
    auto& s=state();const auto* row=s.items.binding(id);const auto* life=s.public_items.get(id);
    if(!row||!life||!life->birth.alive()||!s.stock_births.count(id))return false;
    const auto now=Clock::now();
    if(!recent_current(s,id,now))s.recent[id]={row->token,life->birth,now+std::chrono::seconds(3)};
    return true;
}
bool ready_promoted(std::uint16_t id,personal::Kind kind) noexcept {
    try{
        if(!managed_supply::world_drop::promotion_supported(kind)||!id||id==UINT16_MAX||!native::is_host()||!sync_context())return false;
        const auto& s=state();return !s.items.binding(id)&&!s.public_items.get(id)&&!s.stock_edges.pending(id)&&!s.stock_births.count(id)&&
            (kind==personal::Kind::jacket||kind==personal::Kind::echo||projection_room_possible(s,id));
    }catch(...){return false;}
}
// The antirad extension is an actual pristine CAntirad with the pinned
// factory section, not any eatable item advertising the same section hash.
// This extra check only affects the newly supported closed ground recipe.
bool exact_antirad(CGameObject& obj,CInventoryItem& supply,const CSE_ALifeItem& entity){
    if(typeid(obj)!=typeid(CAntirad)||typeid(entity)!=typeid(CSE_ALifeItem)||
       obj.GetClassId()!=CLSID_IITEM_ANTIRAD||entity.m_tClassID!=CLSID_IITEM_ANTIRAD||
       !entity.s_name.c_str()||std::strcmp(entity.s_name.c_str(),"antirad")||
       !obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),"antirad")||supply.GetCondition()!=1.f||entity.m_fCondition!=1.f||
       supply.Weight()!=entity.m_fMass||supply.Cost()!=entity.m_dwCost)return false;
    auto* eat=supply.cast_eatable_item();
    return eat&&eat->GetMaxUses()==1&&eat->GetRemainingUses()==1&&resident_inventory::NativeSupply::config(personal::Kind::antirad);
}
// A native CFoodItem can be one of several local recipe sections. Keep
// its exact section/native class and one full use; never translate a partially
// eaten or modified stack into a pristine personal supply.
bool exact_food(CGameObject& obj,CInventoryItem& supply,const CSE_ALifeItem& entity,const resident_inventory::SupplyRecipe& recipe){
    if(!managed_supply::world_drop::food(recipe.kind)||recipe.cls!=CLSID_IITEM_FOOD||
       typeid(obj)!=typeid(CFoodItem)||typeid(entity)!=typeid(CSE_ALifeItem)||
       obj.GetClassId()!=recipe.cls||entity.m_tClassID!=recipe.cls||!entity.s_name.c_str()||
       std::strcmp(entity.s_name.c_str(),recipe.section)||!obj.cNameSect().c_str()||
       std::strcmp(obj.cNameSect().c_str(),recipe.section)||supply.GetCondition()!=1.f||entity.m_fCondition!=1.f||
       supply.Weight()!=entity.m_fMass||supply.Cost()!=entity.m_dwCost)return false;
    auto* eat=supply.cast_eatable_item();
    return eat&&eat->GetMaxUses()==1&&eat->GetRemainingUses()==1&&resident_inventory::NativeSupply::config(recipe.kind);
}
std::optional<std::uint32_t> confirm_promoted(std::uint16_t id,const void* registry,const void* exact_cse,const lifetime::Mark& birth,const std::array<std::int32_t,3>& origin,personal::Kind kind) noexcept {
    try{
        const auto* recipe=resident_inventory::recipe(kind);if(!managed_supply::world_drop::supported(kind)||!recipe)return {};
        if(!birth.alive()||!exact_cse||!registry||!id||id==UINT16_MAX||!native::is_host()||!sync_context()||
           !g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||!Level().Server)return {};
        const auto& actual_registry=ai().alife().objects();
        if(&actual_registry!=registry||static_cast<const CSE_Abstract*>(actual_registry.object(id,true))!=exact_cse||
           Level().Server->ID_to_entity(id)!=exact_cse)return {};
        auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(id));
        if(!obj||public_server(*obj)!=exact_cse)return {};
        if(kind==personal::Kind::antirad){
            auto* native=smart_cast<CInventoryItem*>(obj);
            const auto* entity=dynamic_cast<const CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
            if(!native||!entity||!exact_antirad(*obj,*native,*entity))return {};
        }else if(managed_supply::world_drop::food(kind)){
            auto* native=smart_cast<CInventoryItem*>(obj);
            const auto* entity=dynamic_cast<const CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
            if(!native||!entity||!exact_food(*obj,*native,*entity,*recipe))return {};
        }
        std::uint64_t section{};std::array<std::int32_t,3> at{};
        if(!actual(id,section,at)||section!=section_id(recipe->section)||obj->GetClassId()!=recipe->cls||!ground_loot::within_cm(origin,at,300)||
           !make_projection_room(id)||!stock_admit(id)||!actual_visual(id,section,at)||!remember_promoted(id))return {};
        const auto* row=state().items.binding(id);return row?std::optional<std::uint32_t>{row->token}:std::nullopt;
    }catch(...){return {};}
}
namespace pickup=managed_supply::world_pickup;
namespace geom=resident::reach_geometry;
// Only the stock direct local server path is synchronous. The normal
// DestroyObject call then removes the actual server entity and ALife row;
// Level's later net_Destroy/Destroy must independently remove the client GO.
bool pickup_world(const pickup::Key& k){
    return g_pGameLevel&&g_pGameLevel==k.scene&&Level().Server==k.server&&g_ai_space&&g_ai_space->get_alife()&&
        ai().alife().initialized()&&&ai().alife().objects()==k.registry;
}
bool pickup_server_absent(const pickup::Key& k){
    if(!pickup_world(k)||Level().Server->ID_to_entity(k.id)||ai().alife().objects().object(k.id,true)||
       ai().alife().graph().level().object(k.id,true))return false;
    const auto& points=ai().alife().graph().objects();return k.graph<points.size()&&points[k.graph].objects().objects().count(k.id)==0&&
        (!k.box||(k.box->graph<points.size()&&points[k.box->graph].objects().objects().count(k.id)==0));
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
// Exact loose pristine outfit is independent of the legacy six-supply
// presentation catalogue. A native pickup witness never creates a fake
// ground projection or changes older peer wire/asset validation.
// Genuine loose stock weapon, independent of the old six-supply view.
// A real script alias requires the same installed original unregister and
// absent story/treasure rows as the existing ordinary gear provider.
std::optional<std::pair<CSE_ALifeItem*,personal::Item>> ordinary_weapon_source(CGameObject& obj,CInventoryItem& supply,std::array<std::int32_t,3>& at){
    using namespace managed_supply;
    auto* weapon=dynamic_cast<CWeaponMagazined*>(&obj);const char* name=obj.cNameSect().c_str();
    const auto* entry=name?native_weapon::find(name):nullptr;const auto* spec=entry?native_weapon::private_spec(entry->section):nullptr;
    if(!weapon||!spec||!pm_native::class_exact(*weapon,spec->family)||!name||!obj.cName().c_str()||!handoff::generated_name(name,obj.cName().c_str(),obj.ID())||
       &supply.object()!=&obj||obj.H_Parent()||supply.m_pInventory||!obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||
       !obj.getEnabled()||!obj.getVisible()||!obj.Visual()||obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||obj.spawn_ini()||
       supply.IsQuestItem()||supply.is_helper_item()||supply.has_any_upgrades()||supply.GetDropManual()||!supply.CanTake()||!supply.CanTrade()||!supply.IsUsingCondition())return {};
    auto* e=dynamic_cast<CSE_ALifeItemWeaponMagazined*>(public_server(obj));if(!e)return {};
    const auto cls=pm_native::weapon_class(cartridge_recipe::Reader{},name,spec->family);if(!cls||obj.GetClassId()!=*cls)return {};
    const bool cop=*cls!=pm_native::direct_class(spec->family);
    if(!pm_native::entity_family(*e,spec->family,!cop))return {};
    if(cop&&(pm_native::entity_family(*e,spec->family,true)||!cop_equipment::ordinary(personal::Kind::weapon,*e,spec->family==native_weapon::Family::ak74)))return {};
    const auto value=LocalPM::loose_record(*weapon,*e);if(!value)return {};
    const auto& sim=ai().alife();
    if(!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||!e->can_save()||
       e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||
       e->RespawnTime||!e->children.empty()||(e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||e->m_ini_string.size()||!e->client_data.empty()||
       !e->m_upgrades.empty()||e->ID_Parent!=UINT16_MAX||sim.graph().level().object(obj.ID(),true)!=e||!Level().ObjectSpace.GetBoundingVolume().contains(obj.Position())||
       !inventory_native::ground_position(obj,at))return {};
    const auto& points=sim.graph().objects();if(!e->match_configuration()||e->m_tGraphID>=points.size()||points[e->m_tGraphID].objects().objects().count(e->ID))return {};
    return std::pair<CSE_ALifeItem*,personal::Item>{e,*value};
}
// Real original loose ammo box, not a peer count or a generated projectile.
std::optional<std::pair<CSE_ALifeItem*,personal::Item>> ordinary_ammo_source(CGameObject& obj,CInventoryItem& supply,std::array<std::int32_t,3>& at){
    using namespace managed_supply;
    auto* box=dynamic_cast<CWeaponAmmo*>(&obj);const char* name=obj.cNameSect().c_str();
    if(!box||!name||!obj.cName().c_str()||!handoff::generated_name(name,obj.cName().c_str(),obj.ID())||
       &supply.object()!=&obj||obj.H_Parent()||supply.m_pInventory||!obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||
       !obj.getEnabled()||!obj.getVisible()||!obj.Visual()||obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||obj.spawn_ini()||
       supply.IsQuestItem()||supply.is_helper_item()||supply.has_any_upgrades()||supply.GetDropManual()||!supply.CanTake()||!supply.CanTrade()||supply.IsUsingCondition())return {};
    auto* e=dynamic_cast<CSE_ALifeItemAmmo*>(public_server(obj));if(!e)return {};
    const auto value=LocalAmmo::loose_record(*box,*e);if(!value)return {};
    const auto recipe=ammo_recipe::read(*value);if(!recipe||obj.GetClassId()!=recipe->class_id)return {};
    const bool cop=recipe->class_id!=CLSID_OBJECT_AMMO;
    if(cop){if(typeid(*e)==typeid(CSE_ALifeItemAmmo)||!cop_equipment::ordinary(personal::Kind::ammo,*e))return {};}
    else if(typeid(*e)!=typeid(CSE_ALifeItemAmmo))return {};
    const auto& sim=ai().alife();
    if(!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||!e->can_save()||
       e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||
       e->RespawnTime||!e->children.empty()||(e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||e->m_ini_string.size()||!e->client_data.empty()||
       !e->m_upgrades.empty()||e->ID_Parent!=UINT16_MAX||sim.graph().level().object(obj.ID(),true)!=e||!Level().ObjectSpace.GetBoundingVolume().contains(obj.Position())||
       !inventory_native::ground_position(obj,at))return {};
    const auto& points=sim.graph().objects();if(!e->match_configuration()||e->m_tGraphID>=points.size()||points[e->m_tGraphID].objects().objects().count(e->ID))return {};
    return std::pair<CSE_ALifeItem*,personal::Item>{e,*value};
}
CSE_ALifeItem* ordinary_jacket_source(CGameObject& obj,CInventoryItem& supply,std::array<std::int32_t,3>& at,std::optional<personal::OutfitSection> value={}){
    using namespace managed_supply;
    const auto* section=jacket_recipe::section_for(value);if(!section)return nullptr;
    const auto config=jacket_native::config(value);const bool cop=config&&config->class_id==xray::make_clsid("E_STLK  ");
    if(typeid(obj)!=typeid(CStalkerOutfit)||&supply.object()!=&obj||obj.H_Parent()||supply.m_pInventory||
       !obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||!obj.getEnabled()||!obj.getVisible()||!obj.Visual()||
       !config||obj.GetClassId()!=config->class_id||!obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),section)||
       !obj.cName().c_str()||!handoff::generated_name(section,obj.cName().c_str(),obj.ID())||
       obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||obj.spawn_ini()||supply.IsQuestItem()||
       supply.is_helper_item()||supply.has_any_upgrades()||supply.GetDropManual()||!supply.CanTake()||!supply.CanTrade()||
       supply.GetCondition()!=1.f||!supply.IsUsingCondition()||supply.BaseSlot()!=OUTFIT_SLOT)return nullptr;
    const auto* outfit=dynamic_cast<const CStalkerOutfit*>(&obj);
    if(!config||!outfit||!jacket_native::mesh_exists(*config)||!obj.cNameVisual().c_str()||normalize_model(obj.cNameVisual().c_str())!=config->model||
       supply.Weight()!=config->weight||supply.Cost()!=config->cost||outfit->ef_equipment_type()!=config->equipment||outfit->get_artefact_count()!=config->artefacts)return nullptr;
    for(u32 n=0;n<ALife::eHitTypeMax;++n){const auto type=static_cast<ALife::EHitType>(n);
        if(outfit->GetDefHitTypeProtection(type)!=config->protection[n]||outfit->GetHitImmunity(type)!=config->immunity[n])return nullptr;}
    auto* e=dynamic_cast<CSE_ALifeItem*>(public_server(obj));
    const auto& sim=ai().alife();
    if(!e)return nullptr;
    const auto* alias=dynamic_cast<const CSE_ALifeItemCustomOutfit*>(e);
    if(cop){
        if(!alias||typeid(*alias)==typeid(CSE_ALifeItemCustomOutfit)||pSettings->line_exist(section,"story_id")||
           alias->m_tClassID!=config->class_id||personal::condition_word(alias->m_fCondition)!=personal::condition_word(1.f)||
           alias->m_fMass!=config->weight||alias->m_dwCost!=config->cost||alias->m_ef_equipment_type!=config->equipment||
           !alias->get_visual()||normalize_model(alias->get_visual())!=config->model||!alias->m_upgrades.empty()||
           !cop_equipment::ordinary(personal::Kind::jacket,*e))return nullptr;
    }else if(!jacket_native::native_entity(*e,*config))return nullptr;
    if(!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||!e->can_save()||
       e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||
       e->RespawnTime||!e->children.empty()||(e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||e->m_ini_string.size()||!e->client_data.empty()||e->ID_Parent!=UINT16_MAX||
       sim.graph().level().object(obj.ID(),true)!=e||!Level().ObjectSpace.GetBoundingVolume().contains(obj.Position())||
       !inventory_native::ground_position(obj,at))return nullptr;
    const auto& points=sim.graph().objects();return e->match_configuration()&&e->m_tGraphID<points.size()&&
        !points[e->m_tGraphID].objects().objects().count(e->ID)?e:nullptr;
}
CSE_ALifeItem* ordinary_echo_source(CGameObject& obj,CInventoryItem& supply,std::array<std::int32_t,3>& at){
    using namespace managed_supply;
    const auto config=echo_native::config();const bool cop=config&&config->class_id==xray::make_clsid("DET_SIMP");
    if(typeid(obj)!=typeid(CSimpleDetector)||&supply.object()!=&obj||obj.H_Parent()||supply.m_pInventory||
       !obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||!obj.getEnabled()||!obj.getVisible()||!obj.Visual()||
       !config||obj.GetClassId()!=config->class_id||!obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),echo_recipe::section)||
       !obj.cName().c_str()||!handoff::generated_name(echo_recipe::section,obj.cName().c_str(),obj.ID())||
       obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||obj.spawn_ini()||supply.IsQuestItem()||
       supply.is_helper_item()||supply.has_any_upgrades()||supply.GetDropManual()||!supply.CanTake()||!supply.CanTrade()||
       supply.GetCondition()!=1.f||supply.BaseSlot()!=DETECTOR_SLOT)return nullptr;
    const auto* detector=dynamic_cast<const CSimpleDetector*>(&obj);
    if(!config||!detector||!echo_native::mesh_exists(*config)||!obj.cNameVisual().c_str()||normalize_model(obj.cNameVisual().c_str())!=config->model||
       supply.Weight()!=config->weight||supply.Cost()!=config->cost||supply.IsUsingCondition()!=config->use_condition||detector->ef_detector_type()!=1||
       !detector->OXRMP_StockLooseDetectorOff(config->af,config->zone,config->visible,config->decay))return nullptr;
    for(u32 n=0;n<ALife::eHitTypeMax;++n)if(detector->GetHitImmunity(static_cast<ALife::EHitType>(n))!=config->immunity[n])return nullptr;
    auto* e=dynamic_cast<CSE_ALifeItem*>(public_server(obj));const auto& sim=ai().alife();
    if(!e)return nullptr;
    const auto* alias=dynamic_cast<const CSE_ALifeItemDetector*>(e);
    if(cop){
        if(!alias||typeid(*alias)==typeid(CSE_ALifeItemDetector)||pSettings->line_exist(echo_recipe::section,"story_id")||
           alias->m_tClassID!=config->class_id||alias->m_fCondition!=1.f||alias->m_fMass!=config->weight||alias->m_dwCost!=config->cost||
           alias->m_ef_detector_type!=1||!alias->get_visual()||normalize_model(alias->get_visual())!=config->model||!alias->m_upgrades.empty()||
           !cop_equipment::ordinary(personal::Kind::echo,*e))return nullptr;
    }else if(!echo_native::native_entity(*e,*config))return nullptr;
    if(!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||!e->can_save()||
       e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||
       e->RespawnTime||!e->children.empty()||(e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||e->m_ini_string.size()||!e->client_data.empty()||e->ID_Parent!=UINT16_MAX||
       sim.graph().level().object(obj.ID(),true)!=e||!Level().ObjectSpace.GetBoundingVolume().contains(obj.Position())||
       !inventory_native::ground_position(obj,at))return nullptr;
    const auto& points=sim.graph().objects();return e->match_configuration()&&e->m_tGraphID<points.size()&&
        !points[e->m_tGraphID].objects().objects().count(e->ID)?e:nullptr;
}
// Only an already visible, ordinary native pristine Jellyfish can be
// removed. Use the same exact Level/ALife/CSE source lifecycle as the
// existing loose equipment transactions; no guessed detector row.
CSE_ALifeItem* ordinary_medusa_source(CGameObject& obj,CInventoryItem& supply,std::array<std::int32_t,3>& at,
        std::shared_ptr<const pickup::AnomalySource>* anomaly=nullptr){
    if(anomaly)anomaly->reset();
    using namespace managed_supply;
    const auto config=medusa_native::config();
    if(!config||(config->class_id==medusa_native::cop_class?typeid(obj)!=typeid(CGraviArtefact):typeid(obj)!=typeid(CElectricBall))||
       &supply.object()!=&obj||obj.H_Parent()||supply.m_pInventory||
       !obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||!obj.getEnabled()||!obj.getVisible()||!obj.Visual()||
       obj.GetClassId()!=config->class_id||!obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),medusa_recipe::section)||
       !obj.cName().c_str()||!handoff::generated_name(medusa_recipe::section,obj.cName().c_str(),obj.ID())||
       obj.story_id()!=INVALID_STORY_ID||bool(obj.GetScriptBinderObject())!=config->script_binding||obj.spawn_ini()||supply.IsQuestItem()||
       supply.is_helper_item()||supply.has_any_upgrades()||supply.GetDropManual()||!supply.CanTake()||!supply.CanTrade()||
       supply.GetCondition()!=1.f||!supply.Belt())return nullptr;
    auto* a=obj.cast_artefact();
    if(!a||static_cast<CGameObject*>(a)!=&obj||!a->CanBeInvisible()||!a->OXRMP_DetectorRevealOwner()||
       !config||!medusa_native::mesh_exists(*config)||!obj.cNameVisual().c_str()||
       normalize_model(obj.cNameVisual().c_str())!=config->model||!medusa_native::numeric_exact(*a,*config))return nullptr;
    auto* e=dynamic_cast<CSE_ALifeItem*>(public_server(obj));const auto& sim=ai().alife();
    if(!e||!medusa_native::native_entity(*e,*config)||!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||!e->can_save()||
       e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||
       e->RespawnTime||!e->children.empty()||e->m_ini_file||e->m_ini_string.size()||!e->client_data.empty()||e->ID_Parent!=UINT16_MAX||
       sim.graph().level().object(obj.ID(),true)!=e||!Level().ObjectSpace.GetBoundingVolume().contains(obj.Position())||
       !inventory_native::ground_position(obj,at))return nullptr;
    // Original native ARTEFACT may have the ordinary client binder. Prove
    // its actual loaded removal callback and exact no-story/no-anomaly
    // ownership before the stock destruction, never bypass the binder.
    if(config->script_binding&&!cop_medusa::ordinary(obj.ID(),&obj)){
        const auto managed=cop_medusa::anomaly_source(obj.ID(),obj);if(!managed)return nullptr;
        if(anomaly)*anomaly=std::make_shared<const pickup::AnomalySource>(*managed);
    }
    const auto& points=sim.graph().objects();return e->match_configuration()&&e->m_tGraphID<points.size()&&
        !points[e->m_tGraphID].objects().objects().count(e->ID)?e:nullptr;
}
#endif
bool visible_jacket(CGameObject& obj,const CSE_Abstract& expected) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        // Reuse the SAME strict native loose/pristine predicate as pickup.
        // Exact type excludes a Luabind wrapper: can_save/match_configuration
        // here are native field reads, not extra arbitrary script callbacks.
        if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel||!Level().Server||!g_ai_space||
           !g_ai_space->get_alife()||!ai().alife().initialized()||state().stock_edges.pending(obj.ID()))return false;
        auto* item=smart_cast<CInventoryItem*>(&obj);std::array<std::int32_t,3> at{};
        const auto actual=obj.cNameSect();const auto value=actual.c_str()&&!std::strcmp(actual.c_str(),managed_supply::jacket_recipe::sunrise_section)?
            std::optional<personal::OutfitSection>{personal::OutfitSection::sunrise}:std::nullopt;
        return item&&static_cast<const CSE_Abstract*>(ordinary_jacket_source(obj,*item,at,value))==&expected;
    }catch(...){return false;}
#else
    (void)obj;(void)expected;return false;
#endif
}
bool visible_echo(CGameObject& obj,const CSE_Abstract& expected) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel||!Level().Server||!g_ai_space||
           !g_ai_space->get_alife()||!ai().alife().initialized()||state().stock_edges.pending(obj.ID()))return false;
        auto* item=smart_cast<CInventoryItem*>(&obj);std::array<std::int32_t,3> at{};
        return item&&static_cast<const CSE_Abstract*>(ordinary_echo_source(obj,*item,at))==&expected;
    }catch(...){return false;}
#else
    (void)obj;(void)expected;return false;
#endif
}
bool confirm_promoted_jacket(std::uint16_t id,const void* registry,const void* exact_cse,const lifetime::Mark& birth,
        const std::array<std::int32_t,3>& origin) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!birth.alive()||!exact_cse||!registry||!id||id==UINT16_MAX||!native::is_host()||!sync_context()||
           !g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||!Level().Server||!g_actor)return false;
        const auto& actual_registry=ai().alife().objects();
        if(&actual_registry!=registry||static_cast<const CSE_Abstract*>(actual_registry.object(id,true))!=exact_cse||
           Level().Server->ID_to_entity(id)!=exact_cse)return false;
        auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(id));
        auto* item=obj?smart_cast<CInventoryItem*>(obj):nullptr;std::array<std::int32_t,3> at{};
        auto* entity=item?ordinary_jacket_source(*obj,*item,at):nullptr;
        if(!entity||static_cast<const CSE_Abstract*>(entity)!=exact_cse||!ground_loot::within_cm(origin,at,300))return false;
        // Exact stock online identity and genuine existing native palette,
        // with no insertion into the old six-supply public ground registry.
        return native_world_props::confirm_loose_jacket(*g_actor,*obj,*entity,native::connection_epoch(),native::ground_generation());
    }catch(...){return false;}
#else
    (void)id;(void)registry;(void)exact_cse;(void)birth;(void)origin;return false;
#endif
}
bool confirm_promoted_echo(std::uint16_t id,const void* registry,const void* exact_cse,const lifetime::Mark& birth,
        const std::array<std::int32_t,3>& origin) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!birth.alive()||!exact_cse||!registry||!id||id==UINT16_MAX||!native::is_host()||!sync_context()||
           !g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||!Level().Server||!g_actor)return false;
        const auto& actual_registry=ai().alife().objects();
        if(&actual_registry!=registry||static_cast<const CSE_Abstract*>(actual_registry.object(id,true))!=exact_cse||
           Level().Server->ID_to_entity(id)!=exact_cse)return false;
        auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(id));
        auto* item=obj?smart_cast<CInventoryItem*>(obj):nullptr;std::array<std::int32_t,3> at{};
        auto* entity=item?ordinary_echo_source(*obj,*item,at):nullptr;
        if(!entity||static_cast<const CSE_Abstract*>(entity)!=exact_cse||!ground_loot::within_cm(origin,at,300))return false;
        // Actual same native online detector, stock off and pristine,
        // genuine OV13 palette. Never publish a fake legacy ground token.
        return native_world_props::confirm_loose_echo(*g_actor,*obj,*entity,native::connection_epoch(),native::ground_generation());
    }catch(...){return false;}
#else
    (void)id;(void)registry;(void)exact_cse;(void)birth;(void)origin;return false;
#endif
}
// Only a real stock-generated, pristine S_FOOD instance is transferable
// from public custody to a private bag. Its original scripted server object
// is destroyed by the existing stock path, never reinterpreted as a plain CSE.
bool exact_cop_food(CGameObject& obj,CInventoryItem& supply,const CSE_ALifeItem& entity,const resident_inventory::SupplyRecipe& recipe,const CInventoryBox* box=nullptr){
    using Native=resident_inventory::NativeSupply;
    if(recipe.cls!=Native::cop_food||typeid(obj)!=typeid(CFoodItem)||obj.GetClassId()!=recipe.cls||
       entity.m_tClassID!=recipe.cls||typeid(entity)==typeid(CSE_ALifeItem)||!pSettings||
       pSettings->line_exist(recipe.section,"story_id")||entity.m_ini_string.size()||
       (entity.m_ini_file&&!entity.m_ini_file->sections().empty())||
       entity.m_story_id!=INVALID_STORY_ID||entity.m_spawn_story_id!=INVALID_SPAWN_STORY_ID||
       !entity.s_name.c_str()||std::strcmp(entity.s_name.c_str(),recipe.section)||
       !obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),recipe.section)||
       &supply.object()!=&obj||obj.H_Parent()!=box||supply.m_pInventory||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||
       obj.object_removed()||(box?(obj.getVisible()||obj.getEnabled()):(!obj.getVisible()||!obj.getEnabled()))||obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||
       obj.spawn_ini()||supply.IsQuestItem()||supply.is_helper_item()||supply.has_any_upgrades()||supply.GetDropManual()||!supply.CanTake()||!supply.CanTrade()||
       supply.GetCondition()!=1.f||entity.m_fCondition!=1.f||supply.Weight()!=entity.m_fMass||supply.Cost()!=entity.m_dwCost||
       !supply.cast_eatable_item()||supply.cast_eatable_item()->GetRemainingUses()!=1||supply.cast_eatable_item()->GetMaxUses()!=1)return false;
    return cop_supply::ordinary(entity);
}
#include "host_ruck_transfer_source.inc"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace {
// The genuinely registered contained item is not a ground object. Parent
// and actual inventory membership are separately verified by each caller;
// this is the exact native value/stock script classification only.
std::optional<HostTypedSource> parented_loot_typed(CInventoryItem& supply,CGameObject& owner,CSE_ALifeDynamicObject& parent){
    using namespace managed_supply;
    auto& obj=supply.object();const auto id=obj.ID();const auto* section=obj.cNameSect().c_str();
    if(!dynamic_cast<CWeaponMagazined*>(&obj)&&!dynamic_cast<CWeaponAmmo*>(&obj))return {};
    if(!parent.owner||parent.ID!=owner.ID()||!id||id==UINT16_MAX||!section||!*section||!pSettings||
       !pSettings->section_exist(section)||pSettings->line_exist(section,"story_id")||
       !obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||
       obj.getVisible()||obj.getEnabled()||obj.H_Parent()!=&owner||!obj.Visual()||!obj.cName().c_str()||
       !handoff::generated_name(section,obj.cName().c_str(),id)||obj.story_id()!=INVALID_STORY_ID||obj.GetScriptBinderObject()||obj.spawn_ini()||
       supply.IsQuestItem()||supply.is_helper_item()||supply.has_any_upgrades()||supply.GetDropManual()||!supply.CanTake()||!supply.CanTrade()||
       Level().Objects.net_Find(id)!=&obj||state().stock_edges.pending(id))return {};
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
    if(!e||!server_custody(*e,*parent.owner,sim.objects().object(id,true),&parent,id,section,parent.ID)||
       e->m_tClassID!=obj.GetClassId()||!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||e->m_story_id!=INVALID_STORY_ID||
       e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||e->RespawnTime||
       !e->children.empty()||e->m_ini_string.size()||(e->m_ini_file&&!e->m_ini_file->sections().empty())||
       !e->client_data.empty()||!e->m_upgrades.empty()||!e->name_replace()||!handoff::generated_name(section,e->name_replace(),id)||
       sim.graph().level().object(id,true)||!cop_box::no_story_or_treasure(id))return {};
    const auto& points=sim.graph().objects();if(e->m_tGraphID>=points.size()||points[e->m_tGraphID].objects().objects().count(id))return {};
    HostTypedSource source;source.entity=e;
    if(auto* stock=dynamic_cast<CWeaponMagazined*>(&obj)){
        auto* native=dynamic_cast<CSE_ALifeItemWeaponMagazined*>(e);
        const auto* entry=native_weapon::find(section);const auto* spec=entry?native_weapon::private_spec(entry->section):nullptr;
        if(!spec||!native||!supply.IsUsingCondition()||stock->GetState()!=CHUDState::eHidden||
           stock->GetNextState()!=CHUDState::eHidden||native->wpn_state!=CHUDState::eHidden)return {};
        const auto cls=pm_native::weapon_class(cartridge_recipe::Reader{},section,spec->family);
        if(!cls||obj.GetClassId()!=*cls||!pm_native::class_exact(*stock,spec->family))return {};
        source.alias=*cls!=pm_native::direct_class(spec->family);
        if(!pm_native::entity_family(*native,spec->family,!source.alias)||
           (source.alias&&(pm_native::entity_family(*native,spec->family,true)||!cop_equipment::ordinary(personal::Kind::weapon,*native,spec->family==native_weapon::Family::ak74))))return {};
        const auto row=LocalPM::loose_record(*stock,*native);if(!row)return {};
        source.item={personal::Kind::weapon,{},row,{}};
    }else if(auto* stock=dynamic_cast<CWeaponAmmo*>(&obj)){
        auto* native=dynamic_cast<CSE_ALifeItemAmmo*>(e);if(!native||supply.IsUsingCondition())return {};
        const auto row=LocalAmmo::loose_record(*stock,*native);if(!row)return {};
        const auto cfg=ammo_recipe::read(*row);if(!cfg||obj.GetClassId()!=cfg->class_id)return {};
        source.alias=cfg->class_id!=CLSID_OBJECT_AMMO;
        if(source.alias?(typeid(*native)==typeid(CSE_ALifeItemAmmo)||!cop_equipment::ordinary(personal::Kind::ammo,*native)):typeid(*native)!=typeid(CSE_ALifeItemAmmo))return {};
        source.item={personal::Kind::ammo,{},{},row};
    }else return {};
    if((!source.alias&&e->m_ini_file)||!pickup::valid_host_transfer_item(source.item)||!e->can_save()||!e->match_configuration())return {};
    return source;
}
template<class Child> bool retain_loot_stock_counts(Child& row,const CGameObject& obj,const CSE_ALifeItem& entity){
    if(const auto* stock=dynamic_cast<const CWeaponAmmo*>(&obj)){
        const auto* native=dynamic_cast<const CSE_ALifeItemAmmo*>(&entity);if(!native)return false;
        row.stock_counts=std::array<u32,4>{{stock->m_boxCurr,stock->m_boxSize,native->a_elapsed,native->m_boxSize}};
    }else if(const auto* stock=dynamic_cast<const CWeapon*>(&obj)){
        const auto* native=dynamic_cast<const CSE_ALifeItemWeapon*>(&entity);
        if(!native||stock->GetAmmoElapsed()<0||stock->GetAmmoMagSize()<0)return false;
        row.stock_counts=std::array<u32,4>{{u32(stock->GetAmmoElapsed()),u32(stock->GetAmmoMagSize()),native->a_elapsed,native->a_current}};
    }
    return true;
}
}
#endif
#include "corpse_ruck_source.inc"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
// Exact original registration, not a private base CSE masquerading as
// Lua se_eatable. All ordinary source checks run before stock creation.
CopDropBegin begin_cop_drop(CActor& actor,lifetime::Mark bag,lifetime::Mark source,personal::Kind kind,u32 node,u32 graph)noexcept{
    namespace wd=managed_supply::world_drop;using S=wd::Status;
    bool invoked=false;
    try{
        const auto recipe=resident_inventory::NativeSupply::private_recipe(kind);
        if(!wd::supported(kind)||!recipe||recipe->cls!=resident_inventory::NativeSupply::cop_food||!bag.alive()||!source.alive()||bag.same(source)||
           &actor==g_actor||!actor.g_Alive()||!g_actor||!g_actor->g_Alive()||!native::is_host()||!sync_context()||!reconcile_stock()||
           !psNET_direct_connect||!OnServer()||wd::journal().blocked()||pickup::journal().blocked()||managed_supply::npc_handoff::journal().blocked()||
           !g_ai_space||!g_ai_space->get_alife()||!g_ai_space->get_level_graph()||!g_ai_space->get_game_graph()||!g_ai_space->get_cross_table()||
           pSettings->line_exist(recipe->section,"story_id")||pSettings->line_exist(recipe->section,"spawn_ini")||
           !host_ruck_anchor()||!g_actor->OXRMP_OriginalMedkitTakeCallback(recipe->cls))return {};
        const auto& sim=ai().alife();const auto& map=ai().level_graph();const auto& cross=ai().cross_table();const auto& game=ai().game_graph();
        const auto point=actor.Position();const auto* canonical=sim.graph().actor();
        auto* spawn_owner=canonical?stock_spawn_owner(*canonical):nullptr;
        if(!spawn_owner||!std::isfinite(sim.online_distance())||
           canonical->o_Position.distance_to_sqr(g_actor->Position())>1.f||point.distance_to(canonical->o_Position)+1.f>=sim.online_distance()||
           !Level().ObjectSpace.GetBoundingVolume().contains(point)||!map.valid_vertex_position(point)||
           !map.valid_vertex_id(node)||node>=cross.header().level_vertex_count()||map.vertex_id(point)!=node||!map.inside(node,point)||
           cross.vertex(node).game_vertex_id()!=graph||!game.valid_vertex_id(graph)||game.vertex(graph)->level_id()!=map.level_id()||sim.graph().level().level_id()!=map.level_id())return {};
        for(const auto f:{point.x,point.y,point.z})if(!std::isfinite(f)||std::abs(f)>100000.f)return {};
        // Pinned stock alife():create with parent -1 calls stock spawn_item
        // and original on_register/on_spawn; native switch manager owns
        // subsequent actual local object creation and public physics.
        invoked=true;
        auto* raw=CALifeSimulator__spawn_item2(spawn_owner,recipe->section,point,node,GameGraph::_GRAPH_ID(graph),UINT16_MAX);
        auto* item=dynamic_cast<CSE_ALifeItem*>(raw);auto& registry=sim.objects();
        if(!item||!item->ID||item->ID==UINT16_MAX||typeid(*item)==typeid(CSE_ALifeItem)||item->ID_Parent!=UINT16_MAX||
           item->attached()||!item->children.empty()||item->m_tClassID!=recipe->cls||!item->m_bALifeControl||!item->m_bDirectControl||
           item->m_alife_simulator!=&sim||item->m_tSpawnID!=ALife::_SPAWN_ID(-1)||item->m_story_id!=INVALID_STORY_ID||
           item->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||item->m_fCondition!=1.f||!item->s_name.c_str()||std::strcmp(item->s_name.c_str(),recipe->section)||
           registry.object(item->ID,true)!=item||item->m_tGraphID!=graph||sim.graph().level().object(item->ID,true)!=item||
           item->redundant()||!item->can_save()||!item->can_switch_online()||!item->used_ai_locations()||!cop_supply::ordinary(*item)||!cop_box::no_treasure(item->ID))return {S::recovery,{}};
        const auto id=item->ID;const auto& points=sim.graph().objects();
        if(graph>=points.size()||item->m_bOnline||item->owner||Level().Server->ID_to_entity(id)||Level().Objects.net_Find(id)||
           points[graph].objects().objects().find(id)==points[graph].objects().objects().end()||
           points[graph].objects().objects().at(id)!=item||!ready_promoted(id,kind))return {S::recovery,{}};
        const wd::Key key{&registry,static_cast<const CSE_Abstract*>(item),id,source,bag,
            {static_cast<std::int32_t>(std::lround(point.x*100.f)),static_cast<std::int32_t>(std::lround(point.y*100.f)),static_cast<std::int32_t>(std::lround(point.z*100.f))},kind};
        if(!wd::journal().begin(key,wd::Clock::now())||!wd::journal().adopted(key))return {S::recovery,{}};
        return {S::pending,key};
    }catch(...){return {invoked?S::recovery:S::denied,{}};}
}
managed_supply::world_drop::Status poll_cop_drop(const managed_supply::world_drop::Key& key)noexcept{
    namespace wd=managed_supply::world_drop;using S=wd::Status;
    try{
        auto& journal=wd::journal();const auto pending=journal.pending(key,wd::Clock::now());if(pending!=S::pending)return pending;
        const auto recipe=resident_inventory::NativeSupply::private_recipe(key.kind);
        if(!recipe||recipe->cls!=resident_inventory::NativeSupply::cop_food||!native::is_host()||!sync_context()||
           !g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||!Level().Server)return S::recovery;
        auto& sim=ai().alife();auto& registry=sim.objects();if(&registry!=key.registry)return S::recovery;
        auto* item=dynamic_cast<CSE_ALifeItem*>(registry.object(key.id,true));
        if(!item||static_cast<const CSE_Abstract*>(item)!=key.entity||item->ID_Parent!=UINT16_MAX||item->attached()||
           item->m_alife_simulator!=&sim||item->m_tClassID!=recipe->cls||item->m_fCondition!=1.f||item->m_story_id!=INVALID_STORY_ID||
           !item->s_name.c_str()||std::strcmp(item->s_name.c_str(),recipe->section)||!item->children.empty()||!item->m_bALifeControl||
           item->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||sim.graph().level().object(key.id,true)!=item)return S::recovery;
        const auto* server_row=Level().Server->ID_to_entity(key.id);auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(key.id));
        if(!item->m_bOnline)return !server_row&&!obj?S::pending:S::recovery;
        if(server_row!=item)return S::recovery;
        if(!obj||!obj->getReady()||!obj->is_spawned())return S::pending;
        auto* supply=smart_cast<CInventoryItem*>(obj);
        std::uint64_t section{};std::array<std::int32_t,3> at{};
        if(!supply||public_server(*obj)!=item||!exact_cop_food(*obj,*supply,*item,*recipe)||!cop_box::no_treasure(key.id)||
           !actual(key.id,section,at)||section!=section_id(recipe->section)||!ground_loot::within_cm(key.origin,at,300))return S::recovery;
        // Temporary visual/projection pressure must not abandon the same
        // actual public object; the exact birth journal still owns this
        // pending escrow and its bounded original deadline.
        if(!make_projection_room(key.id)||!stock_admit(key.id)||!actual_visual(key.id,section,at)||!remember_promoted(key.id))return S::pending;
        // This is a true independent public stock birth and scene token.
        // The private escrow is still alive until the exact caller consumes
        // this confirmed public receipt and retires the original child.
        return S::applied;
    }catch(...){return S::recovery;}
}
// Original stock gear uses the installed Lua se_item subclasses and
// native model/config, not a released plain private CSE. Restrict its
// fresh-spawn state to pristine inactive items; no quantized wear repair.
bool cop_gear_drop_ready(const personal::Item& row,bool full)noexcept{
    try{
        if(!managed_supply::world_drop::public_passive_gear(row)||!pSettings||!g_actor||!host_ruck_anchor())return false;
        const auto recipe=host_credit_recipe(row.kind,{},row);
        return recipe&&(recipe->outfit||recipe->echo)&&!pSettings->line_exist(recipe->section,"story_id")&&
            !pSettings->line_exist(recipe->section,"spawn_ini")&&!item_script_policy::protected_section(pSettings,recipe->section)&&
            (!full||g_actor->OXRMP_OriginalMedkitTakeCallback(recipe->cls));
    }catch(...){return false;}
}
CopDropBegin begin_cop_gear_drop(CActor& actor,lifetime::Mark bag,lifetime::Mark source,const personal::Item& row,u32 node,u32 graph)noexcept{
    namespace wd=managed_supply::world_drop;using S=wd::Status;
    bool invoked=false;
    try{
        if(!cop_gear_drop_ready(row,true)||!bag.alive()||!source.alive()||bag.same(source)||
           &actor==g_actor||!actor.g_Alive()||!g_actor->g_Alive()||!native::is_host()||!sync_context()||!reconcile_stock()||
           !psNET_direct_connect||!OnServer()||wd::journal().blocked()||pickup::journal().blocked()||
           managed_supply::npc_handoff::journal().blocked()||!g_ai_space||!g_ai_space->get_alife()||
           !g_ai_space->get_level_graph()||!g_ai_space->get_game_graph()||!g_ai_space->get_cross_table())return {};
        const auto recipe=host_credit_recipe(row.kind,{},row);if(!recipe)return {};
        const auto& sim=ai().alife();const auto& map=ai().level_graph();const auto& cross=ai().cross_table();const auto& game=ai().game_graph();
        const auto point=actor.Position();const auto* canonical=sim.graph().actor();auto* spawn_owner=canonical?stock_spawn_owner(*canonical):nullptr;
        if(!spawn_owner||!std::isfinite(sim.online_distance())||
           canonical->o_Position.distance_to_sqr(g_actor->Position())>1.f||point.distance_to(canonical->o_Position)+1.f>=sim.online_distance()||
           !Level().ObjectSpace.GetBoundingVolume().contains(point)||!map.valid_vertex_position(point)||
           !map.valid_vertex_id(node)||node>=cross.header().level_vertex_count()||map.vertex_id(point)!=node||!map.inside(node,point)||
           cross.vertex(node).game_vertex_id()!=graph||!game.valid_vertex_id(graph)||game.vertex(graph)->level_id()!=map.level_id()||sim.graph().level().level_id()!=map.level_id())return {};
        for(const auto f:{point.x,point.y,point.z})if(!std::isfinite(f)||std::abs(f)>100000.f)return {};
        invoked=true;
        auto* raw=CALifeSimulator__spawn_item2(spawn_owner,recipe->section,point,node,GameGraph::_GRAPH_ID(graph),UINT16_MAX);
        auto* item=dynamic_cast<CSE_ALifeItem*>(raw);auto& registry=sim.objects();
        if(!item||!item->ID||item->ID==UINT16_MAX||item->ID_Parent!=UINT16_MAX||item->attached()||!item->children.empty()||
           item->m_tClassID!=recipe->cls||!item->m_bALifeControl||!item->m_bDirectControl||item->m_alife_simulator!=&sim||
           item->m_tSpawnID!=ALife::_SPAWN_ID(-1)||item->m_story_id!=INVALID_STORY_ID||item->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||
           item->m_fCondition!=1.f||!item->s_name.c_str()||std::strcmp(item->s_name.c_str(),recipe->section)||
           registry.object(item->ID,true)!=item||item->m_tGraphID!=graph||sim.graph().level().object(item->ID,true)!=item||
           item->redundant()||!item->can_save()||!item->can_switch_online()||!item->used_ai_locations()||
           !item->m_upgrades.empty()||item->m_ini_string.size()||(item->m_ini_file&&!item->m_ini_file->sections().empty())||
           !cop_equipment::ordinary(row.kind,*item))return {S::recovery,{}};
        if(recipe->outfit){
            const auto* outfit=dynamic_cast<const CSE_ALifeItemCustomOutfit*>(item);
            if(!outfit||typeid(*outfit)==typeid(CSE_ALifeItemCustomOutfit)||
               outfit->m_ef_equipment_type!=recipe->outfit->equipment||outfit->m_fMass!=recipe->outfit->weight||
               outfit->m_dwCost!=recipe->outfit->cost||!outfit->get_visual()||normalize_model(outfit->get_visual())!=recipe->outfit->model)return {S::recovery,{}};
        }else if(recipe->echo){
            const auto* echo=dynamic_cast<const CSE_ALifeItemDetector*>(item);
            if(!echo||typeid(*echo)==typeid(CSE_ALifeItemDetector)||echo->m_ef_detector_type!=1||
               echo->m_fMass!=recipe->echo->weight||echo->m_dwCost!=recipe->echo->cost||!echo->get_visual()||
               normalize_model(echo->get_visual())!=recipe->echo->model)return {S::recovery,{}};
        }else return {S::recovery,{}};
        const auto id=item->ID;const auto& points=sim.graph().objects();
        if(graph>=points.size()||item->m_bOnline||item->owner||Level().Server->ID_to_entity(id)||Level().Objects.net_Find(id)||
           points[graph].objects().objects().find(id)==points[graph].objects().objects().end()||
           points[graph].objects().objects().at(id)!=item||!ready_promoted(id,row.kind))return {S::recovery,{}};
        const wd::Key key{&registry,static_cast<const CSE_Abstract*>(item),id,source,bag,
            {static_cast<std::int32_t>(std::lround(point.x*100.f)),static_cast<std::int32_t>(std::lround(point.y*100.f)),static_cast<std::int32_t>(std::lround(point.z*100.f))},row.kind};
        if(!wd::journal().begin(key,wd::Clock::now())||!wd::journal().adopted(key))return {S::recovery,{}};
        return {S::pending,key};
    }catch(...){return {invoked?S::recovery:S::denied,{}};}
}
managed_supply::world_drop::Status poll_cop_gear_drop(const managed_supply::world_drop::Key& key,const personal::Item& row)noexcept{
    namespace wd=managed_supply::world_drop;using S=wd::Status;
    try{
        auto& journal=wd::journal();const auto pending=journal.pending(key,wd::Clock::now());if(pending!=S::pending)return pending;
        const auto recipe=host_credit_recipe(row.kind,{},row);
        if(key.kind!=row.kind||!wd::public_passive_gear(row)||!recipe||!native::is_host()||!sync_context()||
           !g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||!Level().Server||!g_actor)return S::recovery;
        auto& sim=ai().alife();auto& registry=sim.objects();if(&registry!=key.registry)return S::recovery;
        auto* entity=dynamic_cast<CSE_ALifeItem*>(registry.object(key.id,true));
        if(!entity||static_cast<const CSE_Abstract*>(entity)!=key.entity||entity->ID_Parent!=UINT16_MAX||entity->attached()||
           entity->m_alife_simulator!=&sim||entity->m_tClassID!=recipe->cls||entity->m_fCondition!=1.f||entity->m_story_id!=INVALID_STORY_ID||
           !entity->s_name.c_str()||std::strcmp(entity->s_name.c_str(),recipe->section)||!entity->children.empty()||
           !entity->m_bALifeControl||entity->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||sim.graph().level().object(key.id,true)!=entity)return S::recovery;
        const auto* server_row=Level().Server->ID_to_entity(key.id);auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(key.id));
        if(!entity->m_bOnline)return !server_row&&!obj?S::pending:S::recovery;
        if(server_row!=entity)return S::recovery;
        if(!obj||!obj->getReady()||!obj->is_spawned())return S::pending;
        auto* item=smart_cast<CInventoryItem*>(obj);std::array<std::int32_t,3> at{};
        if(!item||public_server(*obj)!=entity||
           (recipe->outfit?ordinary_jacket_source(*obj,*item,at,row.native_outfit):ordinary_echo_source(*obj,*item,at))!=entity||
           !ground_loot::within_cm(key.origin,at,300))return S::recovery;
        // Real original retail world-props scene, not a food token. Reuse
        // exact source and current installed physical palette; bounded wait
        // for its native renderer while the public object remains locked.
        const auto kind=recipe->outfit?native_world_props::SourceKind::retail_jacket:native_world_props::SourceKind::retail_echo;
        if(!native_world_props::confirm_loose_gear(*g_actor,*obj,*entity,native::connection_epoch(),native::ground_generation(),kind))return S::pending;
        return S::applied;
    }catch(...){return S::recovery;}
}
#else
bool cop_gear_drop_ready(const personal::Item&,bool)noexcept{return false;}
CopDropBegin begin_cop_gear_drop(CActor&,lifetime::Mark,lifetime::Mark,const personal::Item&,u32,u32)noexcept{return {};}
managed_supply::world_drop::Status poll_cop_gear_drop(const managed_supply::world_drop::Key&,const personal::Item&)noexcept{return managed_supply::world_drop::Status::recovery;}
CopDropBegin begin_cop_drop(CActor&,lifetime::Mark,lifetime::Mark,personal::Kind,u32,u32)noexcept{return {};}
managed_supply::world_drop::Status poll_cop_drop(const managed_supply::world_drop::Key&)noexcept{return managed_supply::world_drop::Status::recovery;}
#endif
std::optional<pickup::Key> begin_pickup(CActor& actor,lifetime::Mark bag,personal::Kind kind,const std::function<bool(const personal::Item&)>& weapon_preflight,std::optional<personal::OutfitSection> outfit,bool either_outfit) noexcept{
    try{
        const bool jacket=kind==personal::Kind::jacket,echo=kind==personal::Kind::echo,medusa=kind==personal::Kind::medusa,weapon=kind==personal::Kind::weapon,ammo=kind==personal::Kind::ammo;const auto recipe=resident_inventory::NativeSupply::private_recipe(kind);
        if(!pickup::supported(kind)||(!recipe&&!jacket&&!echo&&!medusa&&!weapon&&!ammo)||(weapon||ammo)!=bool(weapon_preflight)||
           (either_outfit&&(!jacket||outfit))||(outfit&&(!jacket||*outfit!=personal::OutfitSection::sunrise)))return {};
#if !defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(jacket||echo||medusa||weapon||ammo)return {};
#endif
        if(!native::is_host()||!sync_context()||!bag.alive()||pickup::journal().blocked()||managed_supply::world_drop::journal().blocked()||
           &actor==g_actor||!actor.g_Alive()||!g_pGamePersistent||!g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||
           !psNET_direct_connect||!OnServer()||Level().IsDemoPlayStarted()||Level().IsDemoPlayFinished()||!Level().Server||!reconcile_stock()||
           (!jacket&&!echo&&!medusa&&!weapon&&!ammo&&!recipe))return {};
        auto* local=Level().Server->GetServerClient();if(!local||local->ID.value()!=1||!local->flags.bLocal||!local->flags.bConnected||
            Level().Server->ID_to_client(local->ID)!=local||!ai().alife().graph().actor()||ai().alife().graph().actor()->owner!=local)return {};
        // Current native stance + accepted first-eye orientation. Reuse the
        // same real CDB and dynamic stock blockers as typed dialogue contact.
        auto* support=actor.character_physics_support();auto* mv=support?support->movement():nullptr;
        if(!actor.cam_FirstEye()||actor.cam_FirstEye()!=actor.cam_Active()||!mv||mv->BoxID()>=3||!pSettings||!pSettings->line_exist("actor","camera_height_factor"))return {};
        Fvector extent;mv->Box().getsize(extent);const auto* raw=pSettings->r_string("actor","camera_height_factor");
        const auto height=raw?guest_actor::view_contract::height_config(raw,extent.y,cammera_into_collision_shift):std::nullopt;
        if(!height||pSettings->r_float("actor","camera_height_factor")!=height->factor)return {};
        geom::Eye eye;eye.foot=eye.origin=actor.Position();eye.origin.y+=height->height;eye.direction=actor.cam_FirstEye()->Direction();
        const float len=eye.direction.magnitude();if(!std::isfinite(len)||len<.01f)return {};eye.direction.mul(1.f/len);
        const auto* mesh=Level().ObjectSpace.GetStaticModel();if(!mesh)return {};
        const auto& sim=ai().alife();auto& list=Level().Objects;const auto count=list.o_count();if(count>8192)return {};
        // A hit on an actual inventory item pins *that object*, even if its
        // kind, metadata, or current owner later disqualifies it. Never take
        // a different item under the guise of picking up the one in view.
        const IGameObject* direct_item=nullptr;
        collide::rq_result direct{};
        if(Level().ObjectSpace.RayPick(eye.origin,eye.direction,3.f,collide::rqtBoth,direct,&actor)){
            if(!std::isfinite(direct.range)||direct.range<0.f||direct.range>3.f)return {};
            if(direct.O&&smart_cast<CInventoryItem*>(direct.O))direct_item=direct.O;
        }
        CGameObject* selected=nullptr;CSE_ALifeItem* entity=nullptr;std::array<std::int32_t,3> position{};std::optional<personal::Item> chosen_weapon;std::optional<personal::OutfitSection> chosen_outfit=outfit;
        for(u32 n=0;n<count;++n){
            auto* obj=smart_cast<CGameObject*>(list.o_get_by_iterator(n));if(!obj||!obj->Local()||obj->object_removed()||!obj->getEnabled()||!geom::in_range(eye,obj->Position()))continue;
            if(direct_item&&obj!=direct_item)continue;
            auto* kit=smart_cast<CInventoryItem*>(obj);if(!kit)continue;
            std::array<std::int32_t,3> at{};CSE_ALifeItem* e=nullptr;std::optional<personal::Item> this_weapon;auto this_outfit=outfit;
            if(weapon||ammo){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
                const auto source=weapon?ordinary_weapon_source(*obj,*kit,at):ordinary_ammo_source(*obj,*kit,at);if(!source||state().stock_edges.pending(obj->ID()))continue;
                e=source->first;this_weapon=source->second;
#else
                continue;
#endif
            }else if(jacket){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
                if(either_outfit){
                    const auto sect=obj->cNameSect();
                    if(sect.c_str()&&!std::strcmp(sect.c_str(),managed_supply::jacket_recipe::sunrise_section))this_outfit=personal::OutfitSection::sunrise;
                }
                e=ordinary_jacket_source(*obj,*kit,at,this_outfit);if(!e||state().stock_edges.pending(obj->ID()))continue;
#else
                continue;
#endif
            }else if(echo){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
                e=ordinary_echo_source(*obj,*kit,at);if(!e||state().stock_edges.pending(obj->ID()))continue;
#else
                continue;
#endif
            }else if(medusa){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
                e=ordinary_medusa_source(*obj,*kit,at);if(!e||state().stock_edges.pending(obj->ID()))continue;
#else
                continue;
#endif
            }else{
            if(obj->GetClassId()!=recipe->cls||kit->GetCondition()!=1.f||
               kit->GetDropManual()||!kit->cast_eatable_item()||kit->cast_eatable_item()->GetRemainingUses()!=1||kit->cast_eatable_item()->GetMaxUses()!=1)continue;
            std::uint64_t section{};if(!actual(obj->ID(),section,at)||section!=section_id(recipe->section)||state().stock_edges.pending(obj->ID()))continue;
            e=dynamic_cast<CSE_ALifeItem*>(public_server(*obj));
            if(!e||(recipe->cls!=resident_inventory::NativeSupply::cop_food&&typeid(*e)!=typeid(CSE_ALifeItem))||!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||!e->can_save()||
               e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||
               e->RespawnTime||!e->children.empty()||e->m_ini_string.size()||!e->client_data.empty()||!e->m_upgrades.empty()||e->m_fCondition!=1.f||
               (e->m_ini_file&&(recipe->cls!=resident_inventory::NativeSupply::cop_food||!e->m_ini_file->sections().empty()))||
               e->m_tClassID!=recipe->cls||!e->s_name.c_str()||std::strcmp(e->s_name.c_str(),recipe->section)||e->m_fMass!=kit->Weight()||e->m_dwCost!=kit->Cost()||
               sim.graph().level().object(obj->ID(),true)!=e)continue;
            if(recipe->cls==resident_inventory::NativeSupply::cop_food){if(!exact_cop_food(*obj,*kit,*e,*recipe))continue;}
            else {
                if(kind==personal::Kind::antirad&&!exact_antirad(*obj,*kit,*e))continue;
                if(managed_supply::world_drop::food(kind)&&!exact_food(*obj,*kit,*e,*recipe))continue;
            }
            const auto& points=sim.graph().objects();if(!e->match_configuration()||e->m_tGraphID>=points.size()||points[e->m_tGraphID].objects().objects().count(e->ID))continue;
            }
            Fvector center;obj->Center(center);
            if(!geom::visible(*mesh,Level().ObjectSpace.GetBoundingVolume(),g_pGamePersistent->SpatialSpace,eye,obj->Position(),center,
                [&](ISpatial& row){auto* o=row.dcast_GameObject();return o!=obj&&o!=&actor&&resident::dynamic_walk::stock_blocker(row);}))continue;
            // Without a direct item hit the original reach cone may select
            // exactly one eligible source. Never resolve a tie by scan order.
            if(selected||list.net_Find(obj->ID())!=obj)return {};
            selected=obj;entity=e;position=at;chosen_weapon=this_weapon;chosen_outfit=this_outfit;
        }
        if(!selected||!entity)return {};
        outfit=chosen_outfit; // exact selected native outfit, never the first eligible section scan
        std::optional<lifetime::Owner> private_placement;std::optional<lifetime::Mark> placement;
        std::shared_ptr<const pickup::AnomalySource> anomaly;
        if(weapon||ammo){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            auto* item=smart_cast<CInventoryItem*>(selected);std::array<std::int32_t,3> checked{};
            if(!item||!chosen_weapon||!weapon_preflight(*chosen_weapon))return {};
            const auto source=weapon?ordinary_weapon_source(*selected,*item,checked):ordinary_ammo_source(*selected,*item,checked);
            if(!source||source->first!=entity||!(source->second==*chosen_weapon)||checked!=position)return {};
            private_placement.emplace();placement=private_placement->mark();
#else
            return {};
#endif
        }else if(jacket){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            // Reborrow the exact ordinary item and independent actual host
            // CSE/ALife/Level ownership before issuing a one-use placement
            // mark. No persistence of a presentation or spoofed world ID.
            auto* item=smart_cast<CInventoryItem*>(selected);std::array<std::int32_t,3> checked{};
            if(!item||ordinary_jacket_source(*selected,*item,checked,outfit)!=entity||checked!=position)return {};
            private_placement.emplace();placement=private_placement->mark();
#else
            return {};
#endif
        }else if(echo){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            auto* item=smart_cast<CInventoryItem*>(selected);std::array<std::int32_t,3> checked{};
            if(!item||ordinary_echo_source(*selected,*item,checked)!=entity||checked!=position)return {};
            private_placement.emplace();placement=private_placement->mark();
#else
            return {};
#endif
        }else if(medusa){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            auto* item=smart_cast<CInventoryItem*>(selected);std::array<std::int32_t,3> checked{};
            if(!item||ordinary_medusa_source(*selected,*item,checked,&anomaly)!=entity||checked!=position)return {};
            private_placement.emplace();placement=private_placement->mark();
#else
            return {};
#endif
        }else{
            if(!make_projection_room(selected->ID())||!stock_admit(selected->ID())||!actual_visual(selected->ID(),section_id(recipe->section),position))return {};
            const auto* birth=state().public_items.get(selected->ID());if(!birth||!birth->matches(selected,static_cast<const CSE_Abstract*>(entity)))return {};
            placement=birth->birth;
        }
        pickup::Key source{g_pGameLevel,Level().Server,&sim.objects(),selected,static_cast<const CSE_Abstract*>(entity),selected->ID(),entity->m_tGraphID,bag,0,kind};
        source.cop_gear_alias=(jacket&&selected->GetClassId()==xray::make_clsid("E_STLK  "))||
            (echo&&selected->GetClassId()==xray::make_clsid("DET_SIMP"))||(weapon&&chosen_weapon&&chosen_weapon->native_weapon&&selected->GetClassId()!=managed_supply::pm_native::direct_class(chosen_weapon->native_weapon->family));
        source.weapon=weapon?chosen_weapon:std::nullopt;source.ammo=ammo?chosen_weapon:std::nullopt;source.outfit=outfit;source.anomaly=std::move(anomaly);
        if(ammo)source.cop_gear_alias=selected->GetClassId()==xray::make_clsid("AMMO_S  ");
        // Reborrow the same actual public object and recheck the original
        // script identity before opening the irreversible consume journal.
        if(recipe&&recipe->cls==resident_inventory::NativeSupply::cop_food){
            auto* item=smart_cast<CInventoryItem*>(selected);
            if(!item||public_server(*selected)!=entity||!exact_cop_food(*selected,*item,*entity,*recipe))return {};
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            // The ordinary item instance has no story/secret field, but the
            // stock treasure manager may still own its ID independently.
            // Recheck at admission, not for every item in the reach cone.
            if(!cop_box::no_treasure(selected->ID()))return {};
#else
            return {}; // No installed treasure-registry witness.
#endif
        }
        if(!placement)return {};const auto key=pickup::journal().begin(source,*placement,pickup::Clock::now());if(!key)return {};
        // Actual stock action on the ordinary world item owned by actor0's
        // local server client, NOT a protected participant receiving GE_*.
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        // Take from the original actual anomaly controller BEFORE public
        // destruction. A failed/uncertain script bookkeeping write cannot
        // issue another credit; the shared pickup journal remains faulted.
        if(key->anomaly&&(!cop_medusa::anomaly_take(key->id,*selected,*key->anomaly)||
           !pickup::journal().anomaly_taken(*key,true,pickup::Clock::now()))){pickup::journal().fail();return {};}
#endif
        selected->DestroyObject();
        // Direct send may have deleted entity. Never dereference it here.
        if(!pickup::journal().server_returned(*key,pickup_server_absent(*key),pickup::Clock::now()))return {};
        if(jacket||echo||medusa||weapon||ammo)native_world_props::forget(key->id);
        gone(key->id);state().next={};return key;
    }catch(...){pickup::journal().fail();return {};}
}
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
namespace {
// This first native container route is deliberately NOT a generic stash or
// corpse interface. Only the exact generated stock inventory_box, no named
// story/spawn/script object, no bound use callback, no host loot menu.
CSE_ALifeInventoryBox* ordinary_box(CInventoryBox& box){
    const auto id=box.ID();const auto section=box.cNameSect(),name=box.cName();
    const auto cls=resident_inventory::NativeSupply::box_class();if(!cls)return nullptr;
    const bool cop=*cls!=CLSID_INVENTORY_BOX;
    if(!id||id==UINT16_MAX||!box.Local()||!box.is_spawned()||!box.getReady()||box.getDestroy()||box.object_removed()||box.H_Parent()||
       !box.getVisible()||!box.getEnabled()||!box.Visual()||box.GetClassId()!=*cls||!section.c_str()||std::strcmp(section.c_str(),"inventory_box")||
       !name.c_str()||!handoff::generated_name(section.c_str(),name.c_str(),id)||!pSettings||!pSettings->section_exist(section.c_str())||
       box.story_id()!=INVALID_STORY_ID||box.spawn_ini()||bool(box.GetScriptBinderObject())!=cop||
       (!cop&&!box.OXRMP_NoBoundCallback(GameObject::eUseObject))||!box.nonscript_usable()||box.closed()||!box.can_take()||box.in_use()||
       !box.tip_text()||std::strcmp(box.tip_text(),"inventory_box_use")||Level().Objects.net_Find(id)!=&box)return nullptr;
    auto& host=*Level().Server;auto* local=host.GetServerClient();const auto& sim=ai().alife();
    auto* e=dynamic_cast<CSE_ALifeInventoryBox*>(host.ID_to_entity(id));
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||local->ID.value()!=1||!e||((typeid(*e)!=typeid(CSE_ALifeInventoryBox))!=cop)||
       !campaign_native::host_world_row(e,local,sim.objects().object(id,true),ai().game_graph(),id,section.c_str(),INVALID_STORY_ID,Level().name().c_str())||
       !e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||
       e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||e->RespawnTime||
       (e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||e->m_ini_string.size()||!e->client_data.empty()||
       e->m_tClassID!=*cls||e->m_closed||!e->m_can_take||!e->m_tip_text.c_str()||std::strcmp(e->m_tip_text.c_str(),"inventory_box_use")||
       !e->name_replace()||!handoff::generated_name(section.c_str(),e->name_replace(),id)||sim.graph().level().object(id,true)!=e)return nullptr;
    const auto& points=sim.graph().objects();if(e->m_tGraphID>=points.size()||points[e->m_tGraphID].objects().objects().count(id))return nullptr;
    auto& list=Level().Objects;const u32 count=list.o_count();if(count>8192)return nullptr;
    unsigned seen=0;for(u32 at=0;at<count;++at){auto* row=list.o_get_by_iterator(at);if(!row)return nullptr;if(row->ID()==id){if(row!=&box)return nullptr;++seen;}}
    if(seen!=1)return nullptr;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(cop&&!cop_box::ordinary(box,*e))return nullptr;
#else
    if(cop)return nullptr;
#endif
    return e->can_save()?e:nullptr;
}
// The exact retained non-target roster must survive the actual server
// removal and subsequent stock local parent-detach/destruction callbacks.
bool box_roster_after(const pickup::Key&,CInventoryBox&,CSE_ALifeInventoryBox&);
// After server release, the local item may still be attached until the
// packaged stock reject arrives. Never dereference a retained CSE address.
CInventoryBox* box_after_server(const pickup::Key& k){
    if(!k.box||!pickup_world(k)||!pickup_server_absent(k))return nullptr;
    auto* box=smart_cast<CInventoryBox*>(Level().Objects.net_Find(k.box->id));
    if(!box||static_cast<CInventoryBox*>(box)!=k.box->object)return nullptr;
    auto* e=ordinary_box(*box);
    if(!e||static_cast<const CSE_Abstract*>(e)!=k.box->entity||e->m_tGraphID!=k.box->graph||box->spawn_time()!=k.box->spawned||
       std::count(e->children.begin(),e->children.end(),k.id)||!box_roster_after(k,*box,*e))return nullptr;
    return box;
}
CSE_ALifeItem* box_item(CInventoryBox& box,CSE_ALifeInventoryBox& container,CGameObject& obj,const resident_inventory::SupplyRecipe& recipe){
    auto* item=smart_cast<CInventoryItem*>(&obj);const auto id=obj.ID();
    const bool cop=recipe.cls==resident_inventory::NativeSupply::cop_food;
    if(!managed_supply::world_drop::box_supported(recipe.kind)||!item||!id||id==UINT16_MAX||!obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||obj.H_Parent()!=&box||
       Level().Objects.net_Find(id)!=&obj||item->m_pInventory||item->GetDropManual()||item->GetCondition()!=1.f||!item->CanTake()||!item->CanTrade()||
       !item->cast_eatable_item()||item->cast_eatable_item()->GetRemainingUses()!=1||item->cast_eatable_item()->GetMaxUses()!=1||
       obj.GetClassId()!=recipe.cls||ordinary_metadata(obj,*item)!=section_id(recipe.section)||state().stock_edges.pending(id)||
       std::count(box.m_items.begin(),box.m_items.end(),id)!=1||std::count(container.children.begin(),container.children.end(),id)!=1)return nullptr;
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
    if(!e||((typeid(*e)!=typeid(CSE_ALifeItem))!=cop)||!container.owner||!server_custody(*e,*container.owner,sim.objects().object(id,true),&container,id,recipe.section,container.ID)||
       !e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||
       e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||e->ID_Phantom!=UINT16_MAX||e->RespawnTime||!e->children.empty()||
       (e->m_ini_file&&(!cop||!e->m_ini_file->sections().empty()))||e->m_ini_string.size()||
       !e->client_data.empty()||!e->m_upgrades.empty()||e->m_fCondition!=1.f||e->m_tClassID!=recipe.cls||
       !e->name_replace()||!handoff::generated_name(recipe.section,e->name_replace(),id)||
       e->m_fMass!=item->Weight()||e->m_dwCost!=item->Cost()||sim.graph().level().object(id,true))return nullptr;
    if(cop){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!exact_cop_food(obj,*item,*e,recipe,&box)||!cop_box::no_treasure(id))return nullptr;
#else
        return nullptr;
#endif
    }else{
        if(recipe.kind==personal::Kind::antirad&&!exact_antirad(obj,*item,*e))return nullptr;
        if(managed_supply::world_drop::food(recipe.kind)&&!exact_food(obj,*item,*e,recipe))return nullptr;
    }
    const auto& points=sim.graph().objects();if(e->m_tGraphID>=points.size()||points[e->m_tGraphID].objects().objects().count(id))return nullptr;
    return e->can_save()&&e->match_configuration()?e:nullptr;
}

personal::Kind box_equipment_kind(const char* section){
    if(!section)return {};
    if(!std::strcmp(section,managed_supply::echo_recipe::section))return personal::Kind::echo;
    if(!std::strcmp(section,managed_supply::jacket_recipe::sunrise_section))return personal::Kind::jacket;
    if(!std::strcmp(section,managed_supply::medusa_recipe::section))return personal::Kind::medusa;
    return {};
}
// An ordinary open container can hold the same passive actual native
// gear as a dead NPC ruck. Re-use the installed stock recipes and check
// the real box parent's full CSE/local identity; never a guessed mesh,
// active gear, modified upgrade, story item or anomaly-owned object.
CSE_ALifeItem* box_equipment_item(CInventoryBox& box,CSE_ALifeInventoryBox& container,CGameObject& obj,personal::Kind kind){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    using namespace managed_supply;
    auto* item=smart_cast<CInventoryItem*>(&obj);const auto id=obj.ID();const auto* section=obj.cNameSect().c_str();
    if(!pickup::box_gear_supported(kind)||box_equipment_kind(section)!=kind||!item||!id||id==UINT16_MAX||
       !obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||
       obj.getVisible()||obj.getEnabled()||obj.H_Parent()!=&box||!obj.Visual()||obj.story_id()!=INVALID_STORY_ID||
       obj.spawn_ini()||!obj.cName().c_str()||!handoff::generated_name(section,obj.cName().c_str(),id)||
       item->m_pInventory||item->GetDropManual()||item->is_helper_item()||item->IsQuestItem()||
       item->has_any_upgrades()||!item->CanTake()||!item->CanTrade()||item->GetCondition()!=1.f||
       !pSettings||pSettings->line_exist(section,"story_id")||!obj.cNameVisual().c_str()||state().stock_edges.pending(id)||
       Level().Objects.net_Find(id)!=&obj||std::count(box.m_items.begin(),box.m_items.end(),id)!=1||
       std::count(container.children.begin(),container.children.end(),id)!=1)return nullptr;
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
    if(!e||!container.owner||!server_custody(*e,*container.owner,sim.objects().object(id,true),&container,id,section,container.ID)||
       e->m_tClassID!=obj.GetClassId()||!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||
       e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->m_tSpawnID!=ALife::_SPAWN_ID(-1)||
       e->ID_Phantom!=UINT16_MAX||e->RespawnTime||!e->children.empty()||e->m_ini_string.size()||
       (e->m_ini_file&&!e->m_ini_file->sections().empty())||!e->client_data.empty()||!e->m_upgrades.empty()||
       !e->name_replace()||!handoff::generated_name(section,e->name_replace(),id)||sim.graph().level().object(id,true)||
       !cop_box::no_story_or_treasure(id))return nullptr;
    const auto& points=sim.graph().objects();if(e->m_tGraphID>=points.size()||points[e->m_tGraphID].objects().objects().count(id))return nullptr;
    if(kind==personal::Kind::echo){
        const auto config=echo_native::config();const auto* detector=dynamic_cast<const CSimpleDetector*>(&obj);
        auto* native=dynamic_cast<CSE_ALifeItemDetector*>(e);
        if(!config||!detector||typeid(obj)!=typeid(CSimpleDetector)||!native||obj.GetClassId()!=config->class_id||
           obj.GetScriptBinderObject()||item->BaseSlot()!=DETECTOR_SLOT||
           !echo_native::mesh_exists(*config)||normalize_model(obj.cNameVisual().c_str())!=config->model||
           item->Weight()!=config->weight||item->Cost()!=config->cost||item->IsUsingCondition()!=config->use_condition||
           detector->ef_detector_type()!=1||!detector->OXRMP_StockLooseDetectorOff(config->af,config->zone,config->visible,config->decay))return nullptr;
        for(u32 n=0;n<ALife::eHitTypeMax;++n)if(detector->GetHitImmunity(static_cast<ALife::EHitType>(n))!=config->immunity[n])return nullptr;
        if(config->class_id==xray::make_clsid("DET_SIMP")){
            if(typeid(*native)==typeid(CSE_ALifeItemDetector)||native->m_fCondition!=1.f||native->m_fMass!=config->weight||
               native->m_dwCost!=config->cost||native->m_ef_detector_type!=1||!native->get_visual()||
               normalize_model(native->get_visual())!=config->model||!cop_equipment::ordinary(kind,*native))return nullptr;
        }else if(e->m_ini_file||!echo_native::native_entity(*native,*config))return nullptr;
    }else if(kind==personal::Kind::jacket){
        const auto config=jacket_native::config(personal::OutfitSection::sunrise);
        const auto* outfit=dynamic_cast<const CStalkerOutfit*>(&obj);auto* native=dynamic_cast<CSE_ALifeItemCustomOutfit*>(e);
        if(!config||!outfit||typeid(obj)!=typeid(CStalkerOutfit)||!native||obj.GetClassId()!=config->class_id||
           obj.GetScriptBinderObject()||item->BaseSlot()!=OUTFIT_SLOT||!item->IsUsingCondition()||
           !jacket_native::mesh_exists(*config)||normalize_model(obj.cNameVisual().c_str())!=config->model||
           item->Weight()!=config->weight||item->Cost()!=config->cost||outfit->ef_equipment_type()!=config->equipment||
           outfit->get_artefact_count()!=config->artefacts)return nullptr;
        for(u32 n=0;n<ALife::eHitTypeMax;++n){const auto type=static_cast<ALife::EHitType>(n);
            if(outfit->GetDefHitTypeProtection(type)!=config->protection[n]||outfit->GetHitImmunity(type)!=config->immunity[n])return nullptr;}
        if(config->class_id==xray::make_clsid("E_STLK  ")){
            if(typeid(*native)==typeid(CSE_ALifeItemCustomOutfit)||native->m_fCondition!=1.f||native->m_fMass!=config->weight||
               native->m_dwCost!=config->cost||native->m_ef_equipment_type!=config->equipment||!native->get_visual()||
               normalize_model(native->get_visual())!=config->model||!cop_equipment::ordinary(kind,*native))return nullptr;
        }else if(e->m_ini_file||!jacket_native::native_entity(*native,*config))return nullptr;
    }else{
        const auto config=medusa_native::config();auto* a=obj.cast_artefact();auto* native=dynamic_cast<CSE_ALifeItemArtefact*>(e);
        if(!config||!native||!a||static_cast<CGameObject*>(a)!=&obj||obj.GetClassId()!=config->class_id||
           (config->class_id==medusa_native::cop_class?typeid(obj)!=typeid(CGraviArtefact):typeid(obj)!=typeid(CElectricBall))||
           bool(obj.GetScriptBinderObject())!=config->script_binding||!item->Belt()||!a->CanBeInvisible()||
           !a->OXRMP_PassiveLootOwner(&box,config->lights,config->light_range,config->color[0],config->color[1],config->color[2])||
           !medusa_native::mesh_exists(*config)||normalize_model(obj.cNameVisual().c_str())!=config->model||
           (config->particles.empty()?a->OXRMP_DetectorIdleParticles().size()!=0:a->OXRMP_DetectorIdleParticles()!=config->particles.c_str())||
           !medusa_native::numeric_exact(*a,*config)||!medusa_native::native_entity(*native,*config)||e->m_ini_file||
           (config->script_binding&&!cop_medusa::ordinary(id,&obj)))return nullptr;
    }
    return e->can_save()&&e->match_configuration()?e:nullptr;
#else
    (void)box;(void)container;(void)obj;(void)kind;return nullptr;
#endif
}
// The exact native stock parent relationship is observed for *all*
// children, not just transferable pristine supplies. Retained-only rows
// carry no personal Kind. Never ask an unknown CSE to run a virtual
// save/registration callback merely to prove its continued presence.
std::optional<pickup::BoxChild> box_child(CInventoryBox& box,CSE_ALifeInventoryBox& container,CGameObject& obj){
    auto* item=smart_cast<CInventoryItem*>(&obj);const auto id=obj.ID();const auto* section=obj.cNameSect().c_str();
    const auto gear_kind=box_equipment_kind(section);
    auto* equipment=item&&pickup::box_gear_supported(gear_kind)?box_equipment_item(box,container,obj,gear_kind):nullptr;
    if(!item||!id||id==UINT16_MAX||id==box.ID()||!section||!*section||std::strlen(section)>127||
       !obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.object_removed()||obj.H_Parent()!=&box||
       obj.getVisible()||obj.getEnabled()||(obj.GetScriptBinderObject()&&!equipment)||obj.spawn_ini()||obj.story_id()!=INVALID_STORY_ID||
       !pSettings||!pSettings->section_exist(section)||item->m_pInventory||item->GetDropManual()||state().stock_edges.pending(id)||
       Level().Objects.net_Find(id)!=&obj||std::count(box.m_items.begin(),box.m_items.end(),id)!=1||
       std::count(container.children.begin(),container.children.end(),id)!=1)return {};
    const auto& sim=ai().alife();auto* e=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
    if(!e||!container.owner||!server_custody(*e,*container.owner,sim.objects().object(id,true),&container,id,section,container.ID)||
       e->m_tClassID!=obj.GetClassId()||!e->m_bALifeControl||!e->m_bOnline||e->m_alife_simulator!=&sim||
       e->m_story_id!=INVALID_STORY_ID||e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e->ID_Phantom!=UINT16_MAX||
       !e->children.empty()||e->m_ini_string.size()||(e->m_ini_file&&!e->m_ini_file->sections().empty())||
       !e->client_data.empty()||sim.graph().level().object(id,true))return {};
    const auto& points=sim.graph().objects();if(e->m_tGraphID>=points.size()||points[e->m_tGraphID].objects().objects().count(id))return {};
    const auto condition=personal::condition_word(item->GetCondition()),server_condition=personal::condition_word(e->m_fCondition);
    if(!condition||!server_condition)return {};
    pickup::BoxChildState retained{section,obj.GetClassId(),e->m_tGraphID,*condition,*server_condition,{},{}};
    const auto upgrades=item->get_upgrades();if(upgrades.size()>32||e->m_upgrades.size()>32)return {};
    for(const auto& name:upgrades){const auto* raw=name.c_str();if(!raw||!*raw||std::strlen(raw)>127)return {};retained.local_upgrades.emplace_back(raw);}
    for(const auto& name:e->m_upgrades){const auto* raw=name.c_str();if(!raw||!*raw||std::strlen(raw)>127)return {};retained.server_upgrades.emplace_back(raw);}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(!retain_loot_stock_counts(retained,obj,*e))return {};
    const auto typed=parented_loot_typed(*item,box,container);
#endif
    personal::Kind kind{};std::optional<personal::Item> native_item;bool native_alias=false;
    if(equipment==e)kind=gear_kind;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    else if(typed&&typed->entity==e){kind=typed->item.kind;native_item=typed->item.weapon?typed->item.weapon:typed->item.ammo;native_alias=typed->alias;}
#endif
    else for(const auto& candidate:resident_inventory::supply_recipes)if(!std::strcmp(section,candidate.section)){
        const auto recipe=resident_inventory::NativeSupply::private_recipe(candidate.kind);
        if(recipe&&managed_supply::world_drop::box_supported(recipe->kind)&&box_item(box,container,obj,*recipe)==e)kind=recipe->kind;
        break;
    }
    return pickup::BoxChild{&obj,static_cast<const CSE_Abstract*>(e),id,obj.spawn_time(),kind,std::move(retained),native_item,native_alias};
}
bool box_roster_after(const pickup::Key& k,CInventoryBox& box,CSE_ALifeInventoryBox& container){
    if(!k.box||!pickup::valid(*k.box)||container.children.size()!=k.box->remaining.size())return false;
    auto& list=Level().Objects;const u32 count=list.o_count();if(count>8192)return false;
    std::set<u16> expected;
    for(const auto& old:k.box->remaining){
        auto* obj=smart_cast<CGameObject*>(list.net_Find(old.id));
        if(!obj||obj!=old.object||!obj->is_spawned()||obj->spawn_time()!=old.spawned||!expected.insert(old.id).second)return false;
        const auto actual=box_child(box,container,*obj);
        if(!actual||!(*actual==old))return false;
    }
    // Stock reject erases the target m_items entry before H_SetParent.
    // Its local GO can still be parented (or already detached) at these
    // exact intermediate callbacks. Ignore only that one confirmed target;
    // all non-target children must match all three current native domains.
    std::set<u16> local_roster;unsigned removed_entry=0;
    for(const auto id:box.m_items){
        if(id==k.id){if(++removed_entry>1)return false;continue;}
        if(!expected.count(id)||!local_roster.insert(id).second)return false;
    }
    if(local_roster!=expected)return false;
    std::set<u16> local_children;unsigned removed_child=0;
    for(u32 n=0;n<count;++n){const auto* row=list.o_get_by_iterator(n);if(!row)return false;
        if(row->H_Parent()!=&box)continue;
        if(row->ID()==k.id){if(++removed_child>1||smart_cast<const CGameObject*>(row)!=k.object||list.net_Find(k.id)!=row)return false;continue;}
        if(!expected.count(row->ID())||list.net_Find(row->ID())!=row||!local_children.insert(row->ID()).second)return false;
    }
    if(local_children!=expected)return false;
    const auto& registered=ai().alife().objects().objects();if(registered.size()>UINT16_MAX)return false;
    std::set<u16> alife_children;
    for(const auto& row:registered){const auto* e=row.second;if(!e||e->ID!=row.first)return false;
        if(e->ID_Parent==container.ID&&(!expected.count(e->ID)||Level().Server->ID_to_entity(e->ID)!=e||!alife_children.insert(e->ID).second))return false;}
    return alife_children==expected;
}
}
std::optional<BoxOffer> box_offer(CActor& actor,bool include_corpses) noexcept{
    try{
        if((!include_corpses&&!resident_inventory::NativeSupply::box_class())||
           !native::is_host()||!sync_context()||pickup::journal().blocked()||managed_supply::world_drop::journal().blocked()||managed_supply::npc_handoff::journal().blocked()||
           &actor==g_actor||!actor.g_Alive()||!g_pGamePersistent||!g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||!ai().get_game_graph()||
           !psNET_direct_connect||!OnServer()||Level().IsDemoPlayStarted()||Level().IsDemoPlayFinished()||!Level().Server||!reconcile_stock())return {};
        auto* local=Level().Server->GetServerClient();if(!local||local->ID.value()!=1||!local->flags.bLocal||!local->flags.bConnected||
            Level().Server->ID_to_client(local->ID)!=local||!ai().alife().graph().actor()||ai().alife().graph().actor()->owner!=local)return {};
        auto* support=actor.character_physics_support();auto* mv=support?support->movement():nullptr;
        if(!actor.cam_FirstEye()||actor.cam_FirstEye()!=actor.cam_Active()||!mv||mv->BoxID()>=3||!pSettings||!pSettings->line_exist("actor","camera_height_factor"))return {};
        Fvector extent;mv->Box().getsize(extent);const auto* raw=pSettings->r_string("actor","camera_height_factor");
        const auto height=raw?guest_actor::view_contract::height_config(raw,extent.y,cammera_into_collision_shift):std::nullopt;
        if(!height||pSettings->r_float("actor","camera_height_factor")!=height->factor)return {};
        geom::Eye eye;eye.foot=eye.origin=actor.Position();eye.origin.y+=height->height;eye.direction=actor.cam_FirstEye()->Direction();
        const float len=eye.direction.magnitude();if(!std::isfinite(len)||len<.01f)return {};eye.direction.mul(1.f/len);
        const auto* mesh=Level().ObjectSpace.GetStaticModel();if(!mesh)return {};
        auto& list=Level().Objects;const u32 count=list.o_count();if(count>8192)return {};
        // For a native inventory request, the actual guest aim can distinguish
        // overlapping sources. Never use a peer-supplied ID or bypass the
        // ordinary source/visibility/custody checks below. A directly aimed
        // protected or empty source must not open another character's loot.
        const IGameObject* aimed_source=nullptr;
        if(include_corpses){
            collide::rq_result direct{};
            if(Level().ObjectSpace.RayPick(eye.origin,eye.direction,3.f,collide::rqtBoth,direct,&actor)&&
               direct.O&&std::isfinite(direct.range)&&direct.range>=0.f&&direct.range<=3.f){
                if(smart_cast<CInventoryBox*>(direct.O))aimed_source=direct.O;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
                else if(auto* npc=smart_cast<CAI_Stalker*>(direct.O);npc&&!npc->g_Alive())aimed_source=direct.O;
#endif
            }
        }
        CInventoryBox* selected=nullptr;CSE_ALifeInventoryBox* container=nullptr;std::optional<BoxOffer> corpse;
        for(u32 n=0;n<count;++n){
            auto* world_object=list.o_get_by_iterator(n);if(!world_object)return {};
            if(aimed_source&&world_object!=aimed_source)continue;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            if(include_corpses){
                auto* npc=smart_cast<CAI_Stalker*>(world_object);
                if(npc&&geom::in_range(eye,npc->Position())){
                    auto* native=corpse_ruck_anchor(*npc);
                    if(!native||!corpse_stock_search_ready(*npc,*native))continue; // no closed/fresh corpse candidate
                    Fvector center;npc->Center(center);
                    if(geom::visible(*mesh,Level().ObjectSpace.GetBoundingVolume(),g_pGamePersistent->SpatialSpace,eye,npc->Position(),center,
                        [&](ISpatial& row){auto* o=row.dcast_GameObject();return o!=npc&&o!=&actor&&resident::dynamic_walk::stock_blocker(row);})){
                        const auto found=corpse_loot_offer(*npc,*native);
                        if(found){if(corpse||selected)return {};corpse=found;}
                    }
                }
            }
#endif
            auto* box=smart_cast<CInventoryBox*>(world_object);if(!box||!geom::in_range(eye,box->Position()))continue;
            auto* e=ordinary_box(*box);if(!e)continue;
            Fvector center;box->Center(center);
            if(!geom::visible(*mesh,Level().ObjectSpace.GetBoundingVolume(),g_pGamePersistent->SpatialSpace,eye,box->Position(),center,
                [&](ISpatial& row){auto* o=row.dcast_GameObject();return o!=box&&o!=&actor&&resident::dynamic_walk::stock_blocker(row);}))continue;
            if(selected||corpse)return {};selected=box;container=e;
        }
        if(corpse)return corpse;
        if(!selected||!container||selected->m_items.empty()||selected->m_items.size()>pickup::stock_box_capacity||selected->m_items.size()!=container->children.size())return {};
        // Complete unordered roster in all original native domains. Unknown
        // ordinary children remain as exact retained-only witnesses; no
        // peer receives a menu action corresponding to those rows.
        std::set<u16> ids;
        std::vector<pickup::BoxChild> children;children.reserve(selected->m_items.size());
        for(const auto id:selected->m_items){
            if(!ids.insert(id).second)return {};
            auto* obj=smart_cast<CGameObject*>(list.net_Find(id));if(!obj||obj->ID()!=id)return {};
            const auto child=box_child(*selected,*container,*obj);if(!child)return {};
            children.push_back(*child);
        }
        std::set<u16> local_children;
        for(u32 n=0;n<count;++n){const auto* obj=list.o_get_by_iterator(n);if(!obj)return {};
            if(obj->H_Parent()==selected&&(!ids.count(obj->ID())||list.net_Find(obj->ID())!=obj||!local_children.insert(obj->ID()).second))return {};}
        if(local_children!=ids)return {};
        auto& sim=ai().alife();const auto& registered=sim.objects().objects();if(registered.size()>UINT16_MAX)return {};
        std::set<u16> alife_children;
        for(const auto& row:registered){const auto* e=row.second;if(!e||e->ID!=row.first)return {};
            if(e->ID_Parent==container->ID&&(!ids.count(e->ID)||Level().Server->ID_to_entity(e->ID)!=e||!alife_children.insert(e->ID).second))return {};}
        if(alife_children!=ids)return {};
        if(std::none_of(children.begin(),children.end(),[include_corpses](const auto& child){
            return include_corpses?pickup::native_box_supported(child.kind):managed_supply::world_drop::box_supported(child.kind);}))return {};
        std::sort(children.begin(),children.end(),[](const auto& a,const auto& b){return a.id<b.id;});
        return BoxOffer{g_pGameLevel,Level().Server,&sim.objects(),
            pickup::Box{static_cast<const CGameObject*>(selected),static_cast<const CSE_Abstract*>(container),selected->ID(),container->m_tGraphID,selected->spawn_time()},std::move(children)};
    }catch(...){return {};}
}
std::optional<pickup::Key> begin_box_pickup(CActor& actor,lifetime::Mark bag,personal::Kind kind,const BoxOffer* prior,std::optional<u16> typed_choice,const std::function<bool(const personal::Item&)>& typed_preflight) noexcept{
    try{
        if(!pickup::native_box_supported(kind)||!bag.alive()||
           (pickup::box_gear_supported(kind)&&!prior)||
           (pickup::box_typed_supported(kind)?(!prior||!typed_choice||!typed_preflight):bool(typed_choice)||bool(typed_preflight)))return {};
        const auto offer=box_offer(actor,prior!=nullptr);if(!offer||(prior&&!offer->same(*prior)))return {};
        const auto selected=std::find_if(offer->children.begin(),offer->children.end(),[kind,typed_choice](const auto& row){return row.kind==kind&&(!typed_choice||row.id==*typed_choice);});
        if(selected==offer->children.end()||!pickup::valid_typed_child(*selected)||
           (selected->native_item&&!typed_preflight(*selected->native_item)))return {};
        auto* item=smart_cast<CGameObject*>(Level().Objects.net_Find(selected->id));
        auto* entity=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(selected->id));
        if(!item||static_cast<CGameObject*>(item)!=selected->object||item->spawn_time()!=selected->spawned||!entity||
           static_cast<const CSE_Abstract*>(entity)!=selected->entity||entity!=ai().alife().objects().object(selected->id,true)||
           entity->ID_Parent!=(offer->corpse?offer->corpse->parent:offer->box.id))return {};
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(offer->corpse)return begin_corpse_loot(*offer,*selected,*item,*entity,bag);
#endif
        auto* box=smart_cast<CInventoryBox*>(Level().Objects.net_Find(offer->box.id));
        auto* container=box?ordinary_box(*box):nullptr;
        const auto recipe=resident_inventory::NativeSupply::private_recipe(kind);
        if(!box||!container||static_cast<CGameObject*>(box)!=offer->box.object||
           static_cast<const CSE_Abstract*>(container)!=offer->box.entity||
           (!pickup::box_typed_supported(kind)&&(pickup::box_gear_supported(kind)?box_equipment_item(*box,*container,*item,kind)!=entity:
               (!recipe||box_item(*box,*container,*item,*recipe)!=entity))))return {};
        if(pickup::box_typed_supported(kind)){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            auto* supply=smart_cast<CInventoryItem*>(item);const auto typed=supply?parented_loot_typed(*supply,*box,*container):std::nullopt;
            if(!typed||typed->entity!=entity||typed->item.kind!=kind||typed->alias!=selected->native_alias||
               !((typed->item.weapon?typed->item.weapon:typed->item.ammo)==selected->native_item))return {};
#else
            return {};
#endif
        }
        pickup::Key source{offer->scene,offer->server,offer->registry,item,static_cast<const CSE_Abstract*>(entity),item->ID(),entity->m_tGraphID,bag,0,kind};
        source.box=offer->box;
        source.cop_gear_alias=(kind==personal::Kind::echo&&item->GetClassId()==xray::make_clsid("DET_SIMP"))||
            (kind==personal::Kind::jacket&&item->GetClassId()==xray::make_clsid("E_STLK  "));
        if(kind==personal::Kind::jacket)source.outfit=personal::OutfitSection::sunrise;
        if(pickup::box_typed_supported(kind)){
            source.cop_gear_alias=selected->native_alias;
            source.weapon=kind==personal::Kind::weapon?selected->native_item:std::nullopt;
            source.ammo=kind==personal::Kind::ammo?selected->native_item:std::nullopt;
        }
        const auto& children=offer->children;
        if(children.empty()||children.size()>pickup::stock_box_capacity)return {};
        source.box->remaining.reserve(children.size()-1);
        for(const auto& child:children)if(child.id!=source.id)source.box->remaining.push_back(child);
        if(source.box->remaining.size()+1u!=children.size()||!pickup::valid(*source.box))return {};
        const auto key=pickup::journal().begin_box(source,pickup::Clock::now());if(!key)return {};
        // Actual stock removal, detach, net_Destroy and then one private credit.
        item->DestroyObject();
        if(!pickup::journal().server_returned(*key,box_after_server(*key)!=nullptr,pickup::Clock::now()))return {};
        return key;
    }catch(...){pickup::journal().fail();return {};}
}
#else
std::optional<BoxOffer> box_offer(CActor&,bool) noexcept{return {};}
std::optional<pickup::Key> begin_box_pickup(CActor&,lifetime::Mark,personal::Kind,const BoxOffer*,std::optional<u16>,const std::function<bool(const personal::Item&)>&) noexcept{return {};}
#endif
bool managed_corpse_locked(const CInventoryOwner* owner) noexcept{
    const auto* npc=owner?smart_cast<const CAI_Stalker*>(owner):nullptr;
    return npc&&g_pGameLevel&&(stock_quest_pickup::corpse_locked(npc)||pickup::journal().corpse_locked(g_pGameLevel,npc->ID(),static_cast<const CGameObject*>(npc)));
}
bool managed_box_locked(const CInventoryBox* box) noexcept{
    return box&&g_pGameLevel&&(stock_quest_pickup::box_locked(box)||pickup::journal().box_locked(g_pGameLevel,box->ID(),static_cast<const CGameObject*>(box)));
}
managed_supply::world_drop::Status poll_pickup(const pickup::Key& k) noexcept{
    using S=managed_supply::world_drop::Status;
    try{
        if(pickup::journal().state(k,pickup::Clock::now())!=S::pending||!pickup_server_absent(k)){pickup::journal().fail();return S::recovery;}
        auto& list=Level().Objects;const auto count=list.o_count();if(count>8192){pickup::journal().fail();return S::recovery;}
        const auto* current=smart_cast<CGameObject*>(list.net_Find(k.id));
        const IGameObject* expected_parent=nullptr;
        if(k.host_ruck){
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            IGameObject* source=k.host_ruck->parent?static_cast<IGameObject*>(corpse_ruck_after_server(k)):
                (host_ruck_after_server(k)?static_cast<IGameObject*>(g_actor):nullptr);
            if(!source){pickup::journal().fail();return S::recovery;}
            const bool detached=pickup::journal().host_detached(k);
            if(!detached){if(!current){pickup::journal().fail();return S::recovery;}expected_parent=source;}
#else
            pickup::journal().fail();return S::recovery;
#endif
        }
        if(k.box){
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
            auto* box=box_after_server(k);if(!box){pickup::journal().fail();return S::recovery;}
            const bool detached=pickup::journal().detached(k);
            if(std::count(box->m_items.begin(),box->m_items.end(),k.id)!=(detached?0:1)||(!current&&!detached)){pickup::journal().fail();return S::recovery;}
            if(!detached)expected_parent=box;
#else
            pickup::journal().fail();return S::recovery;
#endif
        }
        if(current&&(current!=k.object||current->H_Parent()!=expected_parent||!current->object_removed())){pickup::journal().fail();return S::recovery;}
        for(u32 n=0;n<count;++n){auto* object=list.o_get_by_iterator(n);if(!object){pickup::journal().fail();return S::recovery;}
            if(object->ID()==k.id){if(smart_cast<CGameObject*>(object)!=k.object){pickup::journal().fail();return S::recovery;}return S::pending;}}
        if(current)return S::pending;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(k.kind==personal::Kind::jacket||k.kind==personal::Kind::echo){
            // Recheck the now absent script references on the removed exact
            // original ID before private credit, after both native domains.
            const auto cls=k.kind==personal::Kind::jacket?managed_supply::cartridge_recipe::jacket_class({},k.outfit):managed_supply::cartridge_recipe::echo_class({});
            const auto direct=k.kind==personal::Kind::jacket?CLSID_EQUIPMENT_STALKER:CLSID_DETECTOR_SIMPLE;
            if(!cls||(*cls!=direct)!=k.cop_gear_alias||(k.cop_gear_alias&&!cop_equipment::removed(k.kind,k.id))){pickup::journal().fail();return S::recovery;}
        }
        if(k.kind==personal::Kind::weapon){
            const auto cfg=k.weapon?managed_supply::pm_native::config(*k.weapon):std::nullopt;
            if(!cfg||(cfg->class_id!=managed_supply::pm_native::direct_class(cfg->family))!=k.cop_gear_alias||(k.cop_gear_alias&&!cop_equipment::removed(k.kind,k.id,cfg->family==native_weapon::Family::ak74))){pickup::journal().fail();return S::recovery;}
        }
        if(k.kind==personal::Kind::ammo){
            const auto cfg=k.ammo?managed_supply::ammo_recipe::read(*k.ammo):std::nullopt;
            if(!cfg||(cfg->class_id!=CLSID_OBJECT_AMMO)!=k.cop_gear_alias||(k.cop_gear_alias&&!cop_equipment::removed(k.kind,k.id))){pickup::journal().fail();return S::recovery;}
        }
        // The script-backed original Medusa credits private custody only
        // after the stock net_Destroy also removed its actual db row.
        if(k.kind==personal::Kind::medusa){
            const auto config=managed_supply::medusa_native::config();
            if(!config||(k.anomaly&&!config->script_binding)||(!k.anomaly&&config->script_binding&&!cop_medusa::ordinary(k.id,nullptr))){pickup::journal().fail();return S::recovery;}
            if(k.anomaly){
                if(!pickup::journal().anomaly_removal_ready(k,pickup::Clock::now()))return S::pending;
                if(!cop_medusa::anomaly_finish(k.id,*k.anomaly)||!pickup::journal().anomaly_retired(k,true,pickup::Clock::now())){pickup::journal().fail();return S::recovery;}
            }
        }
#endif
        return pickup::journal().complete_removal(k,true,pickup::Clock::now())?S::applied:S::pending;
    }catch(...){pickup::journal().fail();return S::recovery;}
}
namespace handoff_npc=managed_supply::npc_handoff;
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
namespace {
// The promoted CSE and actual local item must still match the exact
// pristine recipe immediately before stock Take and after actual NPC custody.
// In particular kolbasa/conserva are distinct sections of CFoodItem, not
// interchangeable with bread or each other after the event.
bool exact_handoff_supply(CGameObject& obj,CInventoryItem& item,const CSE_ALifeItem& entity,const resident_inventory::SupplyRecipe& recipe){
    if(!managed_supply::world_drop::reviewed_handoff(recipe.kind)||!resident_inventory::NativeSupply::config(recipe.kind)||
       typeid(entity)!=typeid(CSE_ALifeItem)||obj.GetClassId()!=recipe.cls||entity.m_tClassID!=recipe.cls||
       !entity.s_name.c_str()||std::strcmp(entity.s_name.c_str(),recipe.section)||
       ordinary_metadata(obj,item)!=section_id(recipe.section)||item.GetCondition()!=1.f||entity.m_fCondition!=1.f||
       item.Weight()!=entity.m_fMass||item.Cost()!=entity.m_dwCost||
       !item.cast_eatable_item()||item.cast_eatable_item()->GetRemainingUses()!=1||item.cast_eatable_item()->GetMaxUses()!=1)return false;
    if(recipe.kind==personal::Kind::antirad)return exact_antirad(obj,item,entity);
    if(managed_supply::world_drop::food(recipe.kind))return exact_food(obj,item,entity,recipe);
    return (recipe.kind==personal::Kind::medkit||recipe.kind==personal::Kind::bandage)&&typeid(obj)==typeid(CMedkit);
}
struct HandoffEventRows {CAI_Stalker* npc{};CInventoryItem* item{};CSE_ALifeHumanStalker* server_npc{};CSE_ALifeItem* server_item{};};
std::optional<HandoffEventRows> actual_handoff_event(const handoff_npc::Ticket& t,CGameObject& npc,CGameObject* obj,bool attached){
    const auto* recipe=resident_inventory::recipe(t.kind);
    if(!managed_supply::world_drop::reviewed_handoff(t.kind)||!recipe||!g_pGameLevel||g_pGameLevel!=t.receiver.scene||Level().Server!=t.receiver.server||
       !psNET_direct_connect||!OnServer()||!g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||&ai().alife().objects()!=t.receiver.registry||
       &npc!=t.receiver.object||static_cast<IGameObject*>(&npc)!=t.receiver.parent||npc.ID()!=t.receiver.id||Level().Objects.net_Find(npc.ID())!=&npc||
       !obj||obj->ID()!=t.id||Level().Objects.net_Find(t.id)!=obj||obj->H_Parent()||obj->getDestroy()||obj->object_removed()||!obj->Local())return {};
    auto* stalker=smart_cast<CAI_Stalker*>(&npc);auto* item=smart_cast<CInventoryItem*>(obj);
    if(!stalker||!item||item->m_pInventory||!obj->getReady())return {};
    const auto& sim=ai().alife();auto& host=*Level().Server;auto* local=host.GetServerClient();
    auto* e=dynamic_cast<CSE_ALifeItem*>(host.ID_to_entity(t.id));auto* r=dynamic_cast<CSE_ALifeHumanStalker*>(host.ID_to_entity(t.receiver.id));
    if(!e||!r||!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||local->ID.value()!=1||
       static_cast<const CSE_Abstract*>(e)!=t.entity||static_cast<const CSE_Abstract*>(r)!=t.receiver.entity||r->owner!=local||e->owner!=local||
       static_cast<std::uint32_t>(r->m_story_id)!=t.receiver.story||r->m_story_id!=npc.story_id()||sim.objects().object(t.receiver.id,true)!=r||
       sim.objects().object(t.id,true)!=e||sim.graph().level().object(t.receiver.id,true)!=r||!e->m_bALifeControl||!e->m_bOnline||!r->m_bALifeControl||!r->m_bOnline||
       !exact_handoff_supply(*obj,*item,*e,*recipe))return {};
    const auto* loose=sim.graph().level().object(t.id,true);const auto n=std::count(r->children.begin(),r->children.end(),t.id);
    if(attached?(e->ID_Parent!=r->ID||loose||n!=1):(e->ID_Parent!=UINT16_MAX||loose!=e||n!=0))return {};
    auto& inv=stalker->inventory();if(inv.GetOwner()!=static_cast<CInventoryOwner*>(stalker))return {};
    for(const auto* held:inv.m_all)if(!held||held->object().ID()==t.id)return {};
    return HandoffEventRows{stalker,item,r,e};
}
}
handoff_npc::TakeDecision npc_handoff_client_take(CGameObject& npc,std::uint16_t id,CGameObject* item,std::uint16_t event) noexcept{
    using D=handoff_npc::TakeDecision;auto& journal=handoff_npc::journal();
    const auto ticket=journal.pending_client(g_pGameLevel,id);if(!ticket)return D::ordinary;
    try{
        const auto rows=event==GE_OWNERSHIP_TAKE?actual_handoff_event(*ticket,npc,item,true):std::nullopt;
        if(!rows)return journal.client_take(*ticket,item,false,false,handoff_npc::Clock::now());
        // Reconfirm at the ACTUAL stock client take event, before any stock
        // H_SetParent or inventory callbacks can execute. A callback bound
        // during the asynchronous interval cannot slip through this guard.
        const bool safe=npc.Local()&&npc.getReady()&&!npc.getDestroy()&&!npc.object_removed()&&rows->npc->g_Alive()&&
            !rows->npc->IsTalking()&&!rows->npc->IsTrading()&&npc.OXRMP_NoBoundCallback(GameObject::eOnItemTake)&&
            npc.OXRMP_NoBoundCallback(GameObject::eItemToRuck)&&npc.OXRMP_NoBoundCallback(GameObject::eItemToSlot)&&
            npc.OXRMP_NoBoundCallback(GameObject::eItemToBelt)&&rows->npc->inventory().CanTakeItem(rows->item);
        return journal.client_take(*ticket,item,true,safe,handoff_npc::Clock::now());
    }catch(...){journal.fail();return D::fault;}
}
bool npc_handoff_skip_unlinked_reject(CGameObject& npc,std::uint16_t id,IGameObject* source,std::uint16_t event) noexcept{
    if(event!=GE_OWNERSHIP_REJECT)return false;
    auto& journal=handoff_npc::journal();const auto ticket=journal.expected_reject(g_pGameLevel,id,&npc);if(!ticket)return false;
    try{
        auto* item=smart_cast<CGameObject*>(source);const auto rows=actual_handoff_event(*ticket,npc,item,false);
        // One exact stock reject of a never-locally-attached item: native
        // server/ALife has detached it, so there is no CInventory::DropItem
        // to perform. Never run its asserting/side-effect path on this item.
        if(rows&&journal.detached_reject(*ticket,item,true)){gone(id);state().next={};return true;}
        // Missing/changed native proof cannot justify a speculative local
        // DropItem either. Keep the failed receipt and checkpoint fence.
        journal.fail();return true;
    }catch(...){journal.fail();return true;}
}
std::optional<handoff_npc::Receiver> npc_receiver(CGameObject& npc,CActor& guest,personal::Kind kind,bool require_capacity) noexcept{
    try{
        const auto* recipe=resident_inventory::recipe(kind);if(!managed_supply::world_drop::reviewed_handoff(kind)||!recipe)return {};
        if(!native::is_host()||!sync_context()||!g_pGameLevel||!Level().Server||!g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized()||
           &guest==g_actor||!guest.g_Alive()||!psNET_direct_connect||!OnServer()||Level().IsDemoPlayStarted()||Level().IsDemoPlayFinished()||
           npc.ID()==UINT16_MAX||npc.ID()==0||Level().Objects.net_Find(npc.ID())!=&npc||npc.story_id()==INVALID_STORY_ID||
           !npc.Local()||!npc.getReady()||npc.getDestroy()||npc.object_removed()||!npc.getEnabled()||npc.H_Parent()||
           !resident::dynamic_walk::bounded_point(npc.Position())||!resident::dynamic_walk::bounded_point(guest.Position())||
           npc.Position().distance_to_sqr(guest.Position())>4.f)return {};
        auto* stalker=smart_cast<CAI_Stalker*>(&npc);if(!stalker||!stalker->g_Alive()||stalker->IsTalking()||stalker->IsTrading()||
           !npc.OXRMP_NoBoundCallback(GameObject::eOnItemTake)||!npc.OXRMP_NoBoundCallback(GameObject::eItemToRuck)||
           !npc.OXRMP_NoBoundCallback(GameObject::eItemToSlot)||!npc.OXRMP_NoBoundCallback(GameObject::eItemToBelt)||!resident_inventory::NativeSupply::config(kind))return {};
        auto& inv=stalker->inventory();if(inv.GetOwner()!=static_cast<CInventoryOwner*>(stalker)||
           !std::isfinite(inv.TotalWeight())||!std::isfinite(stalker->MaxCarryWeight()))return {};
        if(require_capacity&&inv.TotalWeight()+pSettings->r_float(recipe->section,"inv_weight")>stalker->MaxCarryWeight())return {};
        auto& list=Level().Objects;const u32 count=list.o_count();if(count>8192)return {};unsigned found=0;
        for(u32 n=0;n<count;++n)if(list.o_get_by_iterator(n)==&npc)++found;if(found!=1)return {};
        auto* local=Level().Server->GetServerClient();if(!local||local->ID.value()!=1||!local->flags.bLocal||!local->flags.bConnected||Level().Server->ID_to_client(local->ID)!=local)return {};
        const auto& sim=ai().alife();const auto* e=dynamic_cast<const CSE_ALifeHumanStalker*>(Level().Server->ID_to_entity(npc.ID()));
        if(!e||!e->g_Alive()||e->m_alife_simulator!=&sim||!e->m_bALifeControl||!e->m_bOnline||e->m_story_id!=npc.story_id()||
           !campaign_native::host_world_row(e,local,sim.objects().object(npc.ID(),true),ai().game_graph(),npc.ID(),npc.cNameSect().c_str(),npc.story_id(),Level().name().c_str())||
           sim.graph().level().object(npc.ID(),true)!=e)return {};
        return handoff_npc::Receiver{g_pGameLevel,Level().Server,&sim.objects(),&npc,static_cast<IGameObject*>(&npc),static_cast<const CSE_Abstract*>(e),npc.ID(),static_cast<std::uint32_t>(npc.story_id())};
    }catch(...){return {};}
}
managed_supply::world_drop::Status poll_npc_handoff(const handoff_npc::Ticket& ticket,const managed_supply::world_drop::Key& key,CGameObject& npc,CActor& guest) noexcept{
    using S=managed_supply::world_drop::Status;using P=handoff_npc::Journal::Phase;namespace wd=managed_supply::world_drop;
    try{
        auto& journal=handoff_npc::journal();const auto phase=journal.phase(ticket,handoff_npc::Clock::now());
        if(!g_pGameLevel||g_pGameLevel!=ticket.receiver.scene||Level().Server!=ticket.receiver.server||&npc!=ticket.receiver.object||
           Level().Objects.net_Find(ticket.receiver.id)!=ticket.receiver.parent)return S::recovery;
        const auto* recipe=resident_inventory::recipe(key.kind);if(!wd::reviewed_handoff(key.kind)||!recipe)return S::recovery;
        const auto receiver=npc_receiver(npc,guest,key.kind,phase==P::promoting);
        if(!handoff_npc::matches(ticket,key)||!receiver||!handoff_npc::same(*receiver,ticket.receiver)||phase==P::fault||phase==P::idle)return S::recovery;
        const auto& sim=ai().alife();auto& host=*Level().Server;auto* target=smart_cast<CAI_Stalker*>(&npc);
        auto* r=dynamic_cast<CSE_ALifeHumanStalker*>(host.ID_to_entity(receiver->id));
        const auto* e=dynamic_cast<const CSE_ALifeItem*>(sim.objects().object(key.id,true));
        if(!r||!target||!e||static_cast<const CSE_Abstract*>(e)!=key.entity||typeid(*e)!=typeid(CSE_ALifeItem)||e->ID!=key.id||!e->can_save()||e->m_tClassID!=recipe->cls||!e->s_name.c_str()||std::strcmp(e->s_name.c_str(),recipe->section))return S::recovery;
        auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(key.id));auto* item=obj?smart_cast<CInventoryItem*>(obj):nullptr;
        if(phase==P::promoting){
            if(wd::journal().pending(key,wd::Clock::now())!=S::pending||e->ID_Parent!=UINT16_MAX)return S::recovery;
            if(!e->m_bOnline)return e->owner?S::recovery:S::pending;
            if(!confirm_promoted(key.id,key.registry,key.entity,key.birth,key.origin,key.kind))return S::pending;
            if(!obj||!item||!obj->Local()||obj->object_removed()||obj->H_Parent()||item->m_pInventory||!exact_handoff_supply(*obj,*item,*e,*recipe)||
               obj->Position().distance_to_sqr(npc.Position())>4.f||std::count(r->children.begin(),r->children.end(),key.id))return S::recovery;
            auto& inv=target->inventory();
            for(const auto* held:inv.m_all)if(!held||held->object().ID()==key.id)return S::recovery;
            if(!inv.CanTakeItem(item)||!journal.taking(ticket,key,obj,handoff_npc::Clock::now())||!wd::journal().visible(key,wd::Clock::now()))return S::recovery;
            // Actual normal local NPC take, same stock server ownership/ALife
            // path as the original transfer's GE_TRADE_BUY. No protected actor
            // is sent a stock event. Client Take occurs on its genuine queue.
            target->generate_take_event(obj);
            // Do not dereference borrowed native pointers after stock calls:
            // this next exact scan will prove both server and client custody.
            return S::pending;
        }
        if(!obj||!item||!journal.exact_object(ticket,obj)||host.ID_to_entity(key.id)!=key.entity||e->owner!=r->owner||e->ID_Parent!=receiver->id||
           !e->m_bOnline||!e->m_bALifeControl||sim.graph().level().object(key.id,true)||std::count(r->children.begin(),r->children.end(),key.id)!=1||
           obj->getDestroy()||obj->object_removed()||!exact_handoff_supply(*obj,*item,*e,*recipe))return S::recovery;
        const auto& points=sim.graph().objects();if(e->m_tGraphID>=points.size()||points[e->m_tGraphID].objects().objects().count(key.id))return S::recovery;
        auto& inv=target->inventory();if(!obj->H_Parent()&&!item->m_pInventory&&phase==P::taking)return S::pending;
        auto& list=Level().Objects;const u32 count=list.o_count();if(count>8192)return S::recovery;
        unsigned live=0;for(u32 n=0;n<count;++n){const auto* current=list.o_get_by_iterator(n);if(!current)return S::recovery;if(current->ID()==key.id){if(current!=obj)return S::recovery;++live;}}
        unsigned carried=0;for(const auto* held:inv.m_all){if(!held)return S::recovery;if(held->object().ID()==key.id){if(held!=item)return S::recovery;++carried;}}
        if(live!=1||carried!=1||obj->H_Parent()!=static_cast<IGameObject*>(target)||item->m_pInventory!=&inv||item->CurrPlace()!=eItemPlaceRuck||item->GetDropManual()||
           std::count(inv.m_all.begin(),inv.m_all.end(),item)!=1||std::count(inv.m_ruck.begin(),inv.m_ruck.end(),item)!=1||
           !journal.delivered(ticket,obj,handoff_npc::Clock::now()))return S::recovery;
        return S::applied;
    }catch(...){handoff_npc::journal().fail();return managed_supply::world_drop::Status::recovery;}
}
#else
handoff_npc::TakeDecision npc_handoff_client_take(CGameObject&,std::uint16_t,CGameObject*,std::uint16_t) noexcept{return handoff_npc::TakeDecision::ordinary;}
bool npc_handoff_skip_unlinked_reject(CGameObject&,std::uint16_t,IGameObject*,std::uint16_t) noexcept{return false;}
std::optional<handoff_npc::Receiver> npc_receiver(CGameObject&,CActor&,personal::Kind,bool) noexcept{return {};}
managed_supply::world_drop::Status poll_npc_handoff(const handoff_npc::Ticket&,const managed_supply::world_drop::Key&,CGameObject&,CActor&) noexcept{return managed_supply::world_drop::Status::denied;}
#endif
void retire_pending_promotion(const CGameObject& obj){
    if(!managed_supply::world_drop::journal().blocked()||!g_ai_space||!g_ai_space->get_alife()||!ai().alife().initialized())return;
    const auto& registry=ai().alife().objects();const auto* e=registry.object(obj.ID(),true);
    if(e)managed_supply::world_drop::journal().stock_transition(&registry,obj.ID(),static_cast<const CSE_Abstract*>(e));
}
void stock_parent_changing(CGameObject& obj,IGameObject* target,bool just_before_destroy) noexcept {
    stock_quest_pickup::corpse_parent_changing(obj,target,just_before_destroy);
    try{
        if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel)return;
        // A stock jacket pickup/drop can preserve native IDs and spawn_time.
        // Retire its OV13 placement before the real parent transition, even
        // when there was no legacy ground token and no intervening scan.
        if(native_world_props::jacket_section(obj)||native_world_props::echo_section(obj))native_world_props::forget(obj.ID());
        if(native_world_props::weapon_object(obj)||native_world_props::retail_gear_object(obj))native_world_props::forget(obj.ID());
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(auto k=pickup::journal().pending_host_ruck(g_pGameLevel,obj.ID())){
            auto* item=smart_cast<CInventoryItem*>(&obj);
            IGameObject* source=k->host_ruck->parent?static_cast<IGameObject*>(corpse_ruck_after_server(*k)):
                (host_ruck_after_server(*k)?static_cast<IGameObject*>(g_actor):nullptr);
            auto* owner=source?smart_cast<CInventoryOwner*>(source):nullptr;
            bool no_slot=false;
            if(owner&&item){
                const auto& inv=owner->inventory();no_slot=true;
                for(u32 n=inv.FirstSlot();n<=inv.LastSlot();++n)
                    if(inv.ItemFromSlot(static_cast<u16>(n))==item){no_slot=false;break;}
            }
            const bool exact=source&&owner&&item&&no_slot&&k->object==&obj&&obj.H_Parent()==source&&!target&&just_before_destroy&&obj.object_removed()&&
                Level().Objects.net_Find(obj.ID())==&obj&&!item->m_pInventory&&
                std::count(owner->inventory().m_all.begin(),owner->inventory().m_all.end(),item)==0&&
                std::count(owner->inventory().m_ruck.begin(),owner->inventory().m_ruck.end(),item)==0&&
                std::count(owner->inventory().m_belt.begin(),owner->inventory().m_belt.end(),item)==0;
            pickup::journal().host_detach(*k,exact,pickup::Clock::now());
        }else
#endif
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        if(auto k=pickup::journal().pending_box(g_pGameLevel,obj.ID())){
            auto* box=box_after_server(*k);
            const bool exact=box&&k->object==&obj&&obj.H_Parent()==box&&!target&&just_before_destroy&&obj.object_removed()&&
                Level().Objects.net_Find(obj.ID())==&obj&&std::count(box->m_items.begin(),box->m_items.end(),obj.ID())==0;
            pickup::journal().box_detach(*k,exact,pickup::Clock::now());
        }else
#else
        (void)just_before_destroy;
#endif
        pickup::journal().parent_changing(g_pGameLevel,obj.ID(),obj.H_Parent()?smart_cast<CGameObject*>(obj.H_Parent()):nullptr,target?smart_cast<CGameObject*>(target):nullptr);
        handoff_npc::journal().changing(g_pGameLevel,obj.ID(),&obj,target);
        retire_pending_promotion(obj);stock_scope();auto* item=smart_cast<CInventoryItem*>(&obj);
        if(!item||(!state().items.binding(obj.ID())&&!state().stock_edges.pending(obj.ID())&&!ordinary_metadata(obj,*item)))return;
        state().stock_edges.note(obj.ID(),target?target->ID():UINT16_MAX,&obj);
        // Before stock callbacks, retirement prevents a pickup/drop of this
        // same engine ID from coalescing into its previous public identity.
        gone(obj.ID());state().next={};
    }catch(...){state().stock_edges.invalidate();gone(obj.ID());}
}
void stock_destroying(CGameObject& obj) noexcept {
    stock_plant_custody::destroying(obj);
    stock_quest_pickup::destroying(obj);
    try{
        if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel)return;
        pickup::journal().destroying(g_pGameLevel,obj.ID(),&obj);
        handoff_npc::journal().destroying(g_pGameLevel,obj.ID());
        if(native_world_props::jacket_section(obj)||native_world_props::echo_section(obj))native_world_props::forget(obj.ID());
        if(native_world_props::weapon_object(obj)||native_world_props::retail_gear_object(obj))native_world_props::forget(obj.ID());
        retire_pending_promotion(obj);stock_scope();auto* item=smart_cast<CInventoryItem*>(&obj);
        if(item&&(state().items.binding(obj.ID())||state().stock_edges.pending(obj.ID())||ordinary_metadata(obj,*item)))state().stock_edges.retire(obj.ID(),&obj);
    }catch(...){state().stock_edges.invalidate();gone(obj.ID());}
}
bool checkpoint_clear() noexcept {
    try{
        if(stock_plant_custody::checkpoint_blocked()||stock_quest_pickup::checkpoint_blocked())return false;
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
void reset_stock_world() noexcept {auto& s=state();s.stock_edges.reset();s.items.enter({});s.public_items={};s.stock_births.clear();s.recent.clear();s.level_instance=nullptr;s.server_instance=nullptr;s.next={};}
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
    state().items.gone(id);state().public_items.gone(id);state().stock_births.erase(id);state().recent.erase(id);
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
    if(protected_count>ground_loot::max_drops)return;
    const auto limit=ground_loot::max_drops-protected_count;
    const auto now=Clock::now();
    std::vector<std::pair<std::uint32_t,u16>> pins;
    for(auto at=s.recent.begin();at!=s.recent.end();){
        const auto id=at->first;
        if(!recent_current(s,id,now)||std::none_of(candidates.begin(),candidates.end(),[&](const auto& c){return c.local==id;}))at=s.recent.erase(at);
        else{pins.emplace_back(at->second.token,id);++at;}
    }
    // Preserve new actual drops briefly across relevance rescans and both
    // replaceable publications. Never synthesize one from a pending CSE.
    std::sort(pins.rbegin(),pins.rend());std::vector<u16> selected;
    for(const auto& pin:pins){if(selected.size()==limit)break;selected.push_back(pin.second);}
    const auto ranked=ground_tracking::nearest_fair(candidates,centers,limit-selected.size(),radius,selected);
    selected.insert(selected.end(),ranked.begin(),ranked.end());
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
        if(!actual(b.local,section,p)||section!=b.section){s.public_items.gone(b.local);s.stock_births.erase(b.local);s.recent.erase(b.local);return false;}
        if(const auto* witness=s.public_items.get(b.local)){
            auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(b.local));
            if(!obj||!witness->matches(obj,public_server(*obj))){
                s.public_items.gone(b.local);s.stock_births.erase(b.local);s.recent.erase(b.local);return false;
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

#include "stock_plant_custody_native.inc"
#include "stock_quest_pickup_native.inc"
