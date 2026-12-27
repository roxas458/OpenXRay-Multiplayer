#pragma once
#include "cop_world_supply_script.hpp"
#include "script_binder_object.h"
#include "script_game_object.h"
#include "managed_world_drop.hpp"
#include "stock_level_condition_native.hpp"
#include "stock_alife_info_binding_native.hpp"
#include "stock_quest_witness.hpp"
#include "Actor.h"
#include "Level.h"
#include "xrServer.h"
#include "alife_simulator.h"
#include "alife_graph_registry.h"
#include "alife_level_registry.h"
#include "alife_object_registry.h"
#include "alife_registry_container.h"
#include "alife_registry_wrappers.h"
#include <set>

// Original CoP uses a native CGraviArtefact AND a Lua frontend binder.
// Keep ordinary loose items eligible only after proving the actual loaded
// binder's removal path, exact db ownership and no story/treasure/anomaly
// bookkeeping. Never invoke the original actor's on_item_take callback.
namespace oxrmp::ground_native::cop_medusa {
using namespace cop_supply;
inline constexpr Pin inputs[]={
    {"bind_artefact.script",2196,UINT64_C(0x9a34042ffb86c2d),{{0x94,0xe3,0x89,0x89,0xa1,0x4b,0x97,0x65,0xa1,0xd0,0xf0,0x49,0xe3,0x1e,0xbb,0xcf,0x25,0x83,0xbc,0x60}}},
    {"db.script",2339,UINT64_C(0x88a2e30ae85d8477),{{0x53,0x39,0x46,0xd8,0x74,0x18,0x76,0x77,0xc5,0xf4,0x8a,0xcc,0x38,0xeb,0xda,0xdd,0xe3,0xfc,0xa2,0xee}}},
    {"bind_anomaly_zone.script",16065,UINT64_C(0x6ede728b78384451),{{0xc8,0xaa,0xce,0xd6,0x26,0xfe,0xe4,0x59,0x02,0xd3,0x2f,0x8d,0x21,0xa1,0xff,0xe7,0x0a,0xc7,0x80,0xb3}}},
    {"treasure_manager.script",9216,UINT64_C(0xbe6768282aacf28d),{{0xc3,0x33,0x0d,0x34,0xf6,0xfc,0x9e,0x4d,0x15,0xb1,0x07,0xc8,0xba,0x00,0xd4,0x36,0xaa,0xe8,0x4d,0x4c}}},
};
struct Original {cop_supply::Expected story;std::array<Bytes,3> codes;};
inline std::optional<Original> installed()noexcept{
    try{
        const auto story=cop_supply::installed();if(!story)return {};
        std::array<std::string,4> source;
        for(std::size_t n=0;n<source.size();++n){
            const auto& pin=inputs[n];string_path file{};
            if(!FS.update_path(file,"$game_scripts$",pin.name,false))return {};
            const auto* desc=FS.GetFileDesc(file);if(!desc||desc->size_real!=pin.length||!desc->size_compressed)return {};
            struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
            if(!in.p||in.p->length()!=pin.length||!in.p->pointer())return {};
            const auto* bytes=static_cast<const u8*>(in.p->pointer());std::uint64_t digest=UINT64_C(14695981039346656037);
            for(std::size_t i=0;i<pin.length;++i){digest^=bytes[i];digest*=UINT64_C(1099511628211);}
            if(digest!=pin.stamp||crypto::xr_sha1::calculate(bytes,static_cast<u32>(pin.length))!=pin.sha)return {};
            source[n].assign(reinterpret_cast<const char*>(bytes),pin.length);
        }
        // Only exact bodies sliced from the installed original, never the
        // original game module or its function bodies executed in our VM.
        struct Slice{unsigned file;std::size_t begin,end;const char* prefix;unsigned captures;};
        constexpr Slice slices[]={
            {0,2131,2196,"return function(self,server_object)",0},
            {1,1317,1351,"return function(obj)",0},
            {3,9070,9214,"local treasure_manager;return function()",1}
        };
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};Original result{*story,{}};
        for(unsigned n=0;n<3;++n){
            const auto& item=slices[n];const auto& text=source[item.file];
            if(item.begin>=item.end||item.end>text.size()||item.end-item.begin>512)return {};
            const auto body=std::string(item.prefix)+text.substr(item.begin,item.end-item.begin);
            lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,body.data(),body.size(),"=oxrmp_medusa_shape")||lua_pcall(scratch.vm,0,1,0))return {};
            const auto value=code(scratch.vm,1,item.captures);if(!value)return {};
            result.codes[n]=*value;
        }
        return result;
    }catch(...){return {};}
}
inline bool exact_code(lua_State* vm,int fn,const Original& expected,unsigned which){
    const auto value=code(vm,fn,which==2?1:0);return value&&*value==expected.codes[which];
}
inline bool absent_id(lua_State* vm,int fields,const char* key,u16 id){
    if(!raw_member(vm,fields,key)||!plain(vm,lua_gettop(vm)))return false;
    lua_pushinteger(vm,id);lua_rawget(vm,-2);const bool absent=lua_isnil(vm,-1);lua_pop(vm,2);return absent;
}
inline bool story_absent(lua_State* vm,u16 id,const Original& expected){
    const auto* cls=klass(vm,"story_objects","story_objects_registry");
    if(!cls||!module(vm,"story_objects")||!raw_member(vm,lua_gettop(vm),"get_story_objects_registry"))return false;
    const int getter=lua_gettop(vm);
    if(!original(vm,getter,expected.story,3)||!environment(vm,getter,"story_objects"))return false;
    lua_settop(vm,getter);const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"story_obj_registry")||!exact_instance(vm,lua_gettop(vm),cls,"story_objects_registry")||
       lua_getupvalue(vm,getter,2))return false;
    lua_getfenv(vm,lua_gettop(vm));const int fields=lua_gettop(vm);
    if(!absent_id(vm,fields,"story_id_by_id",id)||!raw_member(vm,fields,"id_by_story_id")||!plain(vm,lua_gettop(vm)))return false;
    const int by_story=lua_gettop(vm);unsigned count=0;lua_pushnil(vm);
    while(lua_next(vm,by_story)){
        if(++count>65534||lua_type(vm,-2)!=LUA_TSTRING||lua_type(vm,-1)!=LUA_TNUMBER)return false;
        const auto row=lua_tonumber(vm,-1);if(!std::isfinite(row)||row<0||row>=UINT16_MAX||row!=std::floor(row)||row==id)return false;
        lua_pop(vm,1);
    }
    return true;
}
inline bool treasure_absent(lua_State* vm,u16 id,const Original& expected){
    const auto* cls=klass(vm,"treasure_manager","CTreasureManager");
    if(!cls||!module(vm,"treasure_manager")||!raw_member(vm,lua_gettop(vm),"get_treasure_manager"))return false;
    const int getter=lua_gettop(vm);
    if(!exact_code(vm,getter,expected,2)||!environment(vm,getter,"treasure_manager"))return false;
    lua_settop(vm,getter);const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"treasure_manager")||!exact_instance(vm,lua_gettop(vm),cls,"CTreasureManager")||
       lua_getupvalue(vm,getter,2))return false;
    lua_getfenv(vm,lua_gettop(vm));return absent_id(vm,lua_gettop(vm),"items_from_secrets",id);
}
inline bool anomaly_absent(lua_State* vm,u16 id){
    if(!module(vm,"bind_anomaly_zone"))return false;
    const int fields=lua_gettop(vm);
    return absent_id(vm,fields,"artefact_ways_by_id",id)&&absent_id(vm,fields,"artefact_points_by_id",id)&&
        absent_id(vm,fields,"parent_zones_by_artefact_id",id);
}
inline bool native_cleanup(lua_State* vm,int userdata,const Original& expected){
    const auto* instance=luabind::detail::get_instance(vm,userdata);
    if(!instance||instance->crep()->bases().size()!=1)return false;
    const auto* base=instance->crep()->bases().front().base;
    if(!base||base->get_class_type()!=luabind::detail::class_rep::cpp_class||!base->name()||std::strcmp(base->name(),"object_binder"))return false;
    if(!member(vm,userdata,"net_destroy"))return false;const int destroy=lua_gettop(vm);
    if(!exact_code(vm,destroy,expected,0)||!environment(vm,destroy,"bind_artefact")||!resolve(vm,destroy,"object_binder")||
       lua_touserdata(vm,-1)!=base)return false;
    base->get_table(vm);
    if(!raw_member(vm,lua_gettop(vm),"net_destroy")||!lua_iscfunction(vm,-1)||!luabind::detail::is_luabind_function(vm,-1))return false;
    // The original method uses the native bound 'object' property, not an
    // inserted per-instance Lua field. Its resolved property must be the
    // exact native base property, with the original luabind property tag.
    base->get_table(vm);if(!raw_member(vm,lua_gettop(vm),"object")||lua_tocfunction(vm,-1)!=&luabind::detail::property_tag)return false;
    const int property=lua_gettop(vm);
    if(!member(vm,userdata,"object")||!lua_rawequal(vm,property,-1))return false;
    if(!resolve(vm,destroy,"db"))return false;const int actual_db=lua_gettop(vm);
    if(!module(vm,"db")||!lua_rawequal(vm,actual_db,-1)||!raw_member(vm,actual_db,"del_obj"))return false;
    const int del=lua_gettop(vm);return exact_code(vm,del,expected,1)&&environment(vm,del,"db");
}
inline bool storage(lua_State* vm,u16 id,const CScriptGameObject* owner){
    if(!module(vm,"db")||!raw_member(vm,lua_gettop(vm),"storage")||!plain(vm,lua_gettop(vm)))return false;
    lua_pushinteger(vm,id);lua_rawget(vm,-2);
    if(!owner)return lua_isnil(vm,-1);
    const int row=lua_gettop(vm);if(!plain(vm,row))return false;
    unsigned count=0;lua_pushnil(vm);
    while(lua_next(vm,row)){
        if(++count!=1||lua_type(vm,-2)!=LUA_TSTRING||std::strcmp(lua_tostring(vm,-2),"object"))return false;
        if(lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(luabind::detail::object_rep))return false;
        const auto* entry=luabind::detail::get_instance(vm,lua_gettop(vm));
        if(!entry||entry->get_instance(luabind::detail::registered_class<CScriptGameObject>::id).first!=owner)return false;
        lua_pop(vm,1);
    }
    return count==1;
}
struct Query {u16 id{};CGameObject* object{};const Original* expected{};bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Query*>(lua_touserdata(vm,1));
    if(!out||!out->expected||!out->id||out->id==UINT16_MAX||!lua_checkstack(vm,96))return 0;
    if(out->object){
        auto* binder=out->object->GetScriptBinderObject();
        if(!binder||!binder->m_object||&binder->m_object->object()!=out->object||out->object->ID()!=out->id)return 0;
        const auto* cls=klass(vm,"bind_artefact","artefact_binder");
        if(!cls||!luabind::get_back_reference(vm,binder)||!exact_instance(vm,lua_gettop(vm),cls,"artefact_binder")||
           !native_cleanup(vm,lua_gettop(vm),*out->expected))return 0;
        lua_settop(vm,1);if(!storage(vm,out->id,binder->m_object))return 0;
    }else if(!storage(vm,out->id,nullptr))return 0;
    lua_settop(vm,1);if(!anomaly_absent(vm,out->id))return 0;
    lua_settop(vm,1);if(!story_absent(vm,out->id,*out->expected))return 0;
    lua_settop(vm,1);if(!treasure_absent(vm,out->id,*out->expected))return 0;
    out->ok=true;return 0;
}
inline bool ordinary(u16 id,CGameObject* object)noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        const auto expected=installed();if(!expected)return false;
        Query out{id,object,&*expected,false};const int top=lua_gettop(vm);
        const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);const auto result=lua_cpcall(vm,inspect,&out);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !result&&out.ok;
    }catch(...){return false;}
}

// Anomaly-owned artefacts are not ordinary loose objects. The actual original
// binder owns their path/point rows and counted population until stock take.
// This closed lane reproduces only the exact original removal bookkeeping,
// in the exact original finite PDA branch without map writes. Preserve
// the real scanner flags, do not invoke actor0's pickup/statistics callback.
namespace wp=managed_supply::world_pickup;
using PdaRows=std::array<std::array<std::string,4>,5>;
struct PdaTable { PdaRows values;std::array<int,5> indexes{};std::array<const void*,5> owners{};std::uint8_t enabled{}; };
inline std::optional<PdaTable> read_pda_table(lua_State*,int);
struct AnomalyOriginal{Original ordinary;std::array<Bytes,3> codes;PdaRows pda_rows;};
inline constexpr Pin pda_input{"pda.script",12588,UINT64_C(0xe235710ca756d20),{{0xe8,0xdb,0xe6,0x84,0xe2,0xd5,0x0f,0xd8,0x3e,0x2c,0x5a,0x64,0xf2,0x6c,0x70,0xca,0x3d,0x3d,0x04,0x15}}};
inline std::optional<std::string> anomaly_slice(const Pin& pin,unsigned begin,unsigned end){
    if(begin>=end||end>pin.length||end-begin>1200||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
    string_path file{};if(!FS.update_path(file,"$game_scripts$",pin.name,false))return {};
    const auto* desc=FS.GetFileDesc(file);if(!desc||desc->size_real!=pin.length||!desc->size_compressed)return {};
    struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
    if(!in.p||in.p->length()!=pin.length||!in.p->pointer())return {};
    const auto* bytes=static_cast<const u8*>(in.p->pointer());u64 digest=UINT64_C(14695981039346656037);
    for(std::size_t n=0;n<pin.length;++n){digest^=bytes[n];digest*=UINT64_C(1099511628211);}
    if(digest!=pin.stamp||crypto::xr_sha1::calculate(bytes,static_cast<u32>(pin.length))!=pin.sha)return {};
    return std::string(reinterpret_cast<const char*>(bytes+begin),end-begin);
}
inline std::optional<AnomalyOriginal> anomaly_installed()noexcept{
    try{
        const auto ordinary=cop_medusa::installed();if(!ordinary)return {};
        // Precise local source ranges of the installed originals. No retail
        // function body is shipped or executed. Compile three lone leaves.
        const auto take=anomaly_slice(inputs[2],13160,13478);
        const auto pda=anomaly_slice(pda_input,11444,12586);
        const auto info=anomaly_slice(cop_supply::inputs[3],4703,4783);
        const auto literal=anomaly_slice(pda_input,8885,9595);
        if(!take||!pda||!info||!literal)return {};
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};AnomalyOriginal out{*ordinary,{}, {}};
        const std::array<std::string,3> bodies{{"return function(self,obj)"+*take,"local change_objects_tbl;return function()"+*pda,"local aa;return function(info_id)"+*info}};
        for(unsigned n=0;n<bodies.size();++n){lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,bodies[n].data(),bodies[n].size(),"=oxrmp_anomaly_take_shape")||lua_pcall(scratch.vm,0,1,0))return {};
            const auto leaf=code(scratch.vm,1,n?1:0);if(!leaf)return {};out.codes[n]=*leaf;}
        // The exact original literal contains five rows of strings and
        // false flags. In the isolated VM only this data constructor runs.
        lua_settop(scratch.vm,0);const auto data=std::string("return ")+*literal;
        if(luaL_loadbuffer(scratch.vm,data.data(),data.size(),"=oxrmp_pda_rows")||lua_pcall(scratch.vm,0,1,0))return {};
        const auto table=read_pda_table(scratch.vm,1);if(!table||table->enabled)return {};out.pda_rows=table->values;
        return out;
    }catch(...){return {};}
}
inline bool exact_anomaly_code(lua_State* vm,int fn,const AnomalyOriginal& source,unsigned which){
    const auto actual=code(vm,fn,which?1:0);return actual&&*actual==source.codes[which];
}
inline std::optional<unsigned> exact_uint(lua_State* vm,int at,unsigned max){
    if(lua_type(vm,at)!=LUA_TNUMBER)return {};const auto n=lua_tonumber(vm,at);
    return std::isfinite(n)&&n>=0&&n<=max&&n==std::floor(n)?std::optional<unsigned>(unsigned(n)):std::nullopt;
}
inline std::optional<std::string> exact_way(lua_State* vm,int at){
    if(lua_type(vm,at)!=LUA_TSTRING)return {};std::size_t size{};const auto* raw=lua_tolstring(vm,at,&size);
    if(!raw||!size||size>128||std::memchr(raw,0,size))return {};return std::string(raw,size);
}
inline int exact_table(lua_State* vm,int fields,const char* key){
    return raw_member(vm,fields,key)&&plain(vm,lua_gettop(vm))?lua_gettop(vm):0;
}
inline int row(lua_State* vm,int table,u16 id){lua_pushinteger(vm,id);lua_rawget(vm,table);return lua_gettop(vm);}
inline bool absent(lua_State* vm,int table,u16 id){const bool empty=lua_isnil(vm,row(vm,table,id));lua_pop(vm,1);return empty;}
inline void erase(lua_State* vm,int table,u16 id){lua_pushinteger(vm,id);lua_pushnil(vm);lua_rawset(vm,table);}
inline std::optional<PdaTable> read_pda_table(lua_State* vm,int table){
    if(!plain(vm,table)||!lua_checkstack(vm,48))return {};
    constexpr std::array<const char*,4> keys{{"target","hint","zone","group"}};
    std::uint8_t seen=0;lua_pushnil(vm);while(lua_next(vm,table)){
        const auto at=exact_uint(vm,lua_gettop(vm)-1,5);if(!at||!*at||!plain(vm,lua_gettop(vm))||(seen&(1u<<(*at-1))))return {};
        seen|=std::uint8_t(1u<<(*at-1));lua_pop(vm,1);}
    if(seen!=31)return {};PdaTable result;
    for(unsigned n=0;n<5;++n){lua_rawgeti(vm,table,int(n+1));const int fields=lua_gettop(vm);
        if(!plain(vm,fields))return {};result.indexes[n]=fields;result.owners[n]=lua_topointer(vm,fields);
        unsigned count=0;lua_pushnil(vm);while(lua_next(vm,fields)){
            if(++count>5||lua_type(vm,-2)!=LUA_TSTRING)return {};const auto* key=lua_tostring(vm,-2);
            if(!key||(std::strcmp(key,"enabled")&&std::none_of(keys.begin(),keys.end(),[&](const auto* k){return !std::strcmp(key,k);})))return {};
            lua_pop(vm,1);}
        if(count!=5)return {};
        for(unsigned k=0;k<keys.size();++k){if(!raw_member(vm,fields,keys[k]))return {};const auto v=exact_way(vm,lua_gettop(vm));if(!v)return {};
            result.values[n][k]=*v;lua_pop(vm,1);}
        if(!raw_member(vm,fields,"enabled")||!lua_isboolean(vm,-1))return {};
        if(lua_toboolean(vm,-1))result.enabled|=std::uint8_t(1u<<n);lua_pop(vm,1);
    }
    return result;
}
struct PdaStory { wp::PdaLevel level{};bool reward{};std::uint8_t placed{}; };
inline std::optional<PdaStory> scanner_story(const PdaRows& rows)noexcept{
    try{
        if(!CallOfPripyatMode||ShadowOfChernobylMode||ClearSkyMode||!g_actor||g_actor!=Actor()||g_actor->ID()!=0||!g_actor->getReady()||g_actor->getDestroy()||!g_actor->g_Alive()||
           !g_actor->m_known_info_registry||!g_ai_space||!ai().get_alife()||!ai().alife().initialized()||!Level().Server)return {};
        const auto& sim=ai().alife();const auto* entity=sim.graph().actor();const auto* host=Level().Server->GetServerClient();
        if(!entity||entity->ID!=0||!host||entity->owner!=host||host->owner!=entity||host->ID.value()!=1||!host->flags.bLocal||!host->flags.bConnected||Level().Server->ID_to_client(host->ID)!=host||
           Level().Server->ID_to_entity(0)!=entity||sim.objects().object(0,true)!=entity||Level().Objects.net_Find(0)!=g_actor)return {};
        const auto& registry=sim.registry(static_cast<CInfoPortionRegistry*>(nullptr));
        const auto* canonical=stock_quest::owner_rows(registry);const auto* installed=g_actor->m_known_info_registry->registry().objects_ptr();
        if(canonical!=installed||(canonical&&canonical->size()>8192))return {};
        std::set<std::string> seen;PdaStory story;
        if(canonical)for(const auto& item:*canonical){const auto* flag=item.info_id.c_str();if(!flag||!*flag||std::strlen(flag)>128||!seen.insert(flag).second)return {};
            if(!std::strcmp(flag,"jup_b32_scanner_reward"))story.reward=true;
            for(unsigned n=0;n<rows.size();++n)if(rows[n][3]==flag)story.placed|=std::uint8_t(1u<<n);}
        const auto* level=Level().name().c_str();if(!level)return {};
        if(!std::strcmp(level,"zaton"))story.level=wp::PdaLevel::zaton;
        else if(!std::strcmp(level,"jupiter"))story.level=wp::PdaLevel::jupiter;
        else if(!std::strcmp(level,"pripyat"))story.level=wp::PdaLevel::pripyat;
        else return {};
        return story;
    }catch(...){return {};}
}
struct PdaLive { wp::AnomalyPda state;std::array<int,5> rows; };
inline std::optional<PdaLive> pda_projection(lua_State* vm,int method,const AnomalyOriginal& original){
    const auto story=scanner_story(original.pda_rows);
    if(!story||!resolve(vm,method,"pda"))return {};const int module_index=lua_gettop(vm);
    if(!module(vm,"pda")||!lua_rawequal(vm,module_index,-1)||!raw_member(vm,module_index,"change_anomalies_names"))return {};
    const int pda=lua_gettop(vm);if(!exact_anomaly_code(vm,pda,original,1)||!environment(vm,pda,"pda")||!resolve(vm,pda,"has_alife_info"))return {};
    const int helper=lua_gettop(vm);if(!exact_anomaly_code(vm,helper,original,2)||!environment(vm,helper,nullptr))return {};
    const auto* up=lua_getupvalue(vm,helper,1);
    if(!up||std::strcmp(up,"aa")||!stock_alife_condition::binding::exact_binding(vm,lua_gettop(vm),ai().get_alife())||lua_getupvalue(vm,helper,2))return {};
    lua_settop(vm,pda);const auto* pda_up=lua_getupvalue(vm,pda,1);const int rows=lua_gettop(vm);
    if(!pda_up||std::strcmp(pda_up,"change_objects_tbl")||!plain(vm,rows)||lua_getupvalue(vm,pda,2))return {};
    const auto actual=read_pda_table(vm,rows);if(!actual||actual->values!=original.pda_rows)return {};
    const int top=lua_gettop(vm);if(!resolve(vm,pda,"level"))return {};const int level=lua_gettop(vm);
    namespace names=stock_level_condition::detail;
    const auto& registered=names::registered;if(registered.vm!=vm||!names::rooted(vm,level,1)||!raw_member(vm,level,"name"))return {};
    const int name=lua_gettop(vm);if(!names::rooted(vm,name,2)||lua_tocfunction(vm,name)!=registered.function)return {};
    for(unsigned n=1;n<=registered.upvalues;++n){if(!lua_getupvalue(vm,name,int(n))||!names::rooted(vm,lua_gettop(vm),int(2+n)))return {};lua_pop(vm,1);}
    if(lua_getupvalue(vm,name,int(registered.upvalues+1)))return {};
    lua_settop(vm,top);
    const auto enabled=actual->enabled,desired=std::uint8_t(enabled|(story->reward?story->placed:0u));
    // In Jupiter the original second loop changes map spots only if an
    // enabled scanner row exists. Those actual marker writes remain fenced.
    // Outside Jupiter it returns immediately after the finite flag updates.
    wp::AnomalyPda state{lua_topointer(vm,rows),actual->owners,story->level,story->reward,story->placed,enabled,desired};
    return wp::valid(state)?std::optional<PdaLive>(PdaLive{state,actual->indexes}):std::nullopt;
}
enum class AnomalyPhase{observe,take,after_take,finish};
struct AnomalyQuery{
    u16 id{};CGameObject* object{};const AnomalyOriginal* original{};const wp::AnomalySource* prior{};
    AnomalyPhase phase{};wp::AnomalySource result;bool ok{};
};
inline int inspect_anomaly(lua_State* vm){
    auto* out=static_cast<AnomalyQuery*>(lua_touserdata(vm,1));
    if(!out||!out->original||!out->id||out->id==UINT16_MAX||!lua_checkstack(vm,384)||!g_pGameLevel||!Level().Server||!g_ai_space||!ai().get_alife())return 0;
    const bool present=out->phase==AnomalyPhase::observe||out->phase==AnomalyPhase::take;
    if(out->object){auto* binder=out->object->GetScriptBinderObject();
        if(!binder||!binder->m_object||&binder->m_object->object()!=out->object||out->object->ID()!=out->id)return 0;
        const auto* cls=klass(vm,"bind_artefact","artefact_binder");
        if(!cls||!luabind::get_back_reference(vm,binder)||!exact_instance(vm,lua_gettop(vm),cls,"artefact_binder")||
           !native_cleanup(vm,lua_gettop(vm),out->original->ordinary))return 0;
        lua_settop(vm,1);if(!storage(vm,out->id,binder->m_object))return 0;
    }else if(present||!storage(vm,out->id,nullptr))return 0;
    lua_settop(vm,1);if(!story_absent(vm,out->id,out->original->ordinary))return 0;
    lua_settop(vm,1);if(!treasure_absent(vm,out->id,out->original->ordinary))return 0;
    lua_settop(vm,1);if(!module(vm,"bind_anomaly_zone"))return 0;const int mod=lua_gettop(vm);
    const int ways=exact_table(vm,mod,"artefact_ways_by_id"),points=exact_table(vm,mod,"artefact_points_by_id"),parents=exact_table(vm,mod,"parent_zones_by_artefact_id");
    if(!ways||!points||!parents)return 0;
    const int parent=row(vm,parents,out->id);const auto* cls=klass(vm,"bind_anomaly_zone","anomaly_zone_binder");
    if(!cls||!exact_instance(vm,parent,cls,"anomaly_zone_binder"))return 0;
    const auto* instance=luabind::detail::get_instance(vm,parent);
    auto* native=instance?static_cast<CScriptBinderObject*>(instance->get_instance(luabind::detail::registered_class<CScriptBinderObject>::id).first):nullptr;
    if(!native)return 0;
    // The global parent map may retain an old Lua userdata even after its
    // former stock zone unloads. Locate the actual live native binder by
    // pointer comparison BEFORE dereferencing its script or object pointer.
    auto& objects=Level().Objects;const auto total=objects.o_count();if(total>8192)return 0;
    CGameObject* zone_owner=nullptr;
    for(u32 n=0;n<total;++n){auto* candidate=smart_cast<CGameObject*>(objects.o_get_by_iterator(n));
        if(candidate&&candidate->GetScriptBinderObject()==native){if(zone_owner)return 0;zone_owner=candidate;}}
    if(!zone_owner||!native->m_object||&native->m_object->object()!=zone_owner||
       !luabind::get_back_reference(vm,native)||!lua_rawequal(vm,parent,-1))return 0;
    auto& zone=*zone_owner;const auto zone_id=zone.ID();auto& sim=ai().alife();auto* host=Level().Server->GetServerClient();
    auto* entity=dynamic_cast<CSE_ALifeObject*>(Level().Server->ID_to_entity(zone_id));
    if(!zone_id||zone_id==UINT16_MAX||zone_id==out->id||zone.GetScriptBinderObject()!=native||!zone.Local()||!zone.getReady()||!zone.is_spawned()||zone.getDestroy()||zone.object_removed()||
       Level().Objects.net_Find(zone_id)!=&zone||!host||!host->flags.bLocal||!host->flags.bConnected||host->ID.value()!=1||!entity||entity->owner!=host||
       entity->ID!=zone_id||!entity->m_bALifeControl||!entity->m_bOnline||entity->m_alife_simulator!=&sim||sim.objects().object(zone_id,true)!=entity||sim.graph().level().object(zone_id,true)!=entity)return 0;
    const int safe_top=lua_gettop(vm);if(!storage(vm,zone_id,native->m_object))return 0;
    lua_settop(vm,safe_top);const auto* zone_name=zone.cName().c_str();if(!zone_name||!*zone_name||std::strlen(zone_name)>128||!module(vm,"db"))return 0;
    const int db_table=exact_table(vm,lua_gettop(vm),"anomaly_by_name");if(!db_table||!raw_member(vm,db_table,zone_name)||!lua_rawequal(vm,parent,-1))return 0;
    lua_settop(vm,safe_top);lua_getfenv(vm,parent);const int fields=lua_gettop(vm);
    if(!lua_istable(vm,fields)||!lua_getmetatable(vm,fields))return 0;instance->crep()->get_table(vm);
    if(!lua_rawequal(vm,-1,-2))return 0;lua_pop(vm,2);
    const int local_ways=exact_table(vm,fields,"artefact_ways_by_id"),local_points=exact_table(vm,fields,"artefact_points_by_id");
    if(!local_ways||!local_points||!raw_member(vm,fields,"spawned_count"))return 0;
    const auto count=exact_uint(vm,lua_gettop(vm),64);lua_pop(vm,1);if(!count)return 0;
    if(!raw_member(vm,fields,"disabled")||!lua_isboolean(vm,-1)||lua_toboolean(vm,-1))return 0;lua_pop(vm,1);
    if(!raw_member(vm,fields,"turned_off")||!lua_isboolean(vm,-1)||lua_toboolean(vm,-1))return 0;lua_pop(vm,1);
    if(!member(vm,parent,"on_artefact_take"))return 0;const int take=lua_gettop(vm);
    if(!exact_anomaly_code(vm,take,*out->original,0)||!environment(vm,take,"bind_anomaly_zone"))return 0;
    lua_settop(vm,local_points);
    wp::AnomalySource source{vm,&zone,static_cast<const CSE_Abstract*>(entity),native,lua_topointer(vm,ways),lua_topointer(vm,points),lua_topointer(vm,parents),
        lua_topointer(vm,fields),lua_topointer(vm,local_ways),lua_topointer(vm,local_points),zone_id,zone.spawn_time(),{}};
    // Compare the entire original zone roster to both global maps and real
    // ALife artefact objects. No phantom count or stale path entry qualifies.
    lua_pushnil(vm);while(lua_next(vm,local_ways)){
        if(source.roster.size()>=64)return 0;const auto id=exact_uint(vm,lua_gettop(vm)-1,UINT16_MAX-1);
        const auto way=exact_way(vm,lua_gettop(vm));if(!id||!*id||!way)return 0;const auto art_id=u16(*id);const int top=lua_gettop(vm);
        const auto point=exact_uint(vm,row(vm,local_points,art_id),255);const auto global_way=exact_way(vm,row(vm,ways,art_id));
        const auto global_point=exact_uint(vm,row(vm,points,art_id),255);row(vm,parents,art_id);
        auto* art=dynamic_cast<CSE_ALifeItemArtefact*>(sim.objects().object(art_id,true));
        if(!point||global_way!=way||global_point!=point||!lua_rawequal(vm,parent,-1)||!art||art->ID!=art_id||
           !art->m_bALifeControl||art->m_alife_simulator!=&sim||art->ID_Parent!=UINT16_MAX)return 0;
        source.roster.push_back({art_id,std::uint8_t(*point),*way});lua_settop(vm,top);lua_pop(vm,1);
    }
    std::sort(source.roster.begin(),source.roster.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    if(source.roster.size()!=*count||!wp::valid(source,present?out->id:0))return 0;
    const auto has=[&](u16 id){return std::any_of(source.roster.begin(),source.roster.end(),[&](const auto& a){return a.id==id;});};
    unsigned seen=0;lua_pushnil(vm);while(lua_next(vm,local_points)){
        const auto id=exact_uint(vm,lua_gettop(vm)-1,UINT16_MAX-1);if(!id||!*id||!has(u16(*id))||++seen>*count)return 0;lua_pop(vm,1);}
    if(seen!=*count)return 0;
    // Original stock take intentionally retains a parent reference for its
    // surviving public inventory ID. Stale parent-only entries are legal;
    // a global path/point owned by this zone but omitted locally is NOT.
    seen=0;lua_pushnil(vm);while(lua_next(vm,parents)){
        if(++seen>65534)return 0;
        if(lua_rawequal(vm,parent,-1)){const auto id=exact_uint(vm,lua_gettop(vm)-1,UINT16_MAX-1);if(!id||!*id)return 0;
            const bool w=absent(vm,ways,u16(*id)),p=absent(vm,points,u16(*id));if(w!=p||(!w&&!has(u16(*id)))||(w&&has(u16(*id))))return 0;}
        lua_pop(vm,1);
    }
    if(present!=has(out->id)||(!present&&(!absent(vm,ways,out->id)||!absent(vm,points,out->id)||!absent(vm,local_ways,out->id)||!absent(vm,local_points,out->id))))return 0;
    if(out->prior&&!source.same_owner(*out->prior))return 0;
    std::optional<PdaLive> pda;
    if(out->phase!=AnomalyPhase::finish){
        if(!member(vm,parent,"on_artefact_take"))return 0;const int fn=lua_gettop(vm);
        if(!exact_anomaly_code(vm,fn,*out->original,0)||!environment(vm,fn,"bind_anomaly_zone"))return 0;
        pda=pda_projection(vm,fn,*out->original);if(!pda)return 0;source.pda=pda->state;
        if(out->phase==AnomalyPhase::after_take&&(!out->prior||!out->prior->pda||!source.pda->same_layout(*out->prior->pda)||
           source.pda->enabled!=out->prior->pda->desired||source.pda->desired!=out->prior->pda->desired))return 0;
    }
    if(out->phase==AnomalyPhase::take){
        if(!out->prior||source.roster!=out->prior->roster||!present||!*count||!pda||!(source.pda==out->prior->pda))return 0;
        // Same original on_artefact_take writes, after exact loaded method
        // and finite PDA flag-only branch are proved. Existing keys only, no Lua hooks
        // or actor-zero quest/statistics callback. One pickup journal owns it.
        erase(vm,ways,out->id);erase(vm,points,out->id);erase(vm,local_ways,out->id);erase(vm,local_points,out->id);
        lua_pushliteral(vm,"spawned_count");lua_pushinteger(vm,int(*count)-1);lua_rawset(vm,fields);
        // Original PDA first loop only enables existing scanner rows when
        // the canonical reward and corresponding placement flags are true.
        for(unsigned n=0;n<pda->rows.size();++n)if(!(pda->state.enabled&(1u<<n))&&(pda->state.desired&(1u<<n))){
            lua_pushliteral(vm,"enabled");lua_pushboolean(vm,1);lua_rawset(vm,pda->rows[n]);}
    }else if(out->phase==AnomalyPhase::finish){
        if(present||out->object||!out->prior||Level().Objects.net_Find(out->id)||Level().Server->ID_to_entity(out->id)||sim.objects().object(out->id,true))return 0;
        // Actual native public ID is now destroyed, not retained in actor0's
        // ordinary inventory. Retire only that exact orphan parent record.
        erase(vm,parents,out->id);if(!absent(vm,parents,out->id))return 0;
    }
    out->result=std::move(source);out->ok=true;return 0;
}
inline std::optional<wp::AnomalySource> anomaly_read(u16 id,CGameObject* object,AnomalyPhase phase,const wp::AnomalySource* before=nullptr)noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return {};
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return {};
        const auto expected=anomaly_installed();if(!expected)return {};
        AnomalyQuery out{id,object,&*expected,before,phase,{},false};const int top=lua_gettop(vm);
        const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;lua_gc(vm,LUA_GCSTOP,0);
        const auto rc=lua_cpcall(vm,inspect_anomaly,&out);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !rc&&out.ok?std::optional<wp::AnomalySource>(std::move(out.result)):std::nullopt;
    }catch(...){return {};}
}
inline std::optional<wp::AnomalySource> anomaly_source(u16 id,CGameObject& object)noexcept{return anomaly_read(id,&object,AnomalyPhase::observe);}
inline bool anomaly_take(u16 id,CGameObject& object,const wp::AnomalySource& prior)noexcept{
    try{const auto paid=anomaly_read(id,&object,AnomalyPhase::take,&prior);if(!paid)return false;
    auto expected=prior.roster;const auto row=std::find_if(expected.begin(),expected.end(),[&](const auto& item){return item.id==id;});
    if(row==expected.end())return false;expected.erase(row);
    const auto after=anomaly_read(id,&object,AnomalyPhase::after_take,&prior);
    return after&&after->roster==expected;
    }catch(...){return false;}
}
inline bool anomaly_finish(u16 id,const wp::AnomalySource& prior)noexcept{
    return anomaly_read(id,nullptr,AnomalyPhase::finish,&prior).has_value()&&ordinary(id,nullptr);
}
}
