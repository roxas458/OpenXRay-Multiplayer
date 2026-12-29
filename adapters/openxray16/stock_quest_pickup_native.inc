// Included once after the stock ground custody implementation. A signed
// guest request to take an original shared quest item changes actor0's
// original inventory, never creates a stand-in item or guest-private copy.
#include "stock_quest_pickup_native.hpp"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "PDA.h"
#include "game_cl_base.h"
#include "GameTask.h"
#include "alife_registry_wrappers.h"
#include "GametaskManager.h"
#include "map_manager.h"
#include "map_location.h"
#include "stock_quest_witness.hpp"
#include "stock_story_life_native.hpp"
#include "stock_task_party_script.hpp"
#include "stock_story_zone_native.hpp"
#include "stock_task_shared_effect_native.hpp"
#include "original_surge_task_adapter_native.hpp"
#include "private_route_hooks.hpp"
#include "managed_scripted_emission.hpp"

// The original passive physics binder registers an actual eUseObject
// callback. Check the installed function and exact receiver without
// executing it or obtaining a new callback slot.
bool CGameObject::OXRMP_StockQuestPickupUseCallback()noexcept{
    namespace box=oxrmp::ground_native::cop_box;namespace cs=oxrmp::ground_native::cop_supply;
    try{
        auto* binder=GetScriptBinderObject();
        if(!binder)return OXRMP_NoBoundCallback(GameObject::eUseObject);
        if(!m_callbacks||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
        const auto it=m_callbacks->find(GameObject::eUseObject);
        if(it==m_callbacks->end()||!it->second)return false;
        const auto& fn=it->second.OXRMP_CallbackFunctor();const auto& receiver=it->second.OXRMP_CallbackReceiver();
        auto* vm=GEnv.ScriptEngine->lua();const auto expected=box::installed();
        if(!vm||lua_gethook(vm)||!expected||!fn.is_valid()||fn.interpreter()!=vm||!receiver.is_valid()||receiver.interpreter()!=vm)return false;
        struct Probe{CScriptBinderObject* binder;const luabind::object* fn;const luabind::object* receiver;const box::Original* expected;bool ok;};
        Probe p{binder,&fn,&receiver,&*expected,false};const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);
        const auto result=lua_cpcall(vm,[](lua_State* l)->int{
            auto* p=static_cast<Probe*>(lua_touserdata(l,1));if(!p||!lua_checkstack(l,32))return 0;
            p->fn->push(l);const auto actual=cs::code(l,lua_gettop(l),0);
            if(!actual||*actual!=p->expected->use||!cs::environment(l,lua_gettop(l),"bind_physic_object"))return 0;
            lua_settop(l,1);p->receiver->push(l);const int receiver=lua_gettop(l);
            p->ok=luabind::get_back_reference(l,p->binder)&&lua_rawequal(l,receiver,-1);return 0;
        },&p);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);return !result&&p.ok;
    }catch(...){return false;}
}


// Observe the actual configured actor callback that stock InventoryBox invokes
// after local child detach. The private stock script supplies its prototype;
// no callback or quest code is copied into or executed by this inspection.
bool CGameObject::OXRMP_StockQuestBoxTakeCallback()noexcept{
    namespace cs=oxrmp::ground_native::cop_supply;
    try{
        auto* binder=GetScriptBinderObject();
        if(!binder||!binder->m_object||binder->m_object!=OXRMP_ExistingLuaGameObject()||
           &binder->m_object->object()!=this||!m_callbacks||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
        const auto it=m_callbacks->find(GameObject::eInvBoxItemTake);
        if(it==m_callbacks->end()||!it->second)return false;
        const auto& fn=it->second.OXRMP_CallbackFunctor();const auto& receiver=it->second.OXRMP_CallbackReceiver();
        auto* vm=GEnv.ScriptEngine->lua();
        if(!vm||lua_gethook(vm)||!fn.is_valid()||fn.interpreter()!=vm||!receiver.is_valid()||receiver.interpreter()!=vm)return false;
        const auto leaf=oxrmp::stock_alife_condition::detail::mounted_slice(oxrmp::ground_native::cop_host_credit::inputs[5],4894,4929);
        if(!leaf)return false;
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return false;
        const auto code=std::string("return function(self,box,item)")+*leaf;
        if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_stock_box_take_shape")||lua_pcall(scratch.vm,0,1,0))return false;
        const auto expected=cs::code(scratch.vm,1,0);if(!expected)return false;
        struct Probe{CScriptBinderObject* binder;const luabind::object* fn;const luabind::object* receiver;const cs::Bytes* expected;bool ok;};
        Probe p{binder,&fn,&receiver,&*expected,false};const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);
        const auto result=lua_cpcall(vm,[](lua_State* l)->int{
            auto* p=static_cast<Probe*>(lua_touserdata(l,1));if(!p||!lua_checkstack(l,48))return 0;
            p->fn->push(l);const auto actual=cs::code(l,lua_gettop(l),0);
            if(!actual||*actual!=*p->expected||!cs::environment(l,lua_gettop(l),"bind_stalker"))return 0;
            lua_settop(l,1);p->receiver->push(l);const auto receiver=lua_gettop(l);
            const auto* cls=cs::klass(l,"bind_stalker","actor_binder");
            p->ok=cls&&cs::exact_instance(l,receiver,cls,"actor_binder")&&
                luabind::get_back_reference(l,p->binder)&&lua_rawequal(l,receiver,-1);return 0;
        },&p);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);return !result&&p.ok;
    }catch(...){return false;}
}

// Defined by the pinned original inventory UI. It transfers one existing
// child, following the original reject/take packet and callback order.
void move_item_from_to(u16,u16,u16);

namespace oxrmp::stock_quest_pickup {
namespace {
namespace geom=resident::reach_geometry;
using Clock=std::chrono::steady_clock;
using Source=Offer;
struct Pending {
    Source source;const void* level{};const void* server{};const void* registry{};
    std::uint64_t scene{},load{},epoch{};lifetime::Mark role;
    Clock::time_point deadline;bool failed{},box_callback{},corpse_detached{},corpse_attached{};
};
std::optional<Pending>& active(){static thread_local std::optional<Pending> p;return p;}
bool same_scene(const Pending& p){
    return g_pGameLevel&&p.level==g_pGameLevel&&p.server==Level().Server&&p.scene&&p.scene==private_route_native::scene_serial(&Level())&&
        p.load&&p.load==managed_scripted_emission::native_load_serial()&&p.epoch&&p.epoch==native::connection_epoch()&&
        g_ai_space&&ai().get_alife()&&p.registry==&ai().alife().objects();
}
// No object name supplied over the network and no section-specific quest
// table. The *current* original task root must own the *same* live map
// location and entity, not a location guessed from a marker coordinate.
std::optional<std::pair<const CGameTask*,const CMapLocation*>> task_target(u16 id,const CSE_ALifeDynamicObject& entity){
    auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
    const auto* rows=stock_quest::owner_rows(registry);
    if(!rows||rows!=Level().GameTaskManager().OXRMP_TaskRows()||rows->size()>journal_rows_max)return {};
    const auto& manager=Level().MapManager();const auto* roster=manager.OXRMP_MapLocationRows();
    if(!roster||roster->size()>8192||manager.OXRMP_MapDeferredDestroy().size()>8192)return {};
    std::optional<std::pair<const CGameTask*,const CMapLocation*>> found;
    unsigned objectives=0;std::set<const CGameTask*> roots;
    for(const auto& row:*rows){
        const auto* task=row.game_task;
        if(!task||row.task_id!=task->m_ID||!roots.insert(task).second)return {};
        const auto count=std::size_t(task->GetObjectivesCount(true))+1u;
        if(count>journal_rows_max-objectives)return {};objectives+=unsigned(count);
        for(std::size_t n=0;n<count;++n){
            const auto& objective=task->Objective(static_cast<TASK_OBJECTIVE_ID>(n));
            if(task->GetTaskState()!=eTaskStateInProgress||objective.GetTaskState()!=eTaskStateInProgress||objective.m_map_object_id!=id)continue;
            auto* spot=objective.m_linked_map_location;
            if(!spot||found||std::count(manager.OXRMP_MapDeferredDestroy().begin(),manager.OXRMP_MapDeferredDestroy().end(),spot))return {};
            unsigned matches=0;
            for(const auto& native:*roster)if(native.location==spot){
                if(++matches!=1||!native.actual||native.object_id!=id||native.spot_type!=objective.m_map_location)return {};
            }
            if(matches!=1||!objective.m_map_location.size()||spot->ObjectID()!=id||spot->m_owner_task_id!=task->m_ID||
               typeid(*spot)!=typeid(CMapLocation)||!spot->Serializable()||!spot->OXRMP_MapProjectionCurrent(Device.dwFrame,Device.dwTimeGlobal)||
               !spot->LevelMapSpot()||spot->GetLevelName()!=Level().name()||spot->OXRMP_MapOwnerEntity()!=&entity)return {};
            found=std::make_pair(task,spot);
        }
    }
    return found;
}
bool passive_ini(const CInifile* ini){
    if(!ini)return true;
    unsigned known=0;
    if(ini->section_exist("collide")){
        ++known;if(ini->line_count("collide")!=2||!ini->line_exist("collide","ignore_static")||!ini->line_exist("collide","ignore_small_objects"))return false;
    }
    // A real task can point at a story-tagged PDA. Keep the story row
    // intact; no generic story/logic callback is guessed by this lane.
    if(ini->section_exist("story_object")){
        ++known;if(ini->line_count("story_object")!=1||!ini->line_exist("story_object","story_id"))return false;
    }
    return ini->sections().size()==known;
}
bool original_passive_pda(CPda& obj,const CSE_ALifeItemPDA& entity){
    namespace cs=ground_native::cop_supply;namespace box=ground_native::cop_box;
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!box::no_treasure(obj.ID()))return false;
    auto* vm=GEnv.ScriptEngine->lua();auto* binder=obj.GetScriptBinderObject();
    if(!vm||lua_gethook(vm))return false;
    const auto prototype=box::installed();if(!prototype)return false;
    struct Probe{CPda* obj;const CSE_ALifeItemPDA* entity;const box::Original* prototype;bool ok;};
    Probe p{&obj,&entity,&*prototype,false};const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);
    const auto result=lua_cpcall(vm,[](lua_State* l)->int{
        auto* p=static_cast<Probe*>(lua_touserdata(l,1));if(!p||!lua_checkstack(l,96))return 0;
        if(p->obj->GetClassId()==xray::make_clsid("S_PDA   ")){
            const auto* cls=cs::klass(l,"se_item","se_pda");
            if(!cls||!luabind::get_back_reference(l,p->entity)||!cs::exact_instance(l,lua_gettop(l),cls,"se_pda")||!cs::no_secret(l,lua_gettop(l)))return 0;
        }
        lua_settop(l,1);
        auto* binder=p->obj->GetScriptBinderObject();
        if(!binder){p->ok=true;return 0;}
        if(!binder->m_object||binder->m_object!=p->obj->OXRMP_ExistingLuaGameObject()||&binder->m_object->object()!=p->obj)return 0;
        const auto* cls=cs::klass(l,"bind_physic_object","generic_physics_binder");
        if(!cls||!luabind::get_back_reference(l,binder)||!box::native_relcase(l,lua_gettop(l),cls,*p->prototype))return 0;
        lua_settop(l,1);
        if(!luabind::get_back_reference(l,binder)||!cs::exact_instance(l,lua_gettop(l),cls,"generic_physics_binder")||
           !box::inert_storage(l,lua_gettop(l),p->obj->ID(),binder->m_object))return 0;
        p->ok=true;return 0;
    },&p);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);return !result&&p.ok;
}
// Snag's original dropped package is unusual: a real story PDA with
// quest_item=false. Once the stock script has awarded it, the task can
// point directly at that very package if it was dropped. This is not a
// substitute for the original first award, box opening, hand-in or reward.
bool package_lineage(CPda& obj,const CGameTask& task){
    constexpr char section[]="zat_b33_safe_container";
    namespace trace=stock_story_life_condition::contact_trace;
    const auto text=[&](const char* key,const char* expected){
        const char* value=pSettings->line_exist(section,key)?pSettings->r_string(section,key):nullptr;
        return value&&!std::strcmp(value,expected);};
    if(!obj.cNameSect().c_str()||std::strcmp(obj.cNameSect().c_str(),section)||
       !task.m_ID.c_str()||std::strcmp(task.m_ID.c_str(),"zat_b33_zaporojec")||
       !Level().name().c_str()||std::strcmp(Level().name().c_str(),"zaton")||
       !g_actor||!g_actor->HasInfo("zat_b33_find_package")||g_actor->HasInfo("zat_b33_refuse_task")||
       g_actor->HasInfo("zat_b33_package_returned")||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||
       obj.GetClassId()!=xray::make_clsid("S_PDA   ")||!text("story_id",section)||
       !text("visual","dynamics\\equipments\\quest\\safe_container.ogf")||
       !text("script_binding","bind_physic_object.init")||pSettings->line_exist(section,"play_function")||
       !xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
    constexpr original_surge_task::cop::Pin items{29903,{{0xdb,0x17,0x47,0x33,0xe7,0x28,0x24,0xc3,0x13,0x56,0xa0,0x2f,0xc1,0xb7,0xab,0x36,0xac,0xd0,0x4d,0x48}},UINT64_C(0xbce1fd27ec8fca7d)};
    const auto& tasks=stock_task_party::dependencies[6]; // pinned tm_zaton.ltx, actual branch read by the stock task manager
    return original_surge_task::cop_resource("$game_config$","misc\\quest_items.ltx",items)&&
        original_surge_task::cop_resource(tasks.alias,tasks.path,tasks.pin)&&
        trace::observe_registered_pair(GEnv.ScriptEngine->lua(),section,obj.ID(),true)==trace::Pair::matched;
}

// The supplied stock task deliberately has no map marker while searching
// the key crates. These literal child/box pairs come from the original
// spawn_object_in calls, not from arbitrary requests or the nearest marker.
struct BoxRule{const char* alias;const char* section;CLASS_ID cls;bool flagged;unsigned stage;};
constexpr BoxRule box_rules[]{
    {"zat_b12_key_1_box","zat_b12_key_1",CLSID_DEVICE_PDA,true,1},
    {"zat_b12_key_1_box","zat_b12_documents_1",xray::make_clsid("S_PDA   "),true,1},
    {"zat_b12_key_1_box","zat_b12_documents_2",xray::make_clsid("S_PDA   "),true,1},
    {"zat_b12_key_2_box","zat_b12_key_2",CLSID_DEVICE_PDA,true,2},
    {"zat_b12_key_2_box","zat_b12_documents_2",xray::make_clsid("S_PDA   "),true,2},
    {"zat_b57_gas_box","zat_b57_gas",xray::make_clsid("S_PDA   "),false,3}
};
const CGameTask* gas_task(){
    if(!g_actor||!g_actor->HasInfo("zat_b57_den_of_the_bloodsucker_search_gas_give")||
       g_actor->HasInfo("zat_b57_actor_has_gas")||g_actor->HasInfo("zat_b57_den_of_the_bloodsucker_place_gas_give")||
       g_actor->HasInfo("zat_b57_den_of_the_bloodsucker_twist_vintil_give")||
       g_actor->HasInfo("zat_b57_den_of_the_bloodsucker_wait_destroy_give")||
       g_actor->HasInfo("zat_b57_den_of_the_bloodsucker_tell_stalkers_about_destroy_lair_give")||
       g_actor->HasInfo("zat_b38_den_of_the_bloodsucker_complete"))return nullptr;
    auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
    const auto* rows=stock_quest::owner_rows(registry);
    if(!rows||rows->size()>journal_rows_max||rows!=Level().GameTaskManager().OXRMP_TaskRows())return nullptr;
    const CGameTask* root=nullptr;std::set<const CGameTask*> visited;
    for(const auto& row:*rows){
        if(!row.game_task||row.task_id!=row.game_task->m_ID||!visited.insert(row.game_task).second)return nullptr;
        if(row.task_id.c_str()&&!std::strcmp(row.task_id.c_str(),"zat_b38_den_of_the_bloodsucker_inform_stalkers")&&
           row.game_task->GetTaskState()==eTaskStateInProgress){
            if(root)return nullptr;root=row.game_task;
        }
    }
    return root;
}
bool pinned_box_sources(){
    namespace cop=original_surge_task::cop;
    constexpr cop::NamedPin files[]{
        {R"(misc\quest_items.ltx)",{29903,{{0xdb,0x17,0x47,0x33,0xe7,0x28,0x24,0xc3,0x13,0x56,0xa0,0x2f,0xc1,0xb7,0xab,0x36,0xac,0xd0,0x4d,0x48}},UINT64_C(0xbce1fd27ec8fca7d)}},
        {R"(misc\items.ltx)",{19529,{{0xce,0x27,0x13,0xf0,0xbe,0xa1,0x44,0xc0,0xa0,0xc8,0xc9,0x8d,0xd1,0x0c,0x9f,0xf8,0x40,0xa2,0xfd,0x9a}},UINT64_C(0x9528362da0fd8854)}},
        {R"(scripts\zaton\zat_b12_item_spawner.ltx)",{1108,{{0x9d,0xe7,0x5a,0x53,0x44,0xf2,0x04,0xf1,0x2a,0xdb,0x54,0x6a,0x1c,0x5c,0x22,0x8c,0x23,0xee,0xef,0xf2}},UINT64_C(0xe68b5db16b8cc6ea)}},
        {R"(scripts\zaton\zat_b12_conteiner.ltx)",{2594,{{0x3f,0x38,0x8a,0x21,0x89,0xac,0xf3,0xc8,0xa5,0xb8,0x4a,0x6b,0x1a,0xaa,0x8d,0x45,0x19,0x2e,0xd6,0xb3}},UINT64_C(0xacdfde0425899e91)}},
        {R"(scripts\zaton\zat_b12_quest_line.ltx)",{707,{{0xa2,0x31,0x84,0xbb,0xb5,0x19,0xdc,0xc8,0x6a,0x4c,0xab,0xc0,0x60,0xc9,0xbc,0xbe,0xc3,0x4d,0x73,0x71}},UINT64_C(0x3655579fac1595d)}}
    };
    if(!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
    const auto& task=stock_task_party::dependencies[6];
    if(!original_surge_task::cop_resource(task.alias,task.path,task.pin))return false;
    for(const auto& file:files)if(!original_surge_task::cop_resource("$game_config$",file.name,file.pin))return false;
    return true;
}
bool rule_stage(const BoxRule& rule){
    // Opening the physical gas container is the real original two-lock
    // script. Neither this lane nor the pickup event executes that script,
    // consumes keys, changes a flag, opens/reveals a box or spawns an item.
    return rule.stage==3?g_actor->HasInfo("zat_b12_conteiner_open")&&g_actor->HasInfo("zat_b12_actor_have_keys"):
        !g_actor->HasInfo("zat_b12_conteiner_open")&&g_actor->HasInfo(rule.stage==1?"zat_b12_item_1_spawned":"zat_b12_item_2_spawned");
}
bool original_quest_box(CInventoryBox& obj,const CSE_ALifeInventoryBox& entity,bool after_locks){
    namespace cs=ground_native::cop_supply;namespace box=ground_native::cop_box;
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!box::no_treasure(obj.ID())||
       !obj.OXRMP_StockQuestPickupUseCallback())return false;
    auto* vm=GEnv.ScriptEngine->lua();auto* binder=obj.GetScriptBinderObject();const auto prototype=box::installed();
    if(!vm||lua_gethook(vm)||!prototype||!binder||!binder->m_object||
       binder->m_object!=obj.OXRMP_ExistingLuaGameObject()||&binder->m_object->object()!=&obj)return false;
    struct Probe{CInventoryBox* obj;const CSE_ALifeInventoryBox* entity;const box::Original* prototype;bool after_locks,ok;};
    Probe p{&obj,&entity,&*prototype,after_locks,false};const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);
    const auto result=lua_cpcall(vm,[](lua_State* l)->int{
        auto* p=static_cast<Probe*>(lua_touserdata(l,1));if(!p||!lua_checkstack(l,128))return 0;
        const auto* cls=cs::klass(l,"se_item","se_invbox");
        if(!cls||!luabind::get_back_reference(l,p->entity)||!cs::exact_instance(l,lua_gettop(l),cls,"se_invbox")||
           !cs::no_secret(l,lua_gettop(l)))return 0;
        lua_settop(l,1);auto* binder=p->obj->GetScriptBinderObject();
        const auto* binder_cls=cs::klass(l,"bind_physic_object","generic_physics_binder");
        if(!binder_cls||!luabind::get_back_reference(l,binder)||!box::native_relcase(l,lua_gettop(l),binder_cls,*p->prototype))return 0;
        lua_settop(l,1);
        if(!luabind::get_back_reference(l,binder)||!cs::exact_instance(l,lua_gettop(l),binder_cls,"generic_physics_binder"))return 0;
        const int userdata=lua_gettop(l);
        if(box::inert_storage(l,userdata,p->obj->ID(),binder->m_object,true)){p->ok=true;return 0;}
        // Some installations bind the gas box to the original final
        // ph_idle@open scheme itself, not just an inert inventory box
        // behind a separate door. Accept that exact no-on_use final row.
        lua_settop(l,userdata);if(!p->after_locks)return 0;
        lua_getfenv(l,userdata);const int own=lua_gettop(l);
        if(!lua_istable(l,own)||!box::bool_field(l,own,"initialized",true)||
           !box::absent(l,own,"box_items")||!box::absent(l,own,"particle")||
           !cs::raw_member(l,own,"st")||!cs::plain(l,lua_gettop(l)))return 0;
        const int storage=lua_gettop(l);
        if(!cs::module(l,"db")||!cs::raw_member(l,lua_gettop(l),"storage")||!cs::plain(l,lua_gettop(l)))return 0;
        lua_pushinteger(l,p->obj->ID());lua_rawget(l,-2);
        if(!lua_rawequal(l,-1,storage)||!box::string_field(l,storage,"active_section","ph_idle@open")||
           !box::string_field(l,storage,"active_scheme","ph_idle")||!box::absent(l,storage,"overrides")||
           !cs::raw_member(l,storage,"ini")||lua_type(l,-1)!=LUA_TUSERDATA||lua_objlen(l,-1)!=sizeof(luabind::detail::object_rep))return 0;
        const auto* rep=luabind::detail::get_instance(l,lua_gettop(l));
        auto* cfg=rep?static_cast<CScriptIniFile*>(rep->get_instance(luabind::detail::registered_class<CScriptIniFile>::id).first):nullptr;
        if(!cfg||!cfg->section_exist("ph_idle@open")||cfg->line_count("ph_idle@open")!=3||
           !cfg->line_exist("ph_idle@open","nonscript_usable")||!cfg->r_bool("ph_idle@open","nonscript_usable")||
           !cfg->line_exist("ph_idle@open","tips")||!cfg->r_string("ph_idle@open","tips")||
           std::strcmp(cfg->r_string("ph_idle@open","tips"),"zat_b12_conteiner_open")||
           !cfg->line_exist("ph_idle@open","on_info")||cfg->line_exist("ph_idle@open","on_use"))return 0;
        p->ok=true;return 0;
    },&p);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);return !result&&p.ok;
}
std::optional<std::vector<BoxChild>> child_roster(CInventoryBox& box,const CSE_ALifeInventoryBox& entity){
    if(box.m_items.size()>128||entity.children.size()!=box.m_items.size())return {};
    std::vector<BoxChild> rows;std::set<u16> ids;
    const auto& sim=ai().alife();
    for(const auto id:box.m_items){
        auto* item=smart_cast<CInventoryItem*>(Level().Objects.net_Find(id));
        auto* server=dynamic_cast<CSE_ALifeItem*>(Level().Server->ID_to_entity(id));
        if(!ids.insert(id).second||!id||id==UINT16_MAX||!item||!server||server!=sim.objects().object(id,true)||
           server->ID!=id||server->ID_Parent!=box.ID()||!server->attached()||server->owner!=entity.owner||
           !server->m_bOnline||!server->m_bALifeControl||server->m_alife_simulator!=&sim||!server->children.empty()||
           item->object().ID()!=id||item->object().H_Parent()!=&box||item->m_pInventory||
           !item->object().getReady()||item->object().getDestroy()||item->object().object_removed()||
           std::count(entity.children.begin(),entity.children.end(),id)!=1)return {};
        rows.push_back({Level().Objects.net_Find(id),server,id,item->object().spawn_time()});
    }
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    return rows;
}
std::optional<Source> box_aimed(CInventoryBox& box,CSE_ALifeCreatureActor& host,const geom::Eye& eye){
    namespace trace=stock_story_life_condition::contact_trace;
    const auto* task=gas_task();if(!task||!Level().name().c_str()||std::strcmp(Level().name().c_str(),"zaton")||!geom::in_range(eye,box.Position())||
       !ground_native::host_ruck_write_available()||typeid(box)!=typeid(CInventoryBox)||!box.Local()||!box.is_spawned()||
       !box.getReady()||box.getDestroy()||box.object_removed()||!box.getVisible()||!box.getEnabled()||!box.Visual()||
       box.H_Parent()||box.in_use()||box.closed()||!box.can_take()||!box.nonscript_usable()||!box.ID()||box.ID()==UINT16_MAX||
       ground_native::managed_box_locked(&box)||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return {};
    const auto cls=box.GetClassId();
#ifdef OXRMP_SCRIPT_PAIR_WITNESS_PRESENT
    if(cls!=xray::make_clsid("S_INVBOX")||!g_object_factory||
       !g_object_factory->OXRMP_MatchesScriptPair(cls,"CInventoryBox","se_item.se_invbox","inventory_box_s"))return {};
#else
    return {};
#endif
    const auto& sim=ai().alife();auto* entity=dynamic_cast<CSE_ALifeInventoryBox*>(Level().Server->ID_to_entity(box.ID()));
    if(!entity||typeid(*entity)==typeid(CSE_ALifeInventoryBox)||
       !campaign_native::host_world_row(entity,host.owner,sim.objects().object(box.ID(),true),ai().game_graph(),
           box.ID(),box.cNameSect().c_str(),box.story_id(),Level().name().c_str())||
       entity->m_tClassID!=cls||entity->m_alife_simulator!=&sim||!entity->m_bALifeControl||!entity->m_bOnline||
       !entity->m_can_take||entity->m_closed||sim.graph().level().object(box.ID(),true)!=entity||
       Level().Objects.net_Find(box.ID())!=&box)return {};
    const auto& inv=g_actor->inventory();
    if(inv.GetOwner()!=static_cast<CInventoryOwner*>(g_actor)||inv.m_all.size()>1024||!ground_native::exact_stock_ruck_places(inv))return {};
    auto current=child_roster(box,*entity);if(!current||current->empty())return {};
    auto* vm=GEnv.ScriptEngine->lua();const BoxRule* chosen=nullptr;CPda* item=nullptr;
    CSE_ALifeItemPDA* server=nullptr;
    for(const auto& rule:box_rules){
        if(!rule_stage(rule)||trace::observe_registered_pair(vm,rule.alias,box.ID(),true)!=trace::Pair::matched)continue;
        CPda* candidate=nullptr;CSE_ALifeItemPDA* row=nullptr;
        for(const auto& child:*current){
            auto* obj=smart_cast<CPda*>(Level().Objects.net_Find(child.id));
            if(!obj||!obj->cNameSect().c_str()||std::strcmp(obj->cNameSect().c_str(),rule.section))continue;
            if(candidate)return {};candidate=obj;row=dynamic_cast<CSE_ALifeItemPDA*>(Level().Server->ID_to_entity(child.id));
        }
        if(!candidate)continue;
        bool carried=false;for(const auto* local:inv.m_all){
            if(!local||local->object().ID()==candidate->ID()||!local->object().cNameSect().c_str())return {};
            if(!std::strcmp(local->object().cNameSect().c_str(),rule.section))carried=true;
        }
        if(carried)continue; // the original may contain two copies of documents_2
        chosen=&rule;item=candidate;server=row;break; // each press transfers one exact existing child
    }
    if(!chosen||!item||!server||!pinned_box_sources()||!original_quest_box(box,*entity,chosen->stage==3)||
       !g_actor->OXRMP_StockQuestBoxTakeCallback())return {};
    const auto id=item->ID();const auto* section=chosen->section;
    if(typeid(*item)!=typeid(CPda)||((typeid(*server)==typeid(CSE_ALifeItemPDA))!=(chosen->cls==CLSID_DEVICE_PDA))||
       item->GetClassId()!=chosen->cls||server->m_tClassID!=chosen->cls||!server->s_name.c_str()||std::strcmp(server->s_name.c_str(),section)||
       !pSettings->section_exist(section)||!pSettings->line_exist(section,"class")||pSettings->r_clsid(section,"class")!=chosen->cls||
       !pSettings->line_exist(section,"quest_item")||pSettings->r_bool(section,"quest_item")!=chosen->flagged||
       bool(item->IsQuestItem())!=chosen->flagged||!pSettings->line_exist(section,"can_trade")||pSettings->r_bool(section,"can_trade")||
       item->CanTrade()||!item->CanTake()||item->is_helper_item()||item->GetDropManual()||item->CanPlayScriptFunction()||
       !item->IsOff()||!item->Local()||!item->is_spawned()||item->getVisible()||item->getEnabled()||!item->Visual()||
       server->m_original_owner!=item->GetOriginalOwnerID()||server->m_story_id!=item->story_id()||
       !passive_ini(item->spawn_ini())||!passive_ini(server->m_ini_file)||
       sim.graph().level().object(id,true)||!inv.CanTakeItem(item)||!item->OXRMP_StockQuestPickupUseCallback()||
       !original_passive_pda(*item,*server))return {};
    if(chosen->stage==3&&trace::observe_registered_pair(vm,section,id,true)!=trace::Pair::matched)return {};
#ifdef OXRMP_SCRIPT_PAIR_WITNESS_PRESENT
    if(chosen->cls==xray::make_clsid("S_PDA   ")&&!g_object_factory->OXRMP_MatchesScriptPair(chosen->cls,"CPda","se_item.se_pda","obj_pda_s"))return {};
#endif
    // Require exactly one original source parent and no alias ownership,
    // not merely a local inventory view. No duplicate or quest copy is created.
    unsigned parents=0;const auto& rows=sim.objects().objects();if(rows.size()>UINT16_MAX)return {};
    for(const auto& row:rows){const auto* other=row.second;if(!other||other->ID!=row.first)return {};
        const auto n=std::count(other->children.begin(),other->children.end(),id);
        if(n&&(n!=1||other!=entity||++parents!=1))return {};
    }
    if(parents!=1)return {};
    current->erase(std::remove_if(current->begin(),current->end(),[&](const auto& child){return child.id==id;}),current->end());
    return Source{static_cast<CGameObject*>(g_actor),static_cast<CGameObject*>(item),&host,server,task,nullptr,id,item->spawn_time(),section,
        task->m_ID.c_str(),task->m_ReceiveTime,chosen->flagged,BoxSource{static_cast<CGameObject*>(&box),entity,box.ID(),box.spawn_time(),std::move(*current)}};
}

// Opening a vanilla human corpse is not just inventory UI: it also
// transfers and clears any original known-info rows. This shared item-only
// path must never bypass that effect. Consult the existing owner registry,
// without initializing a wrapper, clearing a row or transferring a flag.
bool corpse_info_empty(CAI_Stalker& npc){
    const auto& registry=ai().alife().registry(static_cast<CInfoPortionRegistry*>(nullptr));
    const auto& rows=registry.objects();const auto it=rows.find(npc.ID());
    const auto* canonical=it==rows.end()?nullptr:&it->second;
    if(canonical&&!canonical->empty())return false;
    return npc.m_known_info_registry&&npc.m_known_info_registry->registry().objects_ptr()==canonical;
}
const CGameTask* exact_active_root(const char* id){
    auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
    const auto* rows=stock_quest::owner_rows(registry);
    if(!rows||rows->size()>journal_rows_max||rows!=Level().GameTaskManager().OXRMP_TaskRows())return nullptr;
    const CGameTask* result=nullptr;std::set<const CGameTask*> seen;
    for(const auto& row:*rows){
        if(!row.game_task||row.task_id!=row.game_task->m_ID||!seen.insert(row.game_task).second)return nullptr;
        if(row.task_id.c_str()&&!std::strcmp(row.task_id.c_str(),id)&&row.game_task->GetTaskState()==eTaskStateInProgress){
            if(result)return nullptr;result=row.game_task;
        }
    }
    return result;
}
struct CorpseRule {
    const char* level;const char* alias;const char* section;const char* task;const char* script;
    original_surge_task::cop::Pin pin;
    const char* acquired;const char* stage;const char* excluded;const char* ended;unsigned task_pin;
};
constexpr CorpseRule corpse_rules[]{
    {"zaton","zat_b22_stalker_medic","zat_b22_medic_pda","zat_b38_disappearance_stalkers",R"(scripts\zaton\zat_b22_stalker_medic.ltx)",
        {3326,{{0x88,0x49,0xea,0x4f,0x79,0x03,0xf5,0x4e,0xb3,0x05,0x8d,0xf4,0x25,0x83,0xe3,0xc7,0x5e,0x65,0x1b,0xa8}},UINT64_C(0x79eb93c66fd49d3f)},
        "zat_b22_stalker_medic_death","zat_b22_find_proof","zat_b22_actor_has_proof","zat_b22_barmen_gave_reward",6},
    {"jupiter","jup_b47_merc_01","jup_b47_merc_pda","jup_b47_jupiter_products",R"(scripts\jupiter\jup_b47_merc.ltx)",
        {7233,{{0xb2,0xb8,0x93,0x35,0x05,0xc1,0xfd,0xf0,0x38,0x53,0x45,0x00,0x07,0x19,0xd4,0x85,0xca,0x70,0x68,0x40}},UINT64_C(0x1a39ac107adf4c5f)},
        "jup_b47_merc_pda_spawned","jup_b47_jupiter_products_start","jup_b47_products_info_complite","jup_b47_products_info_complite",7}
};
bool pinned_quest_item_sources(){
    namespace cop=original_surge_task::cop;
    constexpr cop::NamedPin files[]{
        {R"(misc\quest_items.ltx)",{29903,{{0xdb,0x17,0x47,0x33,0xe7,0x28,0x24,0xc3,0x13,0x56,0xa0,0x2f,0xc1,0xb7,0xab,0x36,0xac,0xd0,0x4d,0x48}},UINT64_C(0xbce1fd27ec8fca7d)}},
        {R"(misc\items.ltx)",{19529,{{0xce,0x27,0x13,0xf0,0xbe,0xa1,0x44,0xc0,0xa0,0xc8,0xc9,0x8d,0xd1,0x0c,0x9f,0xf8,0x40,0xa2,0xfd,0x9a}},UINT64_C(0x9528362da0fd8854)}}
    };
    if(!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
    for(const auto& file:files)if(!original_surge_task::cop_resource("$game_config$",file.name,file.pin))return false;
    return true;
}
// The six original X8 documents have no individual task marker. Each
// is consumed by a distinct stock sr_idle actor_has_item row; a seventh
// stock state machine increments visible progress and unlocks the final room.
// Admit only the original world object, while its own restrictor is still
// waiting for it and the preceding document count is fully settled.
struct X8Rule{const char* item;const char* waiting;const char* file;original_surge_task::cop::Pin pin;};
constexpr X8Rule x8_rules[]{
    {"pri_a19_american_experiment_info","sr_idle@wait",R"(scripts\labx8\lx8_scentific_room.ltx)",{426,{{0xaa,0xcf,0x5c,0xd2,0x47,0xaf,0xdc,0xa5,0x82,0x57,0xb1,0x18,0x14,0xaf,0xca,0x69,0x81,0x54,0x99,0xac}},UINT64_C(0x1ddcfc1be58eb30d)}},
    {"pri_a19_lab_x10_info","sr_idle@start",R"(scripts\labx8\lx8_sr_lab_x10.ltx)",{182,{{0xd2,0x69,0x78,0xa9,0x4b,0xcd,0x2a,0x45,0x64,0x52,0x81,0xd1,0x3b,0x98,0x62,0xac,0xf3,0x7d,0x57,0x13}},UINT64_C(0xe3b42a8f2186bbe6)}},
    {"pri_a19_lab_x7_info","sr_idle@start",R"(scripts\labx8\lx8_sr_pressure_room_x7.ltx)",{180,{{0xe8,0x79,0x78,0xc7,0x7c,0xd5,0xb6,0x2b,0x45,0xaa,0x8b,0x38,0x46,0x61,0x89,0x61,0x21,0x90,0x24,0x5b}},UINT64_C(0x29a93147be284570)}},
    {"pri_a19_lab_x18_info","sr_idle@start",R"(scripts\labx8\lx8_sr_service_floor_x18.ltx)",{182,{{0x52,0xb5,0x31,0x6a,0x49,0xd1,0xc8,0xd1,0xf6,0x0e,0x2b,0x6d,0x41,0x01,0x9e,0x28,0xc9,0x7d,0x29,0x8f}},UINT64_C(0x438bf0e2f8219476)}},
    {"lx8_service_instruction","sr_idle@start",R"(scripts\labx8\lx8_sr_service_instruction.ltx)",{163,{{0x51,0x68,0x6c,0x4b,0x5d,0x10,0xa3,0x1d,0x87,0x61,0x2e,0xdf,0xd4,0x16,0x74,0x83,0x2e,0x84,0x9a,0xc9}},UINT64_C(0x0941547620ad26a0)}},
    {"pri_a19_lab_x16_info","sr_idle@start",R"(scripts\labx8\lx8_sr_staff_room_x16.ltx)",{182,{{0x55,0x13,0xf4,0x36,0x12,0xad,0x1a,0xa1,0x3b,0x86,0xdc,0xc6,0xea,0xa2,0x30,0x51,0xf0,0x0e,0xe5,0x75}},UINT64_C(0x19dbdc55af836326)}}
};
constexpr original_surge_task::cop::NamedPin x8_counter{R"(scripts\labx8\lx8_sr_counter.ltx)",{882,{{0x6d,0x7c,0x24,0xf6,0x7c,0x9f,0x7e,0x2f,0x64,0x77,0xfc,0x2c,0x75,0x96,0x9a,0x7b,0x91,0x6f,0x09,0xf3}},UINT64_C(0xb0085ba9fce47ebc)}};
constexpr const char* x8_counter_stages[]{"sr_idle@one","sr_idle@two","sr_idle@three","sr_idle@four","sr_idle@five","sr_idle@six","sr_idle@controller"};
const X8Rule* x8_rule(std::string_view item){for(const auto& row:x8_rules)if(item==row.item)return &row;return nullptr;}
bool pinned_x8_sources(){
    using original_surge_task::cop_resource;using managed_shelter_native::cop_cover_callback;
    // Do not enter the travel/checkpoint owner here: this read also runs
    // inside the active quest pickup, which intentionally fences writes.
    if(!pinned_quest_item_sources()||!managed_shelter_native::original_surge_host_ready()||party_rollback::recovery_required()||
       !cop_resource("$game_config$",x8_counter.name,x8_counter.pin)||
       !cop_resource("$game_scripts$","sr_idle.script",stock_story_zone::idle)||
       !cop_resource("$game_scripts$","xr_effects.script",original_surge_task::cop::Pin{92841,{{0xac,0x7e,0x43,0xd9,0xd2,0x90,0xe4,0xcd,0x3c,0x7a,0xf1,0x31,0xeb,0x66,0xb0,0xf8,0xf9,0xa9,0xaa,0x63}},UINT64_C(0x67fd981c414a29b0)}))return false;
    for(const auto& dep:stock_task_party::dependencies)if(!cop_resource(dep.alias,dep.path,dep.pin))return false;
    for(const auto& rule:x8_rules)if(!cop_resource("$game_config$",rule.file,rule.pin))return false;
    return cop_cover_callback("xr_conditions","actor_has_item","xr_conditions.script",517,520)&&
        cop_cover_callback("xr_conditions","counter_equal","xr_conditions.script",562,569)&&
        cop_cover_callback("xr_effects","inc_counter","xr_effects.script",780,789)&&
        cop_cover_callback("xr_logic","pstor_store","xr_logic.script",1256,1267)&&
        cop_cover_callback("xr_logic","pstor_retrieve","xr_logic.script",1269,1283)&&
        cop_cover_callback("xr_logic","pick_section_from_condlist","xr_logic.script",567,678);
}
struct X8Live{const X8Rule* selected{};unsigned amount{};bool after{};bool ok{};};
// Read the actual stock restrictor instances, not just filenames in the
// archive. Canonical native object, Lua wrapper, raw db rows and merged ini
// must all agree. No Lua predicate/action is ever called by this observer.
int x8_live_read(lua_State* vm){
    namespace z=stock_story_zone::detail;namespace orig=ground_native::cop_supply;
    try{
        auto* p=static_cast<X8Live*>(lua_touserdata(vm,1));if(!p||!p->selected||p->amount>6||!lua_checkstack(vm,180)||!orig::module(vm,"db"))return 0;
        const int db=lua_gettop(vm);if(!z::raw(vm,db,"actor")||!z::wrapper(vm,lua_gettop(vm),g_actor->OXRMP_ExistingLuaGameObject())||
           !z::raw(vm,db,"storage")||!orig::plain(vm,lua_gettop(vm)))return 0;
        const int storage=lua_gettop(vm);lua_rawgeti(vm,storage,0);const int actor=lua_gettop(vm);
        if(!orig::plain(vm,actor)||!z::raw(vm,actor,"object")||!z::wrapper(vm,lua_gettop(vm),g_actor->OXRMP_ExistingLuaGameObject())||
           !z::raw(vm,actor,"pstor")||!orig::plain(vm,lua_gettop(vm))||!z::raw(vm,lua_gettop(vm),"lx8_documents")||
           lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=p->amount)return 0;
        lua_settop(vm,storage);unsigned scanned=0,docs=0,counter=0;lua_pushnil(vm);
        while(lua_next(vm,storage)){
            const int row=lua_gettop(vm);if(++scanned>65535)return 0;
            if(!lua_istable(vm,row)){lua_pop(vm,1);continue;}
            if(!z::raw(vm,row,"ini_filename"))return 0;
            const bool doc=z::text(vm,-1,p->selected->file),count=z::text(vm,-1,x8_counter.name);lua_pop(vm,1);
            if(!doc&&!count){lua_pop(vm,1);continue;}
            if(!orig::plain(vm,row)||lua_type(vm,row-1)!=LUA_TNUMBER)return 0;
            const auto num=lua_tonumber(vm,row-1);if(!(num>0&&num<65535)||num!=unsigned(num))return 0;
            auto* zone=dynamic_cast<CSpaceRestrictor*>(Level().Objects.net_Find(u16(num)));
            const char* stage=doc?(p->after?"sr_idle@nil":p->selected->waiting):x8_counter_stages[p->amount];
            // After the sixth document the genuine controller can already
            // have died, and the original restrictor may have advanced again.
            if(count&&p->after&&p->amount==6&&z::field(vm,row,"active_section","sr_idle@nil"))stage="sr_idle@nil";
            if(!zone||!zone->cName().c_str()||!stock_task_party::detail::zone_current(*zone,{"","labx8",zone->cName().c_str()})||
               !z::raw(vm,row,"object")||!z::wrapper(vm,lua_gettop(vm),zone->OXRMP_ExistingLuaGameObject())||
               !z::field(vm,row,"active_scheme","sr_idle")||!z::field(vm,row,"active_section",stage)||!z::raw(vm,row,"sr_idle"))return 0;
            const int st=lua_gettop(vm);if(!z::field(vm,st,"scheme","sr_idle")||!z::field(vm,st,"section",stage)||!z::raw(vm,st,"npc")||
               !z::wrapper(vm,lua_gettop(vm),zone->OXRMP_ExistingLuaGameObject())||!z::raw(vm,st,"ini"))return 0;
            const int ini_at=lua_gettop(vm);using namespace luabind::detail;
            if(!z::same_field(vm,row,"ini",ini_at)||lua_type(vm,ini_at)!=LUA_TUSERDATA||lua_objlen(vm,ini_at)!=sizeof(object_rep))return 0;
            const auto* obj=get_instance(vm,ini_at);const auto* cls=obj?obj->crep():nullptr;
            if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"ini_file"))return 0;
            const CInifile* ini=static_cast<const CScriptIniFile*>(obj->get_instance(registered_class<CScriptIniFile>::id).first);
            string_path path{};if(!ini||!ini->fname()||!FS.update_path(path,"$game_config$",doc?p->selected->file:x8_counter.name,false)||
               z::path_key(path)!=z::path_key(ini->fname())||!ini->section_exist(stage))return 0;
            if(doc&&!p->after){
                // The selected source's only action is the exact original
                // item-presence gate and one increment, optionally one info.
                if(!ini->line_exist(stage,"on_info")||!z::raw(vm,st,"logic")||!z::plain(vm,lua_gettop(vm),1))return 0;
                lua_rawgeti(vm,-1,1);const int condition=lua_gettop(vm);
                if(!z::plain(vm,condition,2)||!z::field(vm,condition,"name","on_info")||!z::raw(vm,condition,"condlist")||!z::plain(vm,lua_gettop(vm),1))return 0;
                lua_rawgeti(vm,-1,1);const int action=lua_gettop(vm);
                if(!z::plain(vm,action,3)||!z::field(vm,action,"section","sr_idle@nil")||!z::raw(vm,action,"infop_check")||!z::plain(vm,lua_gettop(vm),1))return 0;
                lua_rawgeti(vm,-1,1);const int check=lua_gettop(vm);
                if(!z::plain(vm,check,3)||!z::field(vm,check,"func","actor_has_item")||!z::raw(vm,check,"expected")||!lua_isboolean(vm,-1)||!lua_toboolean(vm,-1)||
                   !z::raw(vm,check,"params")||!z::plain(vm,lua_gettop(vm),1))return 0;
                lua_rawgeti(vm,-1,1);if(!z::text(vm,-1,p->selected->item))return 0;
                std::vector<stock_task_shared_effect::source::Effect> effects;
                if(p->selected!=&x8_rules[4])effects.push_back({p->selected->item,{},true});
                effects.push_back({"inc_counter",{"lx8_documents"},false});
                if(!stock_task_shared_effect::exact_shape(vm,action,effects))return 0;
            }
            if(doc?++docs!=1:++counter!=1)return 0;lua_settop(vm,row-1);
        }
        p->ok=docs==1&&counter==1;
    }catch(...){}
    return 0;
}
std::optional<unsigned> x8_progress(const X8Rule& rule,bool after){
    if(!g_actor||!g_pGameLevel||!Level().name().c_str()||std::strcmp(Level().name().c_str(),"labx8")||
       !g_actor->g_Alive()||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!pinned_x8_sources())return {};
    unsigned flags=0,carried=0;bool gap=false,selected=false;
    for(unsigned n=1;n<=6;++n){const auto name="lx8_doc_"+std::to_string(n);const bool has=g_actor->HasInfo(name.c_str());if(has&&gap)return {};if(has)++flags;else gap=true;}
    for(const auto& document:x8_rules){
        unsigned count=0;for(const auto* local:g_actor->inventory().m_all)if(local&&local->object().cNameSect().c_str()&&!std::strcmp(local->object().cNameSect().c_str(),document.item))++count;
        if(count>1)return {};if(count)++carried;if(&rule==&document)selected=count!=0;
        // Every ordinary authored document has its own persistent info;
        // the service instruction only contributes to the shared counter.
        if(&document!=&x8_rules[4]&&bool(g_actor->HasInfo(document.item))!=(count!=0))return {};
    }
    if(carried!=flags||selected!=after||(!after&&flags>=6))return {};
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return {};
    struct Restore{lua_State* vm;int top;bool running;~Restore(){lua_settop(vm,top);lua_gc(vm,running?LUA_GCRESTART:LUA_GCSTOP,0);}} guard{vm,lua_gettop(vm),lua_gc(vm,LUA_GCISRUNNING,0)!=0};
    lua_gc(vm,LUA_GCSTOP,0);X8Live probe{&rule,flags,after};const auto rc=lua_cpcall(vm,x8_live_read,&probe);
    if(rc||!probe.ok)return {};return flags;
}
const CGameTask* x8_task(const X8Rule& rule,CPda& item,const CSE_ALifeItemPDA& entity){
    auto* task=exact_active_root("pri_a19_lab_x8_investigation");
    if(!task||task->GetTaskType()!=eTaskTypeStoryline||item.GetClassId()!=xray::make_clsid("S_PDA   ")||!item.IsQuestItem()||
       !entity.children.empty()||!pSettings->line_exist(rule.item,"script_binding")||std::strcmp(pSettings->r_string(rule.item,"script_binding"),"bind_physic_object.init"))return nullptr;
    unsigned copies=0;for(const auto& row:ai().alife().objects().objects()){
        const auto* e=row.second;if(!e||e->ID!=row.first)return nullptr;
        if(e->s_name.c_str()&&!std::strcmp(e->s_name.c_str(),rule.item)){if(e!=&entity||++copies!=1)return nullptr;}
    }
    return copies==1?task:nullptr;
}
const CGameTask* named_corpse_task(const CorpseRule& rule,CAI_Stalker& corpse){
    namespace trace=stock_story_life_condition::contact_trace;
    if(!Level().name().c_str()||std::strcmp(Level().name().c_str(),rule.level)||
       !g_actor->HasInfo(rule.acquired)||!g_actor->HasInfo(rule.stage)||g_actor->HasInfo(rule.excluded)||g_actor->HasInfo(rule.ended)||
       !GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||
       trace::observe_registered_pair(GEnv.ScriptEngine->lua(),rule.alias,corpse.ID(),true)!=trace::Pair::matched)return nullptr;
    const auto& task=stock_task_party::dependencies[rule.task_pin];
    if(!original_surge_task::cop_resource("$game_config$",rule.script,rule.pin)||
       !original_surge_task::cop_resource(task.alias,task.path,task.pin))return nullptr;
    return exact_active_root(rule.task);
}
std::optional<Source> corpse_aimed(CAI_Stalker& npc,CSE_ALifeCreatureActor& host,const geom::Eye& eye){
    namespace life=ground_native;
    auto* entity=life::corpse_ruck_anchor(npc,true);
    if(!entity||entity->owner!=host.owner||!life::corpse_ruck_write_available(npc,*entity)||
       !life::host_ruck_write_available()||life::managed_corpse_locked(static_cast<CInventoryOwner*>(&npc))||
       !geom::in_range(eye,npc.Position())||!corpse_info_empty(npc))return {};
    auto full=life::corpse_ruck_roster(npc,*entity,0,nullptr,true,true);if(!full||full->remaining.empty())return {};
    const auto& sim=ai().alife();auto& inv=g_actor->inventory();
    if(inv.GetOwner()!=static_cast<CInventoryOwner*>(g_actor)||inv.m_all.size()>1024||!life::exact_stock_ruck_places(inv))return {};
    // The target may be the dead NPC itself or the exact actual PDA held
    // by that corpse. A different marked point or mere nearby body isn't
    // evidence of a shared original target.
    const auto marked_corpse=task_target(npc.ID(),*entity);
    const auto& source_inv=npc.inventory();
    for(const auto& child:full->remaining){
        auto* item=smart_cast<CPda*>(Level().Objects.net_Find(child.id));if(!item||typeid(*item)!=typeid(CPda))continue;
        const auto id=item->ID();const auto* section=item->cNameSect().c_str();const auto cls=item->GetClassId();
        if(!section||!*section||std::strlen(section)>127||
           (cls!=CLSID_DEVICE_PDA&&cls!=xray::make_clsid("S_PDA   "))||
           !item->IsQuestItem()||item->CanTrade()||!item->CanTake()||item->GetDropManual()||item->is_helper_item()||
           item->CanPlayScriptFunction()||!item->IsOff()||!item->Local()||!item->is_spawned()||!item->getReady()||
           item->getDestroy()||item->object_removed()||item->getVisible()||item->getEnabled()||!item->Visual()||
           item->H_Parent()!=&npc||item->m_pInventory!=&source_inv||item->CurrPlace()!=eItemPlaceRuck||
           std::count(source_inv.m_ruck.begin(),source_inv.m_ruck.end(),item)!=1||npc.attached(item))continue;
        if(!pSettings->section_exist(section)||!pSettings->line_exist(section,"quest_item")||!pSettings->r_bool(section,"quest_item")||
           !pSettings->line_exist(section,"can_trade")||pSettings->r_bool(section,"can_trade")||
           !pSettings->line_exist(section,"class")||pSettings->r_clsid(section,"class")!=cls)continue;
#ifdef OXRMP_SCRIPT_PAIR_WITNESS_PRESENT
        if(cls==xray::make_clsid("S_PDA   ")&&(!g_object_factory||
           !g_object_factory->OXRMP_MatchesScriptPair(cls,"CPda","se_item.se_pda","obj_pda_s")))continue;
#else
        if(cls==xray::make_clsid("S_PDA   "))continue;
#endif
        auto* server=dynamic_cast<CSE_ALifeItemPDA*>(Level().Server->ID_to_entity(id));
        if(!server||server!=child.entity||server->owner!=host.owner||server->ID_Parent!=npc.ID()||!server->attached()||
           ((typeid(*server)==typeid(CSE_ALifeItemPDA))!=(cls==CLSID_DEVICE_PDA))||server->m_tClassID!=cls||
           !server->s_name.c_str()||std::strcmp(server->s_name.c_str(),section)||!server->children.empty()||
           server->m_alife_simulator!=&sim||server->m_story_id!=item->story_id()||server->m_original_owner!=item->GetOriginalOwnerID()||
           !passive_ini(item->spawn_ini())||!passive_ini(server->m_ini_file)||sim.graph().level().object(id,true))continue;
        const auto marked_item=task_target(id,*server);
        if(marked_item&&marked_corpse&&marked_item->first!=marked_corpse->first)return {};
        const auto selected=marked_item?marked_item:marked_corpse;
        const CGameTask* task=selected?selected->first:nullptr;const CMapLocation* marker=selected?selected->second:nullptr;
        // A small number of original NPC inventories are scripted
        // explicitly, and the task target changes independently of the
        // item transfer. Their original source and stage must agree even
        // if a marker happens to point at that NPC.
        const CorpseRule* named=nullptr;
        for(const auto& rule:corpse_rules)if(!std::strcmp(rule.section,section)){named=&rule;break;}
        if(named){
            auto* exact=named_corpse_task(*named,npc);if(!exact||(task&&task!=exact))continue;
            task=exact;
        }
        if(!task||!task->m_ID.c_str()||!pinned_quest_item_sources()||
           !item->OXRMP_StockQuestPickupUseCallback()||!original_passive_pda(*item,*server))continue;
        bool carried=false;for(const auto* local:inv.m_all){
            if(!local||local->object().ID()==id||!local->object().cNameSect().c_str())return {};
            if(!std::strcmp(local->object().cNameSect().c_str(),section))carried=true;
        }
        if(carried||!inv.CanTakeItem(item))continue;
        const auto source=life::corpse_ruck_roster(npc,*entity,id,static_cast<CGameObject*>(item),false,true);
        if(!source)return {};
        auto expected=*full;const auto removed=std::find_if(expected.remaining.begin(),expected.remaining.end(),[&](const auto& row){return row.id==id;});
        if(removed==expected.remaining.end())return {};expected.remaining.erase(removed);
        if(!managed_supply::world_pickup::same_host_ruck(expected,*source))return {};
        return Source{static_cast<CGameObject*>(g_actor),static_cast<CGameObject*>(item),&host,server,task,marker,id,item->spawn_time(),section,
            task->m_ID.c_str(),task->m_ReceiveTime,true,std::nullopt,*source};
    }
    return {};
}
std::optional<Source> aimed(CActor& guest){
    auto* host=ground_native::host_ruck_anchor();
    if(!host||!g_actor||&guest==g_actor||!guest.g_Alive()||!g_actor->g_Alive()||g_actor->IsTalking()||g_actor->IsTrading()||
       !native::is_host()||!native::shared_campaign()||!psNET_direct_connect||!OnServer()||Device.Paused()||g_bRendering||Device.dwPrecacheFrame)return {};
    auto* support=guest.character_physics_support();auto* mv=support?support->movement():nullptr;
    if(!guest.cam_FirstEye()||guest.cam_FirstEye()!=guest.cam_Active()||!mv||mv->BoxID()>=3||!pSettings||!pSettings->line_exist("actor","camera_height_factor"))return {};
    Fvector extent;mv->Box().getsize(extent);const auto* raw=pSettings->r_string("actor","camera_height_factor");
    const auto height=raw?guest_actor::view_contract::height_config(raw,extent.y,cammera_into_collision_shift):std::nullopt;
    if(!height||pSettings->r_float("actor","camera_height_factor")!=height->factor)return {};
    geom::Eye eye;eye.foot=eye.origin=guest.Position();eye.origin.y+=height->height;eye.direction=guest.cam_FirstEye()->Direction();
    const float len=eye.direction.magnitude();if(!std::isfinite(len)||len<.01f)return {};eye.direction.mul(1.f/len);
    collide::rq_result direct{};
    if(!Level().ObjectSpace.RayPick(eye.origin,eye.direction,3.f,collide::rqtBoth,direct,&guest)||!direct.O||
       !std::isfinite(direct.range)||direct.range<0.f||direct.range>3.f)return {};
    if(auto* box=smart_cast<CInventoryBox*>(direct.O))return box_aimed(*box,*host,eye);
    if(auto* corpse=smart_cast<CAI_Stalker*>(direct.O))return corpse_aimed(*corpse,*host,eye);
    auto* obj=smart_cast<CPda*>(direct.O);
    if(!obj||typeid(*obj)!=typeid(CPda)||!geom::in_range(eye,obj->Position())||!obj->CanTake()||
       obj->is_helper_item()||obj->GetDropManual()||obj->CanPlayScriptFunction()||!obj->IsOff()||
       !obj->Local()||!obj->is_spawned()||!obj->getReady()||obj->getDestroy()||obj->object_removed()||!obj->getVisible()||
       !obj->getEnabled()||!obj->Visual()||obj->H_Parent()||obj->m_pInventory||
       Level().m_feel_deny.is_object_denied(obj))return {};
    const auto id=obj->ID();const auto* section=obj->cNameSect().c_str();
    if(!section||!*section||std::strlen(section)>127||!id||id==UINT16_MAX||!pSettings->section_exist(section)||
       !pSettings->line_exist(section,"quest_item")||bool(obj->IsQuestItem())!=pSettings->r_bool(section,"quest_item")||
       (!obj->IsQuestItem()&&std::strcmp(section,"zat_b33_safe_container"))||
       !pSettings->line_exist(section,"can_trade")||pSettings->r_bool(section,"can_trade")||
       !pSettings->line_exist(section,"class")||pSettings->r_clsid(section,"class")!=obj->GetClassId())return {};
    const auto cls=obj->GetClassId();
    if(cls!=CLSID_DEVICE_PDA&&cls!=xray::make_clsid("S_PDA   "))return {};
    if(cls!=CLSID_DEVICE_PDA){
#ifdef OXRMP_SCRIPT_PAIR_WITNESS_PRESENT
        if(!g_object_factory||!g_object_factory->OXRMP_MatchesScriptPair(cls,"CPda","se_item.se_pda","obj_pda_s"))return {};
#else
        return {};
#endif
    }
    if(pSettings->line_exist(section,"script_binding")&&std::strcmp(pSettings->r_string(section,"script_binding"),"bind_physic_object.init"))return {};
    // Unlike ordinary loot, the task may mark a genuine native
    // story-ID entity. Check the same stock-world proof against its real ID.
    auto* entity=dynamic_cast<CSE_ALifeItemPDA*>(Level().Server->ID_to_entity(id));
    auto& sim=ai().alife();auto& objects=Level().Objects;
    if(objects.net_Find(id)!=obj||objects.o_count()>8192)return {};
    unsigned local_seen=0;
    for(u32 n=0;n<objects.o_count();++n){const auto* row=objects.o_get_by_iterator(n);if(!row)return {};
        if(row->ID()==id&&(row!=obj||++local_seen!=1))return {};}
    if(local_seen!=1||!campaign_native::host_world_row(entity,host->owner,sim.objects().object(id,true),ai().game_graph(),
        id,section,obj->story_id(),Level().name().c_str()))return {};
    if(!entity||((typeid(*entity)==typeid(CSE_ALifeItemPDA))!=(cls==CLSID_DEVICE_PDA))||entity->m_tClassID!=cls||entity->owner!=host->owner||entity->ID_Parent!=UINT16_MAX||entity->attached()||
       !entity->m_bALifeControl||!entity->m_bOnline||entity->m_alife_simulator!=&ai().alife()||
       !entity->s_name.c_str()||std::strcmp(entity->s_name.c_str(),section)||!entity->children.empty()||
       entity->m_original_owner!=obj->GetOriginalOwnerID()||!passive_ini(obj->spawn_ini())||!passive_ini(entity->m_ini_file)||
       ai().alife().graph().level().object(id,true)!=entity)return {};
    auto& inv=g_actor->inventory();
    if(!g_actor->getReady()||g_actor->getDestroy()||inv.GetOwner()!=static_cast<CInventoryOwner*>(g_actor)||
       inv.m_all.size()>1024||!ground_native::exact_stock_ruck_places(inv))return {};
    // Vanilla CanTakeItem VERIFYs duplicate IDs. Reject a stale actor row
    // before dereferencing inventory via either of the stock lookup paths.
    for(const auto* row:inv.m_all)if(!row||row->object().ID()==id)return {};
    if(inv.GetItemFromInventory(section)||!inv.CanTakeItem(obj))return {};
    auto task=task_target(id,*entity);std::optional<unsigned> x8_count;
    if(const auto* document=x8_rule(section)){
        const auto* root=x8_task(*document,*obj,*entity);if(!root||(task&&task->first!=root))return {};
        x8_count=x8_progress(*document,false);if(!x8_count)return {};
        task=std::make_pair(root,task?task->second:nullptr);
    }
    if(!task||!task->first->m_ID.c_str()||(!obj->IsQuestItem()&&!package_lineage(*obj,*task->first))||
       !obj->OXRMP_StockQuestPickupUseCallback()||!original_passive_pda(*obj,*entity))return {};
    // The full canonical registry must agree that this is a single
    // unparented object. A local alias, missing server row or stale task
    // reference never causes a new grant.
    const auto& rows=ai().alife().objects().objects();if(rows.size()>UINT16_MAX)return {};
    for(const auto& row:rows){const auto* other=row.second;if(!other||other->ID!=row.first||
        std::find(other->children.begin(),other->children.end(),id)!=other->children.end())return {};}
    return Source{static_cast<CGameObject*>(g_actor),static_cast<CGameObject*>(obj),host,entity,task->first,task->second,id,obj->spawn_time(),section,task->first->m_ID.c_str(),task->first->m_ReceiveTime,bool(obj->IsQuestItem()),std::nullopt,std::nullopt,x8_count};
}
}
bool checkpoint_blocked()noexcept{
    auto& p=active();if(!p)return false;
    const auto load=managed_scripted_emission::native_load_serial();
    if(load&&load>p->load){p.reset();return false;}
    return true; // even disconnected/unobserved delivery needs original recovery
}
std::optional<Offer> offer(CActor& guest)noexcept{
    try{return checkpoint_blocked()?std::nullopt:aimed(guest);}catch(...){return {};}
}

// Reborrow box identity even after a delayed remove. Do not retain native
// pointers across the stock event queue or across a load/level replacement.
CInventoryBox* pending_box(const Pending& p,CSE_ALifeInventoryBox*& entity){
    if(!p.source.box||!same_scene(p))return nullptr;
    const auto& expected=*p.source.box;
    auto* box=smart_cast<CInventoryBox*>(Level().Objects.net_Find(expected.id));
    entity=dynamic_cast<CSE_ALifeInventoryBox*>(Level().Server->ID_to_entity(expected.id));
    if(!box||!entity||static_cast<CGameObject*>(box)!=expected.object||entity!=expected.entity||
       box->spawn_time()!=expected.spawn||entity!=ai().alife().objects().object(expected.id,true)||
       entity->ID!=expected.id||box->getDestroy()||box->object_removed()||!box->getReady()||
       box->closed()||!box->can_take()||!box->in_use()||entity->m_closed||!entity->m_can_take||
       box->H_Parent()||entity->ID_Parent!=UINT16_MAX)return nullptr;
    return box;
}
bool box_locked(const CInventoryBox* box)noexcept{
    try{const auto& p=active();return box&&p&&p->source.box&&same_scene(*p)&&
        static_cast<const CGameObject*>(box)==p->source.box->object&&box->ID()==p->source.box->id&&box->spawn_time()==p->source.box->spawn;}
    catch(...){return false;}
}
void box_taken(CInventoryBox& box,CGameObject* item)noexcept{
    auto& p=active();if(!p||!p->source.box||p->source.box->object!=static_cast<CGameObject*>(&box))return;
    try{
        CSE_ALifeInventoryBox* entity=nullptr;
        if(p->failed||pending_box(*p,entity)!=&box||!item||p->source.item!=item||item->ID()!=p->source.id||
           item->spawn_time()!=p->source.spawn||item->H_Parent()||
           std::count(box.m_items.begin(),box.m_items.end(),p->source.id)||p->box_callback){
            p->failed=true;return;
        }
        // Only InventoryBox::OnEvent, AFTER the exact original
        // take_item_from_box callback returned, may set this receipt.
        p->box_callback=true;
    }catch(...){p->failed=true;}
}

CAI_Stalker* pending_corpse(const Pending& p,CSE_ALifeHumanStalker*& entity){
    if(!p.source.corpse||!same_scene(p))return nullptr;
    const auto& expected=*p.source.corpse;
    auto* npc=smart_cast<CAI_Stalker*>(Level().Objects.net_Find(expected.parent));
    entity=npc?ground_native::corpse_ruck_anchor(*npc,true):nullptr;
    if(!npc||!entity||static_cast<CGameObject*>(npc)!=expected.object||entity!=expected.entity||
       npc->spawn_time()!=expected.spawned||!ground_native::corpse_stock_search_ready(*npc,*entity)||
       entity->m_tGraphID!=expected.graph||!corpse_info_empty(*npc))return nullptr;
    return npc;
}
bool corpse_locked(const CAI_Stalker* npc)noexcept{
    try{const auto& p=active();return npc&&p&&p->source.corpse&&same_scene(*p)&&
        static_cast<const CGameObject*>(npc)==p->source.corpse->object&&npc->ID()==p->source.corpse->parent&&
        npc->spawn_time()==p->source.corpse->spawned;}
    catch(...){return false;}
}
void corpse_parent_changing(CGameObject& obj,IGameObject* target,bool suppress_shell)noexcept{
    auto& p=active();if(!p||!p->source.corpse||obj.ID()!=p->source.id)return;
    try{
        CSE_ALifeHumanStalker* entity=nullptr;auto* npc=pending_corpse(*p,entity);
        auto* item=smart_cast<CInventoryItem*>(&obj);
        if(p->failed||!npc||!item||static_cast<CGameObject*>(&obj)!=p->source.item||obj.spawn_time()!=p->source.spawn||
           obj.getDestroy()||obj.object_removed()||item->m_pInventory||p->corpse_attached){p->failed=true;return;}
        if(!p->corpse_detached){
            // After original CInventory::DropItem removed the exact unit
            // and returned from original OnItemDrop, the native UI sell
            // detaches the existing object with suppressed physics shell.
            const auto& inv=npc->inventory();
            if(target||!suppress_shell||obj.H_Parent()!=npc||
               std::count(inv.m_all.begin(),inv.m_all.end(),item)||std::count(inv.m_ruck.begin(),inv.m_ruck.end(),item)){
                p->failed=true;return;
            }
            p->corpse_detached=true;return;
        }
        // Exactly the second original stock edge, never a new guest copy.
        if(!g_actor||target!=g_actor||static_cast<CGameObject*>(g_actor)!=p->source.actor||suppress_shell||obj.H_Parent()){
            p->failed=true;return;
        }
        p->corpse_attached=true;
    }catch(...){p->failed=true;}
}
bool begin(CActor& guest,const lifetime::Mark& role,const Offer& offered)noexcept{
    try{
        if(checkpoint_blocked()||!role.alive())return false;
        const auto source=aimed(guest);if(!source||!source->same(offered))return false;
        Pending p{*source,g_pGameLevel,Level().Server,&ai().alife().objects(),private_route_native::scene_serial(&Level()),
            managed_scripted_emission::native_load_serial(),native::connection_epoch(),role,Clock::now()+std::chrono::seconds(5),false};
        if(!same_scene(p))return false;
        active()=p; // latch before the real original ownership request
        if(source->box){
            auto* box=smart_cast<CInventoryBox*>(Level().Objects.net_Find(source->box->id));
            if(!box||static_cast<CGameObject*>(box)!=source->box->object||box->in_use()){active().reset();return false;}
            box->set_in_use(true); // original box callback must run, like the stock loot UI
            ::move_item_from_to(source->box->id,g_actor->ID(),source->id);
        }else if(source->corpse){
            CSE_ALifeHumanStalker* native=nullptr;
            if(!pending_corpse(*active(),native)){active().reset();return false;}
            ::move_item_from_to(source->corpse->parent,g_actor->ID(),source->id);
        }else ::Game().SendPickUpEvent(g_actor->ID(),source->id);
        return true;
    }catch(...){if(active()&&active()->role.same(role)){active()->failed=true;return true;}return false;}
}
bool owns(const lifetime::Mark& role)noexcept{return active()&&active()->role.same(role);}
void fault(const lifetime::Mark& role)noexcept{if(owns(role))active()->failed=true;}
void destroying(CGameObject& obj)noexcept{auto& p=active();if(p&&(p->source.item==&obj||p->source.actor==&obj||(p->source.box&&p->source.box->object==&obj)||(p->source.corpse&&p->source.corpse->object==&obj)))p->failed=true;}
Result observe(const lifetime::Mark& role)noexcept{
    auto& pending=active();if(!pending||!pending->role.same(role))return Result::fault;
    auto& p=*pending;const auto fail=[&]{p.failed=true;return Result::fault;};
    try{
        if(p.failed||!role.alive()||!same_scene(p)||Clock::now()>=p.deadline)return fail();
        auto* host=ground_native::host_ruck_anchor();
        auto* item=smart_cast<CPda*>(Level().Objects.net_Find(p.source.id));
        auto* entity=dynamic_cast<CSE_ALifeItemPDA*>(Level().Server->ID_to_entity(p.source.id));
        if(!host||host!=p.source.actor_entity||!g_actor||static_cast<CGameObject*>(g_actor)!=p.source.actor||
           !item||static_cast<CGameObject*>(item)!=p.source.item||item->spawn_time()!=p.source.spawn||!item->cNameSect().c_str()||
           p.source.section!=item->cNameSect().c_str()||item->getDestroy()||!entity||entity!=p.source.entity||
           entity!=ai().alife().objects().object(p.source.id,true)||entity->owner!=host->owner)return fail();
        // Stock reject/take packet may still be in the local event queue.
        // Never re-send it and never count CSE transfer alone as a receipt.
        CInventoryBox* box=nullptr;CSE_ALifeInventoryBox* box_entity=nullptr;
        if(p.source.box){
            box=pending_box(p,box_entity);
            if(!box||box_entity->owner!=host->owner)return fail();
            // The real original UI sends reject first, then take. Local
            // detach and server attach may arrive on different owner frames.
            if(entity->ID_Parent!=p.source.box->id&&entity->ID_Parent!=UINT16_MAX&&entity->ID_Parent!=g_actor->ID())return fail();
            if(item->H_Parent()&&item->H_Parent()!=box&&item->H_Parent()!=g_actor)return fail();
            if(entity->ID_Parent!=g_actor->ID()||item->H_Parent()!=g_actor)return Result::pending;
            if(!p.box_callback)return fail(); // never claim completion from CSE alone
            const auto remaining=child_roster(*box,*box_entity);
            if(!remaining||*remaining!=p.source.box->remaining)return fail();
        }
        if(p.source.corpse){
            CSE_ALifeHumanStalker* native=nullptr;auto* npc=pending_corpse(p,native);
            if(!npc||native->owner!=host->owner)return fail();
            if(entity->ID_Parent!=p.source.corpse->parent&&entity->ID_Parent!=UINT16_MAX&&entity->ID_Parent!=g_actor->ID())return fail();
            if(item->H_Parent()&&item->H_Parent()!=npc&&item->H_Parent()!=g_actor)return fail();
            if(entity->ID_Parent!=g_actor->ID()||item->H_Parent()!=g_actor)return Result::pending;
            if(!p.corpse_detached||!p.corpse_attached)return fail();
            const auto remaining=ground_native::corpse_ruck_roster(*npc,*native,p.source.id,p.source.item,true,true);
            if(!remaining||!managed_supply::world_pickup::same_host_ruck(*remaining,*p.source.corpse))return fail();
        }
        if(entity->ID_Parent==UINT16_MAX){
            if(item->H_Parent()||item->m_pInventory)return fail();return Result::pending;
        }
        if(entity->ID_Parent!=g_actor->ID()||!entity->attached())return fail();
        if(!item->H_Parent()&&!item->m_pInventory)return Result::pending;
        auto& inv=g_actor->inventory();
        if(item->H_Parent()!=g_actor||item->m_pInventory!=&inv||std::count(inv.m_all.begin(),inv.m_all.end(),item)!=1||
           inv.GetItemFromInventory(p.source.section.c_str())!=item||bool(item->IsQuestItem())!=p.source.quest_flag||!ground_native::exact_stock_ruck_places(inv))return fail();
        if(std::count_if(inv.m_all.begin(),inv.m_all.end(),[&](const auto* row){return row&&row->object().cNameSect().c_str()&&
              p.source.section==row->object().cNameSect().c_str();})!=1)return fail();
        unsigned parents=0;
        const auto& rows=ai().alife().objects().objects();if(rows.size()>UINT16_MAX)return fail();
        for(const auto& row:rows){const auto* e=row.second;if(!e||e->ID!=row.first)return fail();
            const auto count=std::count(e->children.begin(),e->children.end(),p.source.id);
            if(count&&(count!=1||e!=host||++parents!=1))return fail();}
        if(parents!=1)return fail();
        if(p.source.x8_count){
            const auto* document=x8_rule(p.source.section);
            const auto* root=document?x8_task(*document,*item,*entity):nullptr;
            if(!root||root!=p.source.task||root->m_ReceiveTime!=p.source.received)return fail();
            // Wait for the real original document rule + counter state and
            // ordered info progression before a second guest may take another
            // document or a checkpoint is allowed. No direct mutation.
            const auto progress=x8_progress(*document,true);
            if(!progress)return Result::pending;
            // The canonical actor may legitimately collect another note
            // after the selected original rule settles but before this owner
            // frame polls. An exact later prefix is not a failed receipt:
            // all carried originals, their flags, the actual counter and
            // the selected rule's own terminal state have been witnessed.
            if(*progress<=*p.source.x8_count)return fail();
        }
        // Canonical stock item is now in actor0; original on-item-take
        // callbacks and subsequent original dialogue predicates own progress.
        if(box){box->set_in_use(false);if(box->in_use())return fail();}
        pending.reset();return Result::delivered;
    }catch(...){return fail();}
}
}
#else
namespace oxrmp::stock_quest_pickup {
std::optional<Offer> offer(CActor&)noexcept{return {};}
bool begin(CActor&,const lifetime::Mark&,const Offer&)noexcept{return false;}
bool owns(const lifetime::Mark&)noexcept{return false;}
Result observe(const lifetime::Mark&)noexcept{return Result::fault;}
void fault(const lifetime::Mark&)noexcept{}
void destroying(CGameObject&)noexcept{}
bool box_locked(const CInventoryBox*)noexcept{return false;}
bool corpse_locked(const CAI_Stalker*)noexcept{return false;}
void corpse_parent_changing(CGameObject&,IGameObject*,bool)noexcept{}
void box_taken(CInventoryBox&,CGameObject*)noexcept{}
bool checkpoint_blocked()noexcept{return false;}
}
#endif
