#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <utility>
#include <vector>
#include "managed_scripted_emission.hpp"
#include "cop_surge_presentation.hpp"
#include "managed_scripted_first_wave.hpp"
#include "managed_scripted_final_wave.hpp"
#include "original_surge_shelter_roster.hpp"
#include "managed_zone_geometry.hpp"
#include "original_surge_task_adapter.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "native_guest_host_runtime.hpp"
#include "original_surge_task_adapter_native.hpp"
#include "xrScriptEngine/script_engine.hpp"
#include <lua.hpp>
#include "environment_native.hpp"
#include "host_agent_source.hpp"
#include "stock_alife_info_binding_native.hpp"
#include "alife_registry_container.h"
#include "script_game_object.h"
#include "alife_registry_wrappers.h"
#include "checkpoint_hooks.hpp"
#include "private_route_hooks.hpp"
#include "xrEngine/xr_collide_form.h"
#include <typeinfo>
#endif
namespace oxrmp::managed_shelter_native {
namespace {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
// Verify the actual current Lua call stack, not merely a supplied effect
// label. The pinned source loader adds no Lua line break to its namespace
// preamble. Only the exact independently inserted repeat callback line and
// the enclosing original update call site can reach this provider.
bool exact_original_surge_callsite(int native_call_line,int update_call_line,int loaded_end_call_line=0)noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS||!FS.path_exist("$game_scripts$"))return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        string_path effective{};if(!FS.update_path(effective,"$game_scripts$","surge_manager.script",false))return false;
        const std::string source_name=std::string("@")+effective;
        bool native_line=false,update_line=false;
        for(int depth=0;depth<16;++depth){
            lua_Debug frame{};if(!lua_getstack(vm,depth,&frame))break;
            if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return false;
            if(std::strcmp(frame.what,"C")==0)continue;
            if(!native_line){
                if(source_name!=frame.source||frame.currentline!=native_call_line)return false;
                native_line=true;
            }else if(!update_line&&source_name==frame.source&&frame.currentline==update_call_line){
                if(!loaded_end_call_line)return true;
                update_line=true;
            }else if(update_line&&source_name==frame.source&&frame.currentline==loaded_end_call_line)return true;
        }
        return false;
    }catch(...){return false;}
}
// The original private CoP scripts have no global CActor before-hit
// override. Refuse an observed replacement rather than run or omit it in a
// native psychic-hit transaction. No arbitrary Lua lookup/exec or new hook.
bool cop_repeat_hit_hook_absent()noexcept{
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm)||!lua_checkstack(vm,4))return false;
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    lua_pushliteral(vm,"_G");lua_rawget(vm,globals);
    if(!lua_rawequal(vm,globals,-1))return false;
    lua_pushliteral(vm,"CActor__BeforeHitCallback");lua_rawget(vm,globals);
    return lua_isnil(vm,-1);
}
// Optional shared CoP cover recipes were enabled only by exact private
// mounted script pins in the original source loader. Additionally inspect
// the actual currently loaded original Lua closure origin/environment and
// relevant alarm upvalue, without invoking any getter or condlist.
bool cop_cover_callback(const char* module,const char* function,const char* file,int first,int last,bool alarm=false)noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm)||!lua_checkstack(vm,12))return false;
        struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
        lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
        if(module){lua_pushstring(vm,module);lua_rawget(vm,globals);}else lua_pushvalue(vm,globals);
        if(!lua_istable(vm,-1))return false;const int env=lua_gettop(vm);
        lua_pushstring(vm,function);lua_rawget(vm,env);const int fn=lua_gettop(vm);
        if(!lua_isfunction(vm,fn)||lua_iscfunction(vm,fn))return false;
        lua_getfenv(vm,fn);if(!lua_rawequal(vm,-1,env))return false;lua_pop(vm,1);
        string_path effective{};if(!FS.update_path(effective,"$game_scripts$",file,false))return false;
        const std::string source=std::string("@")+effective;
        lua_Debug info{};lua_pushvalue(vm,fn);
        if(!lua_getinfo(vm,">S",&info)||!info.source||!info.what||source!=info.source||std::strcmp(info.what,"Lua")||
           info.linedefined!=first||info.lastlinedefined!=last)return false;
        if(alarm){
            // Genuine original private mapping: all three shared world
            // alarm state constants, no actor-dependent predicate upvalue.
            const char* name=lua_getupvalue(vm,fn,1);
            if(!name||std::strcmp(name,"alarm_statuses")||!lua_istable(vm,-1))return false;
            const int values=lua_gettop(vm);
            const char* const names[]={"normal","danger","alarm"};
            for(int n=0;n<3;++n){lua_pushstring(vm,names[n]);lua_rawget(vm,values);
                if(lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=n)return false;lua_pop(vm,1);}
            if(lua_getupvalue(vm,fn,2))return false;
        }
        return true;
    }catch(...){return false;}
}
// Verify that the exact original global helper still resolves from the
// stock xr_logic closure environment to its genuine captured simulator.
// No call to has_alife_info, alife(), Lua condition or updater is made.
bool cop_cover_info_binding()noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!g_ai_space||!ai().get_alife()||
           !cop_cover_callback(nullptr,"has_alife_info","_g.script",191,196))return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm)||!lua_checkstack(vm,48))return false;
        struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
        using stock_alife_condition::binding::raw;
        lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
        if(!raw(vm,globals,"has_alife_info"))return false;const int helper=lua_gettop(vm);
        if(!raw(vm,globals,"xr_logic")||!raw(vm,lua_gettop(vm),"pick_section_from_condlist")||!lua_isfunction(vm,-1))return false;
        lua_getfenv(vm,-1);const int env=lua_gettop(vm);
        if(!raw(vm,env,"has_alife_info"))return false;
        if(lua_isnil(vm,-1)){
            lua_pop(vm,1);
            if(!lua_getmetatable(vm,env)||!raw(vm,lua_gettop(vm),"__index")||
               !lua_rawequal(vm,-1,globals))return false;
        }else if(!lua_rawequal(vm,-1,helper))return false;
        lua_settop(vm,helper);const auto* up=lua_getupvalue(vm,helper,1);
        return up&&!std::strcmp(up,"aa")&&stock_alife_condition::binding::exact_binding(vm,lua_gettop(vm),ai().get_alife())&&
            !lua_getupvalue(vm,helper,2);
    }catch(...){return false;}
}
bool cop_cover_runtime(original_surge_task::cop::SharedCoverKind kind)noexcept{
    using K=original_surge_task::cop::SharedCoverKind;
    if(kind==K::none||!cop_cover_callback("xr_logic","pick_section_from_condlist","xr_logic.script",567,678))return false;
    if(kind==K::literal)return true;
    if(kind==K::world_info)return cop_cover_info_binding();
    if(kind==K::alarm)return cop_cover_callback("xr_conditions","check_smart_alarm_status","xr_conditions.script",599,616,true)&&
        cop_cover_callback("sim_board","get_sim_board","sim_board.script",427,432);
    return kind==K::squad&&cop_cover_callback("xr_conditions","squad_exist","xr_conditions.script",1016,1028)&&
        cop_cover_callback(nullptr,"get_story_squad","_g.script",835,838)&&cop_cover_callback(nullptr,"get_story_object_id","_g.script",806,808)&&
        cop_cover_callback("story_objects","get_story_objects_registry","story_objects.script",80,85);
}
// Independently re-evaluate only the reviewed pure information table
// against the canonical stock actor-zero registry. The original host
// result must agree; the independent personal guest bags/info registries
// are deliberately not consulted for physical shared story access.
std::optional<bool> cop_cover_info_result(const char* name)noexcept{
    try{
        namespace cop=original_surge_task::cop;
        const auto* recipe=name?cop::world_info_cover(name):nullptr;
        if(!recipe||!g_actor||g_actor->ID()!=0||!g_actor->m_known_info_registry)return {};
        const auto source=campaign_native::HostAgentSource::bind(*g_actor);
        if(!source)return {};
        const auto* story=source->sim.graph().actor();auto& host=source->host;
        if(!story||story->ID!=0||story->owner!=&source->local||story->owner->owner!=story||
           host.ID_to_entity(0)!=story||source->sim.objects().object(0,true)!=story)return {};
        const auto& registry=source->sim.registry(static_cast<CInfoPortionRegistry*>(nullptr));
        // CALifeAbstractRegistry::object is non-const in the pinned
        // engine, including its allegedly read-only no_assert argument.
        // Match stock actor-zero registry directly by its const map.
        const auto& owners=registry.objects();
        const auto current=owners.find(0);
        const auto* canonical=current==owners.end()?nullptr:&current->second;
        const auto* installed=g_actor->m_known_info_registry->registry().objects_ptr();
        if(canonical!=installed||!canonical||canonical->size()>65534)return {};
        // Validate exact names and unique rows for each reviewed flag.
        const auto read=[&](std::string_view flag)->std::optional<bool>{
            if(flag.empty()||flag.size()>128)return {};
            unsigned seen=0;
            for(const auto& entry:*canonical){
                if(!entry.info_id.c_str())return {};
                if(std::string_view(entry.info_id.c_str())==flag&&++seen>1)return {};
            }
            const auto stable=std::string(flag);
            const bool actual=g_actor->HasInfo(stable.c_str());
            return actual==(seen==1)?std::optional<bool>(actual):std::nullopt;
        };
        return cop::evaluate_world_info(*recipe,read);
    }catch(...){return {};}
}
bool cop_cover_name_current(const original_surge_shelter::Entry& row,const CSpaceRestrictor& exact)noexcept{
    if(!row.shared)return true;
    const auto instance=exact.cName();const auto* name=instance.c_str();if(!name)return false;
    using namespace original_surge_task::cop;
    const auto kind=shared_cover_kind(name);if(kind==SharedCoverKind::none)return false;
    // Independently check the two constant stock recipes in the native
    // named row too. Alarm/squad remain actual existing world results.
    if(kind==SharedCoverKind::literal)return row.allowed==(std::string_view(name)=="zat_surge_hide_b100");
    if(kind==SharedCoverKind::world_info){const auto actual=cop_cover_info_result(name);return actual&&row.allowed==*actual;}
    return true;
}
void cop_shared_cover_roster(original_surge_shelter::Roster& roster){
    using K=original_surge_task::cop::SharedCoverKind;
    std::array<std::optional<bool>,5> ready{};
    for(std::size_t n=0;n<roster.count;++n){auto& row=roster.rows[n];if(!row.shared&&!row.world_info_candidate)continue;
        const auto* exact=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(row.id));
        const auto instance=exact?exact->cName():shared_str{};const auto* name=instance.c_str();
        const auto kind=name?original_surge_task::cop::shared_cover_kind(name):K::none;
        auto& current=ready[static_cast<std::size_t>(kind)];if(!current)current=cop_cover_runtime(kind);
        // Original stock pairs(hides) may skip a row after table.remove.
        // Bit 4 means only that the full original candidate's *parsed shape*
        // was witnessed before that traversal, not that it was sheltered.
        // If stock ever observed a conflicting/unavailable result, the Lua
        // witness already overwrote 4 with unknown: do not reconstruct it.
        const bool pending=row.world_info_candidate;
        if(pending&&kind==K::world_info&&*current){
            const auto actual=cop_cover_info_result(name);
            if(actual){row.shared=true;row.allowed=*actual;}
        }
        row.world_info_candidate=false;
        // Missing optional provenance must remain UNKNOWN, never turn a
        // merely conditional contact into a false shelter or exposure.
        if(!exact||!cop_cover_name_current(row,*exact)||!*current){row.shared=false;row.allowed=false;}
    }
}
// The synchronous stock event must retain the actual loaded closure origins
// throughout its complete owner/geometry preflight. No global condition is
// evaluated a second time and no unavailable row becomes exposure.
bool cop_shared_cover_current(const original_surge_shelter::Roster& roster)noexcept{
    using K=original_surge_task::cop::SharedCoverKind;
    std::array<std::optional<bool>,5> ready{};
    for(std::size_t n=0;n<roster.count;++n){const auto& row=roster.rows[n];if(!row.shared)continue;
        const auto* exact=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(row.id));
        if(!exact||!cop_cover_name_current(row,*exact))return false;
        const auto instance=exact->cName();const auto kind=instance.c_str()?original_surge_task::cop::shared_cover_kind(instance.c_str()):K::none;
        auto& current=ready[static_cast<std::size_t>(kind)];if(!current)current=cop_cover_runtime(kind);
        if(!*current)return false;
    }
    return true;
}
bool same_vec(const Fvector& a,const Fvector& b){return _valid(a)&&_valid(b)&&a.x==b.x&&a.y==b.y&&a.z==b.z;}
bool real_shape(const CSE_ALifeSpaceRestrictor& entity,CSpaceRestrictor& target){
    auto* form=dynamic_cast<CCF_Shape*>(target.GetCForm());
    if(!form||form->Owner()!=&target||form->Shapes().empty()||form->Shapes().size()>64||entity.shapes.size()!=form->Shapes().size())return false;
    for(std::size_t n=0;n<form->Shapes().size();++n){
        const auto& a=form->Shapes()[n];const auto& b=entity.shapes[n];
        if(a.type!=b.type)return false;
        if(a.type==0){if(!same_vec(a.data.sphere.P,b.data.sphere.P)||!std::isfinite(a.data.sphere.R)||a.data.sphere.R<=0.f||a.data.sphere.R!=b.data.sphere.R)return false;}
        else if(a.type==1){const auto& x=a.data.box;const auto& y=b.data.box;
            if(!same_vec(x.i,y.i)||!same_vec(x.j,y.j)||!same_vec(x.k,y.k)||!same_vec(x.c,y.c)||x.i.square_magnitude()<=EPS_L||x.j.square_magnitude()<=EPS_L||x.k.square_magnitude()<=EPS_L)return false;
            const auto matrix=[](const Fmatrix& m){return managed_zone_geometry::Matrix{m._11,m._12,m._13,m._14,m._21,m._22,m._23,m._24,m._31,m._32,m._33,m._34,m._41,m._42,m._43,m._44};};
            // Every roster candidate may be queried, including a conditionally
            // unavailable shelter. Refuse malformed/reflective native box
            // geometry before the stock inside() constructs its plane cache.
            const auto local=managed_zone_geometry::box(matrix(x)),canonical=managed_zone_geometry::box(matrix(y));
            if(!local||!canonical||!(*local==*canonical))return false;}
        else return false;
    }
    return true;
}
bool owned(CSpaceRestrictor& target){
    if(typeid(target)!=typeid(CSpaceRestrictor)||target.ID()==UINT16_MAX||target.H_Parent()||!target.getReady()||target.getDestroy()||
       !target.Local()||!target.is_spawned()||Level().Objects.net_Find(target.ID())!=&target)return false;
    const auto host=campaign_native::HostAgentSource::bind(*g_actor);if(!host)return false;
    const auto* entity=dynamic_cast<const CSE_ALifeSpaceRestrictor*>(host->host.ID_to_entity(target.ID()));
    return entity&&entity->ID_Phantom==UINT16_MAX&&entity->m_bALifeControl&&entity->m_tClassID==target.GetClassId()&&
       (entity->m_story_id==INVALID_STORY_ID||host->sim.story_objects().object(entity->m_story_id,true)==entity)&&campaign_native::host_world_row(entity,&host->local,
       host->sim.objects().object(target.ID(),true),host->graph,target.ID(),target.cNameSect().c_str(),target.story_id(),Level().name().c_str())&&real_shape(*entity,target);
}
// A plateau cover is not a shared boolean. Preserve the actual stock
// per-character predicate: inside both the shelter shape AND the authored
// plateau shape. Verify the untouched callback and the actual live db
// mapping, including actor0, without invoking either Lua function.
struct PlateauProof{
    u16 cover{},zone{};std::uintptr_t body{},entity{};u32 spawned{};bool host_inside{};
    bool operator==(const PlateauProof& b)const noexcept{return cover==b.cover&&zone==b.zone&&body==b.body&&entity==b.entity&&spawned==b.spawned&&host_inside==b.host_inside;}
};
bool plateau_wrapper(lua_State* vm,int at,const CScriptGameObject* actual){
    using namespace luabind::detail;
    if(!actual||lua_type(vm,at)!=LUA_TUSERDATA||lua_objlen(vm,at)!=sizeof(object_rep))return false;
    const auto* obj=get_instance(vm,at);const auto* cls=obj?obj->crep():nullptr;
    return cls&&cls->get_class_type()==class_rep::cpp_class&&cls->name()&&!std::strcmp(cls->name(),"game_object")&&
        obj->get_instance(registered_class<CScriptGameObject>::id).first==actual;
}
std::optional<PlateauProof> cop_plateau_proof(const original_surge_shelter::Roster& roster)noexcept{
    try{
        namespace cop=original_surge_task::cop;
        using original_surge_task::cop_resource;
        const original_surge_shelter::Entry* candidate=nullptr;
        for(std::size_t n=0;n<roster.count;++n)if(roster.rows[n].plateau){if(candidate)return {};candidate=&roster.rows[n];}
        if(!candidate||!g_pGameLevel||!g_actor||g_actor->ID()!=0||!Level().name().c_str()||std::string_view(Level().name().c_str())!="zaton"||
           !cop_resource("$game_config$","misc\\surge_manager.ltx",cop::config)||
           !cop_resource("$game_scripts$","xr_logic.script",cop::cover_inputs[0].pin)||
           !cop_resource("$game_scripts$","xr_conditions.script",cop::cover_inputs[1].pin)||!cop_resource("$game_scripts$","utils.script",cop::cover_utils)||
           !cop_cover_callback("xr_logic","pick_section_from_condlist","xr_logic.script",567,678)||
           !cop_cover_callback("xr_conditions","actor_in_zone","xr_conditions.script",190,193)||
           !cop_cover_callback("utils","npc_in_zone","utils.script",566,568))return {};
        auto* cover=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(candidate->id));
        if(!cover||!cover->cName().c_str()||std::string_view(cover->cName().c_str())!=cop::plateau_cover||!owned(*cover)||Level().Objects.o_count()>8192)return {};
        CSpaceRestrictor* zone=nullptr;
        for(u32 n=0;n<Level().Objects.o_count();++n){
            auto* obj=smart_cast<CGameObject*>(Level().Objects.o_get_by_iterator(n));
            if(!obj||!obj->cName().c_str()||std::string_view(obj->cName().c_str())!=cop::plateau_zone)continue;
            if(zone)return {};zone=dynamic_cast<CSpaceRestrictor*>(obj);if(!zone)return {};
        }
        if(!zone||zone==cover||!owned(*zone)||!_valid(g_actor->Position()))return {};
        const auto* entity=Level().Server->ID_to_entity(zone->ID());if(!entity)return {};
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm)||!lua_checkstack(vm,48))return {};
        struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
        using stock_alife_condition::binding::raw;
        lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
        if(!raw(vm,globals,"xr_conditions")||!raw(vm,lua_gettop(vm),"actor_in_zone")||!lua_isfunction(vm,-1))return {};
        lua_getfenv(vm,-1);const int conditions=lua_gettop(vm);
        const auto bound=[&](const char* name){
            const int top=lua_gettop(vm);
            if(!raw(vm,globals,name))return false;const int expected=lua_gettop(vm);
            if(!lua_istable(vm,expected)||!raw(vm,conditions,name))return false;
            if(lua_isnil(vm,-1)){
                lua_pop(vm,1);if(!lua_getmetatable(vm,conditions)||!raw(vm,lua_gettop(vm),"__index")||!lua_rawequal(vm,-1,globals))return false;
            }else if(!lua_rawequal(vm,expected,-1))return false;
            lua_settop(vm,top);return true;
        };
        if(!bound("db")||!bound("utils")||!raw(vm,globals,"db"))return {};const int db=lua_gettop(vm);
        if(!raw(vm,db,"actor")||!plateau_wrapper(vm,lua_gettop(vm),g_actor->OXRMP_ExistingLuaGameObject())||
           !raw(vm,db,"zone_by_name")||!raw(vm,lua_gettop(vm),"zat_sr_plateu")||!plateau_wrapper(vm,lua_gettop(vm),zone->OXRMP_ExistingLuaGameObject()))return {};
        // Independently confirm the stock actor0 result if the legacy
        // table.remove traversal actually observed the row. A skipped row
        // is only a shape witness, never implicitly denied or allowed.
        Fsphere point;point.P=g_actor->Position();point.R=EPS_L;const bool host_inside=zone->inside(point);
        if((candidate->plateau==6&&host_inside)||(candidate->plateau==7&&!host_inside)||!owned(*zone)||!owned(*cover))return {};
        return PlateauProof{candidate->id,zone->ID(),reinterpret_cast<std::uintptr_t>(zone),reinterpret_cast<std::uintptr_t>(entity),zone->spawn_time(),host_inside};
    }catch(...){return {};}
}
std::optional<bool> cop_plateau_point(const std::optional<PlateauProof>& proof,const Fsphere& point){
    if(!proof||!_valid(point.P))return {};
    auto* zone=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(proof->zone));const auto* entity=Level().Server->ID_to_entity(proof->zone);
    if(!zone||!entity||reinterpret_cast<std::uintptr_t>(zone)!=proof->body||reinterpret_cast<std::uintptr_t>(entity)!=proof->entity||zone->spawn_time()!=proof->spawned||!owned(*zone))return {};
    return zone->inside(point);
}
bool cop_plateau_current(const original_surge_shelter::Roster& roster,const std::optional<PlateauProof>& proof){
    if(!proof)return true;const auto current=cop_plateau_proof(roster);return current&&*current==*proof;
}
#endif
}
// Local Lua modding query. The script provides one ordinary host restrictor
// ID, not a guest position, identity or mutation. Unknown is deliberately -1
// so a solo or stale observation cannot satisfy a cooperative condition.
inline int party_restrictor_status(double id) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        // Lua's number must name exactly one valid native ID. Do not let
        // the binding narrow a fractional, negative or oversized number
        // into a different stock restrictor (or invoke an invalid cast).
        if(!std::isfinite(id)||id<1||id>=UINT16_MAX||std::floor(id)!=id||!native::is_host()||!native::shared_campaign()||!native::session_ready()||
           !g_pGameLevel||!Level().bReady||!g_actor||g_actor->ID()!=0||!g_actor->g_Alive()||g_actor->getDestroy()||
           Level().Objects.net_Find(0)!=g_actor||Level().CurrentEntity()!=g_actor||Level().CurrentControlEntity()!=g_actor||
           Device.Paused()||g_bRendering||runtime::campaign_actions_blocked()||native::ordinary_host_pending()||checkpoints::travel_active())return -1;
        const auto* scene=g_pGameLevel;auto* story=g_actor;
        auto* target=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(static_cast<u16>(id)));
        if(!target||target->ID()!=id||!owned(*target)||!_valid(story->Position()))return -1;
        Fsphere story_point;story_point.P=story->Position();story_point.R=EPS_L;
        const bool story_inside=target->inside(story_point);
        int result=-1;
        // The visitor retains no pointer after returning, and verifies the
        // actual admitted native body/ACK again after this observation.
        const bool current=native_guest_host_runtime::visit_single_managed_party([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(g_pGameLevel!=scene||g_actor!=story||!lease.alive()||&guest==story||!guest.g_Alive()||guest.getDestroy()||
               guest.ID()!=pose.id||entity.ID!=pose.id||!solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr)return;
            auto* exact=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(static_cast<u16>(id)));
            const auto point=shelter_position(guest.Position().x,guest.Position().y,guest.Position().z);
            if(!exact||exact!=target||!owned(*exact)||!point||*point!=pose.body.position)return;
            Fsphere guest_point;guest_point.P=guest.Position();guest_point.R=EPS_L;
            const bool guest_inside=exact->inside(guest_point);
            if(!owned(*exact))return;
            result=story_inside&&guest_inside?1:0;
        });
        if(!current||result<0||g_pGameLevel!=scene||g_actor!=story||!story->g_Alive()||story->getDestroy()||
           Level().Objects.net_Find(0)!=story||Level().Objects.net_Find(static_cast<u16>(id))!=target||!owned(*target)||
           !same_vec(story->Position(),story_point.P)||runtime::campaign_actions_blocked()||checkpoints::travel_active())return -1;
        return result;
    }catch(...){return -1;}
#else
    (void)id;return -1;
#endif
}
// Read-only compatibility hook for the exact privately fingerprinted local
// AtmosFear task manager. Only its actual active host WFX and the actual
// original cover roster can keep a party task marked as not yet sheltered.
// This is not a damage/survival decision and does not change story actor UI,
// wave/NPC effects, the original manager, or party campaign information.
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
inline bool original_surge_host_ready()noexcept{
    try{
        if(!native::is_host()||!native::shared_campaign()||!native::session_ready()||
           !g_pGameLevel||!Level().bReady||!Level().Server||!Level().game||!Level().IsServer()||!OnServer()||!IsGameTypeSingle()||!psNET_direct_connect||
           !g_pGamePersistent||!g_actor||g_actor->ID()!=0||!g_actor->g_Alive()||g_actor->getDestroy()||
           Level().Objects.net_Find(0)!=g_actor||Level().CurrentEntity()!=g_actor||Level().CurrentControlEntity()!=g_actor||
           Device.Paused()||g_bRendering||runtime::campaign_actions_blocked()||native::ordinary_host_pending()||checkpoints::travel_active())return false;
        return true;
    }catch(...){return false;}
}
// After stock end_surge the saved event, not active WFX, is the source.
// Never read wfx_time in ordinary weather: stock only assigns it for WFX.
inline bool cop_loaded_weather_current(const CEnvironment& env)noexcept{
    return env.CurrentWeather&&env.Current[0]&&env.Current[1]&&!env.CurrentWeatherName.empty()&&
        (!env.bWFX||(std::string_view(env.CurrentWeatherName.c_str())=="fx_surge_day_3"&&
            std::isfinite(env.wfx_time)&&env.wfx_time>=-86400.f&&env.wfx_time<=86400.f));
}
#endif
inline int original_surge_party_active()noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!original_surge_host_ready())return -1;
        const auto& env=g_pGamePersistent->Environment();
        if(!env.bWFX||!env.CurrentWeather||!env.Current[0]||!env.Current[1]||env.CurrentWeatherName.empty()||
           !std::isfinite(env.wfx_time)||env.wfx_time<=0.f||env.wfx_time>86400.f)return -1;
        const std::string_view effect(env.CurrentWeatherName.c_str());
        return effect=="fx_blowout_day"||effect=="fx_blowout_night"||effect=="fx_surge_day_3"?1:-1;
    }catch(...){return -1;}
#else
    return -1;
#endif
}
// A distinct read-only stock stack lane. Not exported as a general bypass
// for a missing WFX: exact loader, kill_all_unhided and end_surge frames.
inline int cop_loaded_final_ready()noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        using namespace original_surge_task::cop;
        return original_surge_task::enabled()&&exact_original_surge_callsite(loaded_ready_line,loaded_lookup_line,loaded_end_line)&&
            original_surge_host_ready()&&cop_loaded_weather_current(g_pGamePersistent->Environment())?1:-1;
    }catch(...){return -1;}
#else
    return -1;
#endif
}
// Shared complete original roster observation. The task query additionally
// proves the story actor actually inside its original chosen cover; the
// genuine repeating scripted pulse never borrows that host-local decision.
template<class Complete>
inline int observe_original_surge_roster(const char* manifest,double nearest,bool require_host_cover,Complete&& complete)noexcept{
    namespace sr=original_surge_shelter;
    constexpr int unavailable=static_cast<int>(sr::Guest::unavailable);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!manifest||!std::isfinite(nearest)||nearest>=UINT16_MAX||std::floor(nearest)!=nearest||
           (require_host_cover?nearest<1:nearest!=0)||original_surge_party_active()!=1)return unavailable;
        std::size_t bytes=0;while(bytes<=sr::max_text&&manifest[bytes])++bytes;
        if(bytes>sr::max_text)return unavailable;
        const auto roster=sr::parse(std::string_view(manifest,bytes));const auto host_cover=static_cast<u16>(nearest);
        if(!roster||(require_host_cover&&!roster->contains(host_cover)))return unavailable;
        const auto* scene=g_pGameLevel;auto* story=g_actor;const auto* server=Level().Server;auto& env=g_pGamePersistent->Environment();
        const auto epoch=native::connection_epoch(),level=native::campaign_level();const auto generation=native::ground_generation();
        const auto scene_birth=private_route_native::scene_serial(scene),load=managed_scripted_emission::native_load_serial();
        const auto* weather=env.CurrentWeather;const auto* first=env.Current[0];const auto* second=env.Current[1];const auto remaining=env.wfx_time;
        const std::string effect(env.CurrentWeatherName.c_str());
        if(!epoch||!level||!generation||!scene_birth||!load||!_valid(story->Position()))return unavailable;
        Fsphere story_point;story_point.P=story->Position();story_point.R=EPS_L;
        auto source_current=[&]{return original_surge_party_active()==1&&g_pGameLevel==scene&&g_actor==story&&Level().Server==server&&
            same_vec(story->Position(),story_point.P)&&&g_pGamePersistent->Environment()==&env&&env.CurrentWeather==weather&&
            env.Current[0]==first&&env.Current[1]==second&&env.wfx_time==remaining&&effect==env.CurrentWeatherName.c_str()&&native::connection_epoch()==epoch&&
            native::campaign_level()==level&&native::ground_generation()==generation&&private_route_native::scene_serial(scene)==scene_birth&&
            managed_scripted_emission::native_load_serial()==load;};
        auto* host_target=require_host_cover?smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(host_cover)):nullptr;
        const auto host_still=[&]{return !require_host_cover||(host_target&&Level().Objects.net_Find(host_cover)==host_target&&
            owned(*host_target)&&host_target->inside(story_point));};
        if(!source_current()||!host_still())return unavailable;
        // One exact admitted guest visitor, not a series of unscoped query
        // calls. A missing/stale/unsupported roster row means unknown, never
        // infer exposure from only a prefix of the original cover list.
        struct CoverSample{std::uintptr_t body{},cse{};u32 spawned{};bool inside{};};
        std::array<CoverSample,sr::max_rows> cover_samples{};std::optional<Fsphere> observed_guest;
        std::optional<observer_control::Lease> observed_lease;std::optional<native_guest_actor::Observation> observed_pose;u64 observed_step{};
        int result=unavailable;
        const bool current=native_guest_host_runtime::visit_single_managed_party([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(!source_current()||!lease.alive()||&guest==story||!guest.g_Alive()||guest.getDestroy()||guest.ID()!=pose.id||entity.ID!=pose.id||
               !solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr)return;
            const auto point=shelter_position(guest.Position().x,guest.Position().y,guest.Position().z);
            if(!point||*point!=pose.body.position)return;
            Fsphere guest_point;guest_point.P=guest.Position();guest_point.R=EPS_L;
            bool inside_unconditional=false,inside_conditional=false;
            for(std::size_t i=0;i<roster->count;++i){
                const auto row=roster->rows[i];auto* exact=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(row.id));
                if(!source_current()||!exact||exact->ID()!=row.id||!owned(*exact))return;
                const auto* cse=Level().Server->ID_to_entity(row.id);if(!cse)return;
                const bool inside=exact->inside(guest_point);
                if(Level().Objects.net_Find(row.id)!=exact||Level().Server->ID_to_entity(row.id)!=cse||!owned(*exact))return;
                cover_samples[i]={reinterpret_cast<std::uintptr_t>(exact),reinterpret_cast<std::uintptr_t>(cse),exact->spawn_time(),inside};
                if(inside){if(row.unconditional)inside_unconditional=true;else inside_conditional=true;}
            }
            if(source_current()&&same_vec(guest.Position(),guest_point.P)){
                observed_guest=guest_point;observed_lease=lease;observed_pose=pose;observed_step=solved.step;
                result=static_cast<int>(sr::classify(inside_unconditional,inside_conditional));
            }
        });
        if(!current||result<0||!observed_guest||!observed_lease||!observed_pose||!observed_step||!source_current()||!host_still())return unavailable;
        // The visitor's final owner proof may have observed stock callbacks.
        // Re-resolve every cover birth and its actual geometry result at the
        // same exact solved point both now and before any native effect.
        const auto roster_current=[&]{
            if(!observed_lease->alive()||!source_current()||!host_still())return false;
            for(std::size_t i=0;i<roster->count;++i){
                const auto row=roster->rows[i];const auto& observed=cover_samples[i];
                if(!source_current())return false;
                auto* exact=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(row.id));const auto* cse=Level().Server->ID_to_entity(row.id);
                if(!exact||!cse||reinterpret_cast<std::uintptr_t>(exact)!=observed.body||reinterpret_cast<std::uintptr_t>(cse)!=observed.cse||
                   exact->spawn_time()!=observed.spawned||!owned(*exact)||exact->inside(*observed_guest)!=observed.inside)return false;
            }
            return source_current()&&host_still();
        };
        return roster_current()?complete(result,*observed_lease,*observed_pose,observed_step,observed_guest->P.z,roster_current):unavailable;
    }catch(...){return unavailable;}
#else
    (void)manifest;(void)nearest;(void)require_host_cover;(void)complete;return unavailable;
#endif
}
// Only the pin-checked vanilla task wrapper can aggregate a complete
// acknowledged party. The generic authored Lua query, optional AtmosFear
// lane and all actual survival/damage gates remain independent.
inline int observe_cop_task_party(const char* manifest,double nearest)noexcept{
    namespace sr=original_surge_shelter;
    constexpr int unavailable=static_cast<int>(sr::Guest::unavailable);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    static_assert(sr::party_limit==bootstrap::max_managed_guests);
    try{
        if(!manifest||!std::isfinite(nearest)||nearest<1||nearest>=UINT16_MAX||std::floor(nearest)!=nearest||
           original_surge_party_active()!=1)return unavailable;
        std::size_t bytes=0;while(bytes<=sr::max_text&&manifest[bytes])++bytes;
        if(bytes>sr::max_text)return unavailable;
        auto roster=sr::parse(std::string_view(manifest,bytes),true);const auto host_cover=static_cast<u16>(nearest);
        if(!roster||!roster->contains(host_cover))return unavailable;
        cop_shared_cover_roster(*roster);
        const auto plateau=cop_plateau_proof(*roster);
        const auto* scene=g_pGameLevel;auto* story=g_actor;const auto* server=Level().Server;auto& env=g_pGamePersistent->Environment();
        const auto epoch=native::connection_epoch(),level=native::campaign_level();const auto generation=native::ground_generation();
        const auto scene_birth=private_route_native::scene_serial(scene),load=managed_scripted_emission::native_load_serial();
        const auto* weather=env.CurrentWeather;const auto* first=env.Current[0];const auto* second=env.Current[1];const auto remaining=env.wfx_time;
        if(!epoch||!level||!generation||!scene_birth||!load||!_valid(story->Position())||
           std::string_view(env.CurrentWeatherName.c_str())!="fx_surge_day_3")return unavailable;
        Fsphere story_point;story_point.P=story->Position();story_point.R=EPS_L;
        const auto source_current=[&]{
            return original_surge_party_active()==1&&g_pGameLevel==scene&&g_actor==story&&Level().Server==server&&
                same_vec(story->Position(),story_point.P)&&&g_pGamePersistent->Environment()==&env&&env.CurrentWeather==weather&&
                env.Current[0]==first&&env.Current[1]==second&&env.wfx_time==remaining&&
                std::string_view(env.CurrentWeatherName.c_str())=="fx_surge_day_3"&&native::connection_epoch()==epoch&&
                native::campaign_level()==level&&native::ground_generation()==generation&&private_route_native::scene_serial(scene)==scene_birth&&
                managed_scripted_emission::native_load_serial()==load;
        };
        auto* host_target=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(host_cover));
        const auto host_still=[&]{
            return source_current()&&host_target&&Level().Objects.net_Find(host_cover)==host_target&&
                owned(*host_target)&&host_target->inside(story_point);
        };
        if(!host_still())return unavailable;
        struct Cover{std::uintptr_t body{},cse{};u32 spawned{};};
        std::array<Cover,sr::max_rows> cover{};
        // Establish each original roster row's canonical stock birth before
        // evaluating any guest. Pointer values are only numeric witnesses.
        for(std::size_t i=0;i<roster->count;++i){
            const auto row=roster->rows[i];auto* exact=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(row.id));
            if(!source_current()||!exact||exact->ID()!=row.id||!owned(*exact)||!cop_cover_name_current(row,*exact))return unavailable;
            const auto* cse=Level().Server->ID_to_entity(row.id);if(!cse)return unavailable;
            cover[i]={reinterpret_cast<std::uintptr_t>(exact),reinterpret_cast<std::uintptr_t>(cse),exact->spawn_time()};
        }
        auto cover_at=[&](std::size_t i,bool verify_shape)->CSpaceRestrictor*{
            if(!source_current())return nullptr;
            const auto row=roster->rows[i];const auto& witness=cover[i];
            auto* exact=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(row.id));const auto* cse=Level().Server->ID_to_entity(row.id);
            return exact&&cse&&reinterpret_cast<std::uintptr_t>(exact)==witness.body&&reinterpret_cast<std::uintptr_t>(cse)==witness.cse&&
                exact->spawn_time()==witness.spawned&&cop_cover_name_current(row,*exact)&&(!verify_shape||owned(*exact))?exact:nullptr;
        };
        struct GuestProof{
            observer_control::Lease lease;native_guest_actor::Observation pose;u64 step{};Fsphere point;
            std::array<bool,sr::max_rows> inside{};sr::Guest status=sr::Guest::unavailable;std::optional<bool> plateau_inside;
        };
        std::vector<GuestProof> proofs;bool malformed=false;
        const auto inspect=[&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
            if(!source_current()||proofs.size()>=sr::party_limit||!lease.alive()||&guest==story||!guest.g_Alive()||guest.getDestroy()||
               guest.ID()!=pose.id||entity.ID!=pose.id||!solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr){malformed=true;return;}
            const auto point=shelter_position(guest.Position().x,guest.Position().y,guest.Position().z);
            if(!point||*point!=pose.body.position){malformed=true;return;}
            GuestProof proof{lease,pose,solved.step,{},{},sr::Guest::unavailable};
            proof.point.P=guest.Position();proof.point.R=EPS_L;
            proof.plateau_inside=cop_plateau_point(plateau,proof.point);if(plateau&&!proof.plateau_inside){malformed=true;return;}
            bool inside_unconditional=false,inside_conditional=false;
            for(std::size_t i=0;i<roster->count;++i){
                auto* exact=cover_at(i,false);if(!exact){malformed=true;return;}
                const bool inside=exact->inside(proof.point);if(cover_at(i,false)!=exact){malformed=true;return;}
                proof.inside[i]=inside;
                if(inside){const auto& row=roster->rows[i];if(row.sheltered(proof.plateau_inside))inside_unconditional=true;else if(row.unknown(proof.plateau_inside))inside_conditional=true;}
            }
            if(!source_current()||!same_vec(guest.Position(),proof.point.P)){malformed=true;return;}
            proof.status=sr::classify(inside_unconditional,inside_conditional);
            proofs.push_back(std::move(proof));
        };
        bool current=false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(native_guest_host_runtime::remote_manual_load_required()){
            if(!native_guest_host_runtime::runtime().idle())return unavailable;
            current=native_guest_host_runtime::remote_pending::native_owner().visit_zone_party(
                [&](native_guest::Registry&,const CActor& guest,const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,
                    const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){inspect(guest,entity,lease,pose,solved,true);});
        }else
#endif
        current=native_guest_host_runtime::visit_managed_sensory_party(inspect);
        if(!current||malformed||proofs.empty()||!host_still()||!cop_shared_cover_current(*roster)||!cop_plateau_current(*roster,plateau))return unavailable;
        // Re-read the complete cover geometry at every independently
        // observed guest point after the Registry's full cohort recheck.
        // Never reinterpret conditional cover as outside or sheltered.
        // The costly canonical CSE/shape proof is shared for the roster,
        // not repeated for each of up to three guests in every inner loop.
        for(std::size_t i=0;i<roster->count;++i)if(!cover_at(i,true))return unavailable;
        sr::PartyCoverage states;states.fill(sr::Guest::unavailable);
        for(std::size_t n=0;n<proofs.size();++n){
            const auto& proof=proofs[n];if(!proof.lease.alive()||cop_plateau_point(plateau,proof.point)!=proof.plateau_inside)return unavailable;
            for(std::size_t i=0;i<roster->count;++i){
                auto* exact=cover_at(i,false);if(!exact||exact->inside(proof.point)!=proof.inside[i]||cover_at(i,false)!=exact)return unavailable;
            }
            states[n]=proof.status;
        }
        return host_still()?static_cast<int>(sr::party_status(states,proofs.size())):unavailable;
    }catch(...){return unavailable;}
#else
    (void)manifest;(void)nearest;return unavailable;
#endif
}
inline int original_surge_roster_status(const char* manifest,double nearest)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(original_surge_party_active()==1&&std::string_view(g_pGamePersistent->Environment().CurrentWeatherName.c_str())=="fx_surge_day_3"){
            namespace task=original_surge_task;
            // These exact lines exist only in the independently appended
            // wrapper of the privately pinned installed vanilla manager.
            if(!task::enabled()||(!exact_original_surge_callsite(task::cop::task_native_line,task::cop::task_descr_line)&&
                !exact_original_surge_callsite(task::cop::task_native_line,task::cop::task_target_line)))return -1;
            return observe_cop_task_party(manifest,nearest);
        }
    }catch(...){return -1;}
#endif
    return observe_original_surge_roster(manifest,nearest,true,[](int status,const auto&...){return status;});
}
// The original exact injected local callback is distinct from the existing
// authored-mod direct HP API. It is not a wire request, generic Lua hit or
// permission to supply an arbitrary target/second wave/survival decision.
inline int original_surge_telepatic_pulse(const char* manifest,double serial,double power)noexcept{
    namespace se=managed_scripted_emission;namespace sr=original_surge_shelter;
    const auto unavailable=static_cast<int>(se::Result::unavailable);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!std::isfinite(serial)||serial<1||serial>UINT32_MAX||std::floor(serial)!=serial||
           !std::isfinite(power)||power<=0.||power>1.||!exact_original_surge_callsite(original_surge_task::repeat_native_line,original_surge_task::repeat_update_line)||
           !original_surge_task::installed_config_exact())return unavailable;
        return observe_original_surge_roster(manifest,0.,false,[&](int status,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,u64 step,float,const auto& source_current){
            if(status!=static_cast<int>(sr::Guest::outside)&&status!=static_cast<int>(sr::Guest::unconditional))return unavailable;
            if(!source_current())return unavailable;
            auto& env=g_pGamePersistent->Environment();
            const auto roster=original_surge_task::fingerprint(std::string_view(manifest));
            const se::Pulse pulse{{native::connection_epoch(),native::campaign_level(),native::ground_generation(),
                private_route_native::scene_serial(g_pGameLevel),se::native_load_serial()},static_cast<std::uint32_t>(serial),0,
                env.CurrentWeatherName.c_str(),static_cast<float>(power),se::Kind::original_telepatic,roster,Level().GetGameTime()};
            if(!se::valid(pulse))return unavailable;
            return static_cast<int>(native_guest_host_runtime::apply_scripted_emission(pulse,lease,pose,step,
                status==static_cast<int>(sr::Guest::unconditional),source_current));
        });
    }catch(...){return unavailable;}
#else
    (void)manifest;(void)serial;(void)power;return unavailable;
#endif
}
// Read-only stock phase flags after the actual update callback. The native
// stack identifies both the inserted closure and the enclosing stock frame.
inline void cop_phase_observed(double phase,bool active,bool task,bool rumble,bool shock,bool quake,bool final,bool prior_rumble)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        namespace se=managed_scripted_emission;namespace cp=cop_surge_presentation;
        constexpr auto call=original_surge_task::cop::phase_native_line;
        if(!original_surge_task::enabled()||!exact_original_surge_callsite(call,call)||!original_surge_host_ready())return;
        const se::World world{native::connection_epoch(),native::campaign_level(),native::ground_generation(),
            private_route_native::scene_serial(g_pGameLevel),se::native_load_serial()};
        if(!world.valid())return;
        if(!active||!std::isfinite(phase)||std::floor(phase)!=phase||phase<0.||phase>=190.){cp::observe_phase(world,{});return;}
        const auto flags=static_cast<std::uint8_t>((task?1:0)|(rumble?2:0)|(shock?4:0)|(quake?8:0)|(final?16:0));
        using G=remote_live_weather::RumbleGain;
        cp::observe_phase(world,remote_live_weather::Stage{static_cast<std::uint16_t>(phase),0,flags,
            rumble?(prior_rumble?G::phase:G::initial):G::unknown});
    }catch(...){}
#else
    (void)phase;(void)active;(void)task;(void)rumble;(void)shock;(void)quake;(void)final;(void)prior_rumble;
#endif
}
// Vanilla only: one exact installed manager callback observes the entire
// original cover roster for every actually acknowledged guest.
inline int observe_cop_surge_party(const char* manifest,const managed_scripted_emission::World& world,u32 serial,double phase,bool final,bool restored)noexcept{
    namespace se=managed_scripted_emission;namespace sr=original_surge_shelter;
    const auto unavailable=static_cast<int>(se::Result::unavailable);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!manifest||!world.valid()||(restored?!final||!original_surge_host_ready():original_surge_party_active()!=1))return unavailable;
        std::size_t bytes=0;while(bytes<=sr::max_text&&manifest[bytes])++bytes;
        if(bytes>sr::max_text)return unavailable;
        auto roster=sr::parse(std::string_view(manifest,bytes),true);if(!roster)return unavailable;
        cop_shared_cover_roster(*roster);
        const auto plateau=cop_plateau_proof(*roster);
        const auto* scene=g_pGameLevel;auto* story=g_actor;const auto* server=Level().Server;auto& env=g_pGamePersistent->Environment();
        if(restored?!cop_loaded_weather_current(env):(std::string_view(env.CurrentWeatherName.c_str())!="fx_surge_day_3"))return unavailable;
        const auto* weather=env.CurrentWeather;const auto* first=env.Current[0];const auto* second=env.Current[1];
        const auto active=env.bWFX;const auto remaining=active?env.wfx_time:0.f;
        const std::string effect=env.CurrentWeatherName.c_str();if(!_valid(story->Position()))return unavailable;
        const auto stock_game=Level().GetGameTime();const auto stock_position=story->Position();
        const auto source_current=[&]{
            return (restored?original_surge_host_ready():original_surge_party_active()==1)&&
                (final||cop_repeat_hit_hook_absent())&&g_pGameLevel==scene&&g_actor==story&&Level().Server==server&&
                same_vec(story->Position(),stock_position)&&&g_pGamePersistent->Environment()==&env&&env.CurrentWeather==weather&&
                env.Current[0]==first&&env.Current[1]==second&&env.bWFX==active&&(!active||env.wfx_time==remaining)&&
                (!restored||cop_loaded_weather_current(env))&&effect==env.CurrentWeatherName.c_str()&&Level().GetGameTime()==stock_game&&
                native::connection_epoch()==world.epoch&&native::campaign_level()==world.level&&native::ground_generation()==world.generation&&
                private_route_native::scene_serial(scene)==world.scene&&se::native_load_serial()==world.load;
        };
        if(!source_current())return unavailable;
        // Pinned stock Lua computes in double, then writes hit.power (float).
        const double ramp=1.-(185.-phase)/45.;
        const float amount=final?1.f:static_cast<float>(ramp*ramp*ramp*0.3);
        // The restored final names the actual stock script episode even
        // after visible weather ended; keep its distinct receipt source.
        const se::Pulse pulse{world,serial,0,restored?"fx_surge_day_3":effect,amount,
            final?se::Kind::cop_final:se::Kind::cop_repeat,original_surge_task::fingerprint(std::string_view(manifest,bytes)),stock_game,0,{},restored};
        if(!se::valid(pulse))return unavailable;
        struct CoverSample{std::uintptr_t body{},cse{};u32 spawned{};bool inside{};};
        struct Target{
            observer_control::Lease lease;native_guest_actor::Observation pose;u64 step{};bool sheltered{};
            Fsphere point;std::array<CoverSample,sr::max_rows> cover{};std::optional<bool> plateau_inside;
        };
        std::vector<Target> targets;bool malformed=false;
        const auto inspect=[&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
            if(!source_current()||targets.size()>=bootstrap::max_managed_guests||!lease.alive()||&guest==story||
               !guest.g_Alive()||guest.getDestroy()||guest.ID()!=pose.id||entity.ID!=pose.id||!solved.step||
               !(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr){malformed=true;return;}
            const auto checked=shelter_position(guest.Position().x,guest.Position().y,guest.Position().z);
            if(!checked||*checked!=pose.body.position){malformed=true;return;}
            Target target{lease,pose,solved.step,false,{},{}};
            target.point.P=guest.Position();target.point.R=EPS_L;
            target.plateau_inside=cop_plateau_point(plateau,target.point);if(plateau&&!target.plateau_inside){malformed=true;return;}
            bool inside_unconditional=false,inside_conditional=false;
            for(std::size_t i=0;i<roster->count;++i){
                const auto row=roster->rows[i];auto* exact=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(row.id));
                if(!source_current()||!exact||exact->ID()!=row.id||!owned(*exact)||!cop_cover_name_current(row,*exact)){malformed=true;return;}
                const auto* cse=Level().Server->ID_to_entity(row.id);if(!cse){malformed=true;return;}
                const bool inside=exact->inside(target.point);
                if(Level().Objects.net_Find(row.id)!=exact||Level().Server->ID_to_entity(row.id)!=cse||!owned(*exact)){malformed=true;return;}
                target.cover[i]={reinterpret_cast<std::uintptr_t>(exact),reinterpret_cast<std::uintptr_t>(cse),exact->spawn_time(),inside};
                if(inside){if(row.sheltered(target.plateau_inside))inside_unconditional=true;else if(row.unknown(target.plateau_inside))inside_conditional=true;}
            }
            const auto status=sr::classify(inside_unconditional,inside_conditional);
            if(status!=sr::Guest::outside&&status!=sr::Guest::unconditional){malformed=true;return;}
            if(!source_current()||!same_vec(guest.Position(),target.point.P)){malformed=true;return;}
            target.sheltered=status==sr::Guest::unconditional;
            targets.push_back(std::move(target));
        };
        const auto prepare=[&]{
            if(malformed||targets.empty()||!source_current())return false;
            std::sort(targets.begin(),targets.end(),[](const auto& a,const auto& b){return a.pose.member<b.pose.member;});return true;
        };
        const auto roster_current=[&]{
            if(!source_current()||!cop_shared_cover_current(*roster)||!cop_plateau_current(*roster,plateau))return false;
            for(const auto& target:targets){
                if(!target.lease.alive()||cop_plateau_point(plateau,target.point)!=target.plateau_inside)return false;
                for(std::size_t i=0;i<roster->count;++i){
                    const auto row=roster->rows[i];const auto& witness=target.cover[i];
                    if(!source_current())return false;
                    auto* exact=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(row.id));const auto* cse=Level().Server->ID_to_entity(row.id);
                    if(!exact||!cse||reinterpret_cast<std::uintptr_t>(exact)!=witness.body||reinterpret_cast<std::uintptr_t>(cse)!=witness.cse||
                       exact->spawn_time()!=witness.spawned||!owned(*exact)||!cop_cover_name_current(row,*exact)||exact->inside(target.point)!=witness.inside)return false;
                }
            }
            return source_current();
        };
        auto result=se::Result::unavailable;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(native_guest_host_runtime::remote_manual_load_required()){
            if(!native_guest_host_runtime::runtime().idle())return unavailable; // never mix independent native owners
            result=native_guest_host_runtime::remote_pending::native_owner().apply_cop_party(
                pulse,targets,inspect,[&]{return prepare()&&roster_current();},roster_current);
        }else
#endif
        {
            const bool current=final?native_guest_host_runtime::visit_managed_cop_final_party(pulse,inspect):
                native_guest_host_runtime::visit_managed_sensory_party(inspect);
            if(!current||!prepare()||!roster_current())return unavailable;
            result=native_guest_host_runtime::apply_cop_party(pulse,targets,roster_current);
        }
        // Only a fully settled actual group may publish personal outcomes.
        // A terminal rollback or partial/unknown result has no fake survival.
        if(result==se::Result::sheltered||result==se::Result::applied){
            namespace rw=remote_live_weather;
            std::array<std::optional<rw::HostOutcome>,bootstrap::max_managed_guests> actual{};
            for(std::size_t n=0;n<targets.size();++n){const auto& t=targets[n];
                actual[n]=rw::HostOutcome{t.pose.member,t.pose.birth,t.pose.native_client,t.pose.id,
                    {pulse.serial,t.step,t.sheltered?rw::OutcomeKind::covered:final?rw::OutcomeKind::exposed_final:rw::OutcomeKind::exposed_repeat,0}};
            }
            cop_surge_presentation::observe_outcomes(world,pulse.serial,actual);
        }
        return static_cast<int>(result);
    }catch(...){return unavailable;}
#else
    (void)manifest;(void)world;(void)serial;(void)phase;(void)final;(void)restored;return unavailable;
#endif
}
// Only reached from our two pin-checked insertions in the installed vanilla
// manager. Both are after stock selected a real phase / began its final
// consequence. Neither borrows host cover, HP, immunity or quest flags.
inline int cop_surge_event(const char* manifest,double serial,double phase,bool final)noexcept{
    namespace se=managed_scripted_emission;namespace sr=original_surge_shelter;
    const auto unavailable=static_cast<int>(se::Result::unavailable);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!std::isfinite(serial)||std::floor(serial)!=serial||serial<1||serial>UINT32_MAX||
           !std::isfinite(phase)||std::floor(phase)!=phase||(final?phase!=0.:(phase<141.||phase>=190.))||
           !exact_original_surge_callsite(original_surge_task::cop::native_line,
               final?original_surge_task::cop::final_line:original_surge_task::cop::update_line))return unavailable;
        const bool restored=final&&exact_original_surge_callsite(original_surge_task::cop::native_line,
            original_surge_task::cop::final_line,original_surge_task::cop::loaded_end_line);
        auto scope=[restored]() -> se::World {
            if(restored){
                if(!original_surge_task::enabled()||!original_surge_host_ready()||!cop_loaded_weather_current(g_pGamePersistent->Environment()))return {};
            }else if(original_surge_party_active()!=1||
               std::string_view(g_pGamePersistent->Environment().CurrentWeatherName.c_str())!="fx_surge_day_3")return {};
            return {native::connection_epoch(),native::campaign_level(),native::ground_generation(),
                private_route_native::scene_serial(g_pGameLevel),se::native_load_serial()};
        };
        const auto initial=scope();if(!initial.valid())return unavailable;
        cop_surge_presentation::begin_outcome(initial,static_cast<std::uint32_t>(serial));
        const int observation=observe_cop_surge_party(manifest,initial,static_cast<u32>(serial),phase,final,restored);
        if(!final||observation!=unavailable||!(scope()==initial))return observation;
        // An unavailable or malformed final cover list is NOT a survival
        // result. Only a stable, actually admitted guest in this same stock
        // phase can fence future checkpoints. Do not disturb a solo actor.
        const bool prior=!restored&&se::cop_repeat_party().precedes_final(initial,static_cast<u32>(serial),Level().GetGameTime());
        bool witnessed=false;
        const bool current=native_guest_host_runtime::visit_managed_attention([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            witnessed=scope()==initial&&lease.alive()&&&guest!=g_actor&&guest.g_Alive()&&!guest.getDestroy()&&
                guest.ID()==pose.id&&entity.ID==pose.id&&solved.step&&pose.body==solved.body&&pose.pitch==solved.pitch&&!guest.spatial.node_ptr;
        });
        bool remote_witnessed=false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        remote_witnessed=native_guest_host_runtime::remote_pending::native_owner().emission_role_witness(initial);
#endif
        if((!prior&&!remote_witnessed&&(!current||!witnessed))||!(scope()==initial))return unavailable;
        se::unresolved_final_survival(initial.load);
        party_rollback::managed_emission_fault(initial.epoch,initial.level,initial.generation);
        return static_cast<int>(se::Result::recovery);
    }catch(...){return unavailable;}
#else
    (void)manifest;(void)serial;(void)phase;(void)final;return unavailable;
#endif
}
// Exact original first-wave birth: source call immediately follows the
// stock start_wave/Play and stage flag, after a witnessed real pre-phase
// transition in the same original Lua stages table.
inline bool original_first_wave_birth(double serial,double tick,double origin,double prior,double phase)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        const auto whole=[](double n,double min,double max){return std::isfinite(n)&&n>=min&&n<=max&&std::floor(n)==n;};
        if(!whole(serial,1.,UINT32_MAX)||!whole(tick,0.,100000.)||!whole(prior,0.,119.)||!whole(phase,120.,122.)||
           !std::isfinite(origin)||std::abs(origin)>1000000.||double(static_cast<float>(origin))!=origin||
           !exact_original_surge_callsite(original_surge_task::wave_birth_native_line,original_surge_task::wave_birth_update_line)||
           !original_surge_task::installed_config_exact()||original_surge_party_active()!=1)return false;
        namespace se=managed_scripted_emission;
        const se::WaveBirth birth{{native::connection_epoch(),native::campaign_level(),native::ground_generation(),
            private_route_native::scene_serial(g_pGameLevel),se::native_load_serial()},static_cast<u32>(serial),static_cast<u32>(tick),
            static_cast<u32>(prior),static_cast<u32>(phase),Level().GetGameTime(),static_cast<float>(origin)};
        return se::first_wave_book().born(birth);
    }catch(...){return false;}
#else
    (void)serial;(void)tick;(void)origin;(void)prior;(void)phase;return false;
#endif
}
// Exact stock wave plane after its actual playing/move branch. Guest
// crossing is observed independently at its real solved native position,
// never the story actor z/1stwavehit flag or a predicted camera position.
inline int original_first_wave_observation(const char* manifest,double wave,double serial,double tick,double z,double power)noexcept{
    namespace se=managed_scripted_emission;namespace sr=original_surge_shelter;
    const auto unavailable=static_cast<int>(se::Result::unavailable);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        const auto whole=[](double n,double min,double max){return std::isfinite(n)&&n>=min&&n<=max&&std::floor(n)==n;};
        if(!whole(wave,1.,UINT32_MAX)||!whole(serial,1.,UINT32_MAX)||!whole(tick,0.,100000.)||
           !std::isfinite(z)||std::abs(z)>1000000.||double(static_cast<float>(z))!=z||power!=2.5||
           !exact_original_surge_callsite(original_surge_task::wave_plane_native_line,original_surge_task::wave_plane_update_line)||
           !original_surge_task::installed_config_exact()||original_surge_party_active()!=1)return unavailable;
        auto& book=se::first_wave_book();
        const se::WavePlane plane{{native::connection_epoch(),native::campaign_level(),native::ground_generation(),
            private_route_native::scene_serial(g_pGameLevel),se::native_load_serial()},static_cast<u32>(wave),static_cast<u32>(tick),
            Level().GetGameTime(),static_cast<float>(z)};
        if(!book.observe_plane(plane))return unavailable;
        return observe_original_surge_roster(manifest,0.,false,[&](int status,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,u64 step,float actual_z,const auto& source_current){
            if(!source_current())return unavailable;
            const se::WaveOwner owner{pose.member,lease.session(),pose.birth,step,pose.world,pose.native_client,pose.id};
            const auto cover=status==static_cast<int>(sr::Guest::outside)?se::WaveCover::outside:
                status==static_cast<int>(sr::Guest::unconditional)?se::WaveCover::unconditional:se::WaveCover::unknown;
            if(!book.observe_guest(owner,actual_z,cover))return unavailable;
            // Keep the entire canonical roster and this exact independent
            // stage/plane valid through the existing native mutation boundary.
            const auto current=[&]{return book.eligible(owner,plane)&&source_current();};
            if(!current())return unavailable;
            const auto& env=g_pGamePersistent->Environment();
            const auto roster=original_surge_task::fingerprint(std::string_view(manifest));
            const se::Pulse pulse{plane.world,static_cast<u32>(serial),0,env.CurrentWeatherName.c_str(),static_cast<float>(power),
                se::Kind::original_first_wave,roster,plane.game,plane.serial,owner.member};
            if(!se::valid(pulse))return unavailable;
            const auto result=native_guest_host_runtime::apply_scripted_emission(pulse,lease,pose,step,false,current);
            if(!book.settle(owner,plane,result)&&(result==se::Result::applied||result==se::Result::recovery)){
                // Actual effect may have crossed the irreversible native
                // boundary; never retry the one-shot on a lost stage ACK.
                se::first_wave_ledger().fault(pulse);
                party_rollback::managed_emission_fault(pulse.world.epoch,pulse.world.level,pulse.world.generation);
                return static_cast<int>(se::Result::recovery);
            }
            return static_cast<int>(result);
        });
    }catch(...){return unavailable;}
#else
    (void)manifest;(void)wave;(void)serial;(void)tick;(void)z;(void)power;return unavailable;
#endif
}
inline bool original_first_wave_end(double wave)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        // A genuine original end_surge may already have stopped WFX or the
        // socket may have dropped. Only that same native scene/load is
        // necessary for this inverse, never a new guest role admission.
        if(!std::isfinite(wave)||wave<1||wave>UINT32_MAX||std::floor(wave)!=wave||
           !exact_original_surge_callsite(original_surge_task::wave_end_native_line,original_surge_task::wave_end_update_line)||
           !g_pGameLevel||!Level().IsServer()||!Level().Server||!g_actor||g_actor->ID()!=0||Level().Objects.net_Find(0)!=g_actor)return false;
        namespace se=managed_scripted_emission;
        return se::first_wave_book().end(static_cast<u32>(wave),private_route_native::scene_serial(g_pGameLevel),se::native_load_serial());
    }catch(...){return false;}
#else
    (void)wave;return false;
#endif
}
// Independent second-wave witness from the exact original birth and
// playing plane. This does not execute the host's kill_actor/kill_all
// routines, replay NPC consequences or infer guest survival flags.
inline bool original_final_wave_birth(double serial,double tick,double origin,double prior,double phase)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        const auto whole=[](double n,double min,double max){return std::isfinite(n)&&n>=min&&n<=max&&std::floor(n)==n;};
        if(!whole(serial,1.,UINT32_MAX)||!whole(tick,0.,100000.)||!whole(prior,0.,167.)||!whole(phase,168.,170.)||
           !std::isfinite(origin)||std::abs(origin)>1000000.||double(static_cast<float>(origin))!=origin||
           !exact_original_surge_callsite(original_surge_task::final_birth_native_line,original_surge_task::final_birth_update_line)||
           !original_surge_task::installed_config_exact()||original_surge_party_active()!=1)return false;
        namespace se=managed_scripted_emission;
        const se::WaveBirth birth{{native::connection_epoch(),native::campaign_level(),native::ground_generation(),
            private_route_native::scene_serial(g_pGameLevel),se::native_load_serial()},static_cast<u32>(serial),static_cast<u32>(tick),
            static_cast<u32>(prior),static_cast<u32>(phase),Level().GetGameTime(),static_cast<float>(origin)};
        return se::final_wave_book().born(birth);
    }catch(...){return false;}
#else
    (void)serial;(void)tick;(void)origin;(void)prior;(void)phase;return false;
#endif
}
inline int original_final_wave_observation(const char* manifest,double wave,double tick,double z)noexcept{
    namespace se=managed_scripted_emission;namespace sr=original_surge_shelter;
    const auto unavailable=static_cast<int>(se::Result::unavailable);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        const auto whole=[](double n,double min,double max){return std::isfinite(n)&&n>=min&&n<=max&&std::floor(n)==n;};
        if(!whole(wave,1.,UINT32_MAX)||!whole(tick,0.,100000.)||!std::isfinite(z)||std::abs(z)>1000000.||
           double(static_cast<float>(z))!=z||
           !exact_original_surge_callsite(original_surge_task::final_plane_native_line,original_surge_task::final_plane_update_line)||
           !original_surge_task::installed_config_exact()||original_surge_party_active()!=1)return unavailable;
        auto& book=se::final_wave_book();
        const se::WavePlane plane{{native::connection_epoch(),native::campaign_level(),native::ground_generation(),
            private_route_native::scene_serial(g_pGameLevel),se::native_load_serial()},static_cast<u32>(wave),static_cast<u32>(tick),
            Level().GetGameTime(),static_cast<float>(z)};
        if(!book.observe_plane(plane))return unavailable;
        return observe_original_surge_roster(manifest,0.,false,[&](int status,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,u64 step,float actual_z,const auto& source_current){
            if(!source_current()||(status!=static_cast<int>(sr::Guest::outside)&&status!=static_cast<int>(sr::Guest::unconditional)&&
               status!=static_cast<int>(sr::Guest::conditional_unknown)))return unavailable;
            const se::WaveOwner owner{pose.member,lease.session(),pose.birth,step,pose.world,pose.native_client,pose.id};
            const auto cover=status==static_cast<int>(sr::Guest::outside)?se::WaveCover::outside:
                status==static_cast<int>(sr::Guest::unconditional)?se::WaveCover::unconditional:se::WaveCover::unknown;
            const auto decision=book.observe_guest(owner,actual_z,cover);
            if(decision==se::FinalWaveDecision::sheltered)return static_cast<int>(se::Result::sheltered);
            if(decision!=se::FinalWaveDecision::unresolved_survival)return unavailable;
            // The real crossing requires an original personal consequence
            // that cannot presently be evaluated on this native guest.
            // Persist the independent history fence BEFORE notifying the
            // current role; transport loss cannot permit a false save.
            se::unresolved_final_survival(plane.world.load);
            party_rollback::managed_emission_fault(plane.world.epoch,plane.world.level,plane.world.generation);
            return static_cast<int>(se::Result::recovery);
        });
    }catch(...){return unavailable;}
#else
    (void)manifest;(void)wave;(void)tick;(void)z;return unavailable;
#endif
}
inline bool original_final_wave_end(double wave)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!std::isfinite(wave)||wave<1||wave>UINT32_MAX||std::floor(wave)!=wave||
           !exact_original_surge_callsite(original_surge_task::final_end_native_line,original_surge_task::final_end_update_line)||
           !g_pGameLevel||!Level().IsServer()||!Level().Server||!g_actor||g_actor->ID()!=0||Level().Objects.net_Find(0)!=g_actor)return false;
        namespace se=managed_scripted_emission;
        return se::final_wave_book().end(static_cast<u32>(wave),private_route_native::scene_serial(g_pGameLevel),se::native_load_serial());
    }catch(...){return false;}
#else
    (void)wave;return false;
#endif
}
// Opt-in local modding hook for an authored emission manager's single
// known stock shelter and explicit direct health-loss pulse. Original
// retail scripts are not replaced or intercepted. The host script is solely
// responsible for its own actual actor effect and true pulse timing.
inline int scripted_emission_health_pulse(double restrictor,double serial,double loss) noexcept{
    namespace se=managed_scripted_emission;
    const auto unavailable=static_cast<int>(se::Result::unavailable);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!std::isfinite(restrictor)||restrictor<1||restrictor>=UINT16_MAX||std::floor(restrictor)!=restrictor||
           !std::isfinite(serial)||serial<1||serial>UINT32_MAX||std::floor(serial)!=serial||
           !std::isfinite(loss)||loss<=0||loss>1||!native::is_host()||!native::shared_campaign()||!native::session_ready()||
           !g_pGameLevel||!Level().bReady||!g_pGamePersistent||!g_actor||g_actor->ID()!=0||!g_actor->g_Alive()||g_actor->getDestroy()||
           Level().Objects.net_Find(0)!=g_actor||Level().CurrentEntity()!=g_actor||Level().CurrentControlEntity()!=g_actor||
           Device.Paused()||g_bRendering||runtime::campaign_actions_blocked()||native::ordinary_host_pending()||checkpoints::travel_active())return unavailable;
        const auto* scene=g_pGameLevel;auto* story=g_actor;auto& env=g_pGamePersistent->Environment();
        if(!env.bWFX||!env.CurrentWeather||!env.Current[0]||!env.Current[1]||env.CurrentWeatherName.empty()||
           !std::isfinite(env.wfx_time)||env.wfx_time<=0.f||env.wfx_time>86400.f)return unavailable;
        const auto source=environment_native::read_shelter_target();auto* target=source.target;
        if(source.guide.phase!=ShelterPhase::target||!target||target->ID()!=restrictor||!owned(*target))return unavailable;
        const se::Pulse pulse{{native::connection_epoch(),native::campaign_level(),native::ground_generation(),
            private_route_native::scene_serial(scene),se::native_load_serial()},
            static_cast<std::uint32_t>(serial),static_cast<std::uint16_t>(restrictor),env.CurrentWeatherName.c_str(),static_cast<float>(loss)};
        if(!se::valid(pulse))return unavailable;
        // Observe the actual live WFX, not the presentation cache or an
        // inferred host health change. The descriptor/shape are borrowed
        // only on this synchronous local owner-thread stack.
        const auto* weather=env.CurrentWeather;const auto* first=env.Current[0];const auto* second=env.Current[1];const auto remaining=env.wfx_time;
        auto source_current=[&]{
            if(g_pGameLevel!=scene||g_actor!=story||!g_actor->g_Alive()||g_actor->getDestroy()||
               Level().Objects.net_Find(0)!=story||Level().CurrentEntity()!=story||Level().CurrentControlEntity()!=story||
               runtime::campaign_actions_blocked()||native::ordinary_host_pending()||checkpoints::travel_active()||Device.Paused()||g_bRendering||
               !g_pGamePersistent||&g_pGamePersistent->Environment()!=&env||!env.bWFX||env.CurrentWeather!=weather||env.Current[0]!=first||
               env.Current[1]!=second||env.wfx_time!=remaining||env.CurrentWeatherName.empty()||pulse.effect!=env.CurrentWeatherName.c_str()||
               native::connection_epoch()!=pulse.world.epoch||native::campaign_level()!=pulse.world.level||native::ground_generation()!=pulse.world.generation||
               private_route_native::scene_serial(scene)!=pulse.world.scene||se::native_load_serial()!=pulse.world.load)return false;
            const auto checked=environment_native::read_shelter_target();
            return checked.target==target&&checked.guide==source.guide&&owned(*target);
        };
        if(!source_current())return unavailable;
        if(const auto replay=se::ledger().replay(pulse))return static_cast<int>(*replay);
        std::optional<observer_control::Lease> lease;std::optional<native_guest_actor::Observation> observed;
        std::uint64_t step{};bool inside=false;
        const bool current=native_guest_host_runtime::visit_single_managed_party([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& exact,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(!source_current()||!exact.alive()||&guest==story||!guest.g_Alive()||guest.getDestroy()||guest.ID()!=pose.id||entity.ID!=pose.id||
               !solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr)return;
            const auto pos=shelter_position(guest.Position().x,guest.Position().y,guest.Position().z);
            if(!pos||*pos!=pose.body.position)return;
            Fsphere point;point.P=guest.Position();point.R=EPS_L;
            inside=target->inside(point);if(!source_current())return;
            lease=exact;observed=pose;step=solved.step;
        });
        if(!current||!lease||!observed||!step||!source_current())return unavailable;
        return static_cast<int>(native_guest_host_runtime::apply_scripted_emission(pulse,*lease,*observed,step,inside,source_current));
    }catch(...){return unavailable;}
#else
    (void)restrictor;(void)serial;(void)loss;return unavailable;
#endif
}
inline void refresh_owner_frame() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        native::clear_native_shelter_contacts();
        if(!native::is_host()||!native::shared_campaign()||!native::capture_native_atmosphere()||!g_pGameLevel||!Level().bReady||!g_actor||
           !g_actor->g_Alive()||g_actor->getDestroy()||Level().CurrentEntity()!=g_actor||Level().CurrentControlEntity()!=g_actor||Device.Paused()||
           g_bRendering||runtime::campaign_actions_blocked()||native::ordinary_host_pending()||checkpoints::travel_active())return;
        const auto& cache=environment_native::session();
        if(!cache.accepted||cache.epoch!=native::connection_epoch()||cache.level!=native::campaign_level()||cache.accepted->shelter.phase!=ShelterPhase::target)return;
        const auto expected=cache.accepted->shelter;
        // Synchronous exact live native body, never camera, story actor or a
        // client's claimed position. Restrictor is borrowed only here.
        const bool current=native_guest_host_runtime::visit_managed_attention([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(&guest==g_actor||!guest.g_Alive()||guest.ID()!=pose.id||entity.ID!=pose.id||!solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr)return;
            const auto resolved=environment_native::read_shelter_target();auto* target=resolved.target;
            if(!target||!(resolved.guide==expected)||!owned(*target))return;
            const auto point=shelter_position(guest.Position().x,guest.Position().y,guest.Position().z);
            if(!point||*point!=pose.body.position)return;
            // Exactly the stock CScriptGameObject::inside(position) geometry
            // (default EPS_L), not its script execution nor a safety check.
            Fsphere sphere;sphere.P=guest.Position();sphere.R=EPS_L;
            const bool inside=target->inside(sphere);
            if(!owned(*target))return;
            (void)native::observe_native_shelter_contact(lease,pose,solved.step,expected,inside);
        });
        if(!current)native::clear_native_shelter_contacts();
    }catch(...){native::clear_native_shelter_contacts();}
#endif
}
}
