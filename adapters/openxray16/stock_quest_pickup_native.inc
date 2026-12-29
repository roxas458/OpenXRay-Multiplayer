// Included once after the stock ground custody implementation. A signed
// guest request to take an original shared quest item changes actor0's
// original inventory, never creates a stand-in item or guest-private copy.
#include "stock_quest_pickup_native.hpp"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "PDA.h"
#include "game_cl_base.h"
#include "GameTask.h"
#include "GametaskManager.h"
#include "map_manager.h"
#include "map_location.h"
#include "stock_quest_witness.hpp"
#include "stock_story_life_native.hpp"
#include "stock_task_party_script.hpp"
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

namespace oxrmp::stock_quest_pickup {
namespace {
namespace geom=resident::reach_geometry;
using Clock=std::chrono::steady_clock;
using Source=Offer;
struct Pending {
    Source source;const void* level{};const void* server{};const void* registry{};
    std::uint64_t scene{},load{},epoch{};lifetime::Mark role;
    Clock::time_point deadline;bool failed{};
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
std::optional<std::pair<const CGameTask*,const CMapLocation*>> task_target(u16 id,const CSE_ALifeItemPDA& entity){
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
    const auto task=task_target(id,*entity);
    if(!task||!task->first->m_ID.c_str()||(!obj->IsQuestItem()&&!package_lineage(*obj,*task->first))||
       !obj->OXRMP_StockQuestPickupUseCallback()||!original_passive_pda(*obj,*entity))return {};
    // The full canonical registry must agree that this is a single
    // unparented object. A local alias, missing server row or stale task
    // reference never causes a new grant.
    const auto& rows=ai().alife().objects().objects();if(rows.size()>UINT16_MAX)return {};
    for(const auto& row:rows){const auto* other=row.second;if(!other||other->ID!=row.first||
        std::find(other->children.begin(),other->children.end(),id)!=other->children.end())return {};}
    return Source{static_cast<CGameObject*>(g_actor),static_cast<CGameObject*>(obj),host,entity,task->first,task->second,id,obj->spawn_time(),section,task->first->m_ID.c_str(),task->first->m_ReceiveTime,bool(obj->IsQuestItem())};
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
bool begin(CActor& guest,const lifetime::Mark& role,const Offer& offered)noexcept{
    try{
        if(checkpoint_blocked()||!role.alive())return false;
        const auto source=aimed(guest);if(!source||!source->same(offered))return false;
        Pending p{*source,g_pGameLevel,Level().Server,&ai().alife().objects(),private_route_native::scene_serial(&Level()),
            managed_scripted_emission::native_load_serial(),native::connection_epoch(),role,Clock::now()+std::chrono::seconds(5),false};
        if(!same_scene(p))return false;
        active()=p; // latch before the real original ownership request
        ::Game().SendPickUpEvent(g_actor->ID(),source->id);
        return true;
    }catch(...){if(active()&&active()->role.same(role)){active()->failed=true;return true;}return false;}
}
bool owns(const lifetime::Mark& role)noexcept{return active()&&active()->role.same(role);}
void fault(const lifetime::Mark& role)noexcept{if(owns(role))active()->failed=true;}
void destroying(CGameObject& obj)noexcept{auto& p=active();if(p&&(p->source.item==&obj||p->source.actor==&obj))p->failed=true;}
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
        // Canonical stock item is now in actor0; original on-item-take
        // callbacks and subsequent original dialogue predicates own progress.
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
bool checkpoint_blocked()noexcept{return false;}
}
#endif
