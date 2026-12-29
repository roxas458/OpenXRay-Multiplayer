#pragma once
#include "stock_quest_inquiry.hpp"
#include "stock_party_recruitment_native.hpp"
#include "stock_dynamic_hello_native.hpp"
#include "stock_universal_dialogue_native.hpp"

// The stock "about quests" question action writes exactly one temporary
// quest-disabled cell per NPC/phrase ID. Its real Lua upvalue is shared by
// solo host and all authenticated guests; the actor's item/money is never
// touched. No script action or network-supplied Lua is executed here.
namespace oxrmp::stock_quest_inquiry::native {
namespace orig=ground_native::cop_supply;
namespace rp=stock_party_recruitment::detail;
namespace fb=stock_faction_dialogue::binding;
struct Shapes {orig::Bytes condition,action,npc,faction;};
inline std::optional<Shapes> shapes(const Topic& topic){
    if(!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
    const auto condition=stock_alife_condition::detail::mounted_slice(rp::manager,29239,29522);
    const auto action=stock_alife_condition::detail::mounted_slice(rp::manager,29827,30051);
    const auto who=stock_alife_condition::detail::mounted_slice(stock_alife_condition::detail::inputs[0],17223,17336);
    unsigned begin=0,end=0;
    if(topic.community=="stalker"){begin=11197;end=11306;}
    else if(topic.community=="bandit"){begin=11359;end=11467;}
    else if(topic.community=="freedom"){begin=11521;end=11630;}
    else if(topic.community=="dolg"){begin=11681;end=11787;}
    const auto faction=stock_alife_condition::detail::mounted_slice(stock_alife_condition::detail::inputs[0],begin,end);
    if(!condition||!action||!who||!faction)return {};
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};
    const auto compile=[&](const std::string& code,unsigned captures)->std::optional<orig::Bytes>{
        lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_inquiry_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        return orig::code(scratch.vm,1,captures);
    };
    const auto p=compile("local quest_disabled_phrases;return function(fs,ss,dn,ppi,pi)"+*condition,1);
    const auto a=compile("local quest_disabled_phrases;return function(fs,ss,dn,pi)"+*action,1);
    const auto n=compile("return function(first_speaker,second_speaker)"+*who,0);
    const auto f=compile("return function(first_speaker,second_speaker)"+*faction,0);
    if(!p||!a||!n||!f)return {};
    return Shapes{*p,*a,*n,*f};
}
struct Query{
    const Shapes* source{};const CScriptGameObject* actor{};const CScriptGameObject* npc_object{};
    u16 npc{};const Topic* topic{};Cache cache;const Cache* expected{};std::string_view selected;
    const std::function<bool()>* accepted{};bool ok{},mutated{};
};
inline std::optional<int> field(lua_State* vm,int table,std::string_view id){
    if(!orig::plain(vm,table))return {};
    lua_pushlstring(vm,id.data(),id.size());lua_rawget(vm,table);
    const auto type=lua_type(vm,-1);if(type!=LUA_TBOOLEAN&&type!=LUA_TNIL)return {};
    const int value=type==LUA_TNIL?-1:lua_toboolean(vm,-1)?1:0;lua_pop(vm,1);return value;
}
inline int inspect(lua_State* vm){
    auto* out=static_cast<Query*>(lua_touserdata(vm,1));if(!out||!out->source||!out->actor||!out->npc_object||!out->topic||!lua_checkstack(vm,180))return 0;
    const auto& src=*out->source;using namespace orig;
    if(!module(vm,"dialog_manager"))return 0;const int dm=lua_gettop(vm);
    if(!raw_member(vm,dm,"precondition_is_phrase_disabled"))return 0;const int condition=lua_gettop(vm);
    if(!rp::code_is(vm,condition,src.condition,1,"dialog_manager")||!resolve(vm,condition,"disabled_phrases"))return 0;
    const int ordinary=lua_gettop(vm);
    if(!raw_member(vm,dm,"disabled_phrases")||!lua_rawequal(vm,ordinary,-1)||!plain(vm,ordinary))return 0;
    const auto* up=lua_getupvalue(vm,condition,1);
    if(!up||std::strcmp(up,"quest_disabled_phrases")||!plain(vm,lua_gettop(vm)))return 0;
    const int quest=lua_gettop(vm);if(lua_rawequal(vm,ordinary,quest)||lua_getupvalue(vm,condition,2))return 0;
    if(!raw_member(vm,dm,"action_disable_quest_phrase"))return 0;const int action=lua_gettop(vm);
    if(!rp::code_is(vm,action,src.action,1,"dialog_manager"))return 0;
    up=lua_getupvalue(vm,action,1);
    if(!up||std::strcmp(up,"quest_disabled_phrases")||!lua_rawequal(vm,quest,-1)||lua_getupvalue(vm,action,2))return 0;
    if(!resolve(vm,condition,"dialogs"))return 0;const int dialogs=lua_gettop(vm);
    if(!module(vm,"dialogs")||!lua_rawequal(vm,dialogs,-1)||!resolve(vm,action,"dialogs")||!lua_rawequal(vm,dialogs,-1)||
       !raw_member(vm,dialogs,"who_is_npc"))return 0;
    const int who=lua_gettop(vm);
    const auto callback=std::string(out->topic->predicate.substr(8));
    if(!raw_member(vm,dialogs,callback.c_str())||!rp::code_is(vm,lua_gettop(vm),src.faction,0,"dialogs"))return 0;
    if(!rp::code_is(vm,who,src.npc,0,"dialogs")||!resolve(vm,who,"db"))return 0;const int db=lua_gettop(vm);
    if(!module(vm,"db")||!lua_rawequal(vm,db,-1)||!raw_member(vm,db,"actor")||!fb::exact_id(vm,lua_gettop(vm),out->actor))return 0;
    if(!raw_member(vm,db,"storage")||!plain(vm,lua_gettop(vm)))return 0;
    lua_rawgeti(vm,-1,out->npc);const int row=lua_gettop(vm);
    if(!plain(vm,row)||!raw_member(vm,row,"object")||!fb::exact_id(vm,lua_gettop(vm),out->npc_object))return 0;
    auto& cache=out->cache;cache.predicate=lua_topointer(vm,condition);cache.action=lua_topointer(vm,action);
    cache.ordinary=lua_topointer(vm,ordinary);cache.quest=lua_topointer(vm,quest);
    lua_settop(vm,quest); // positive table and condition indices remain retained
    lua_rawgeti(vm,ordinary,out->npc);const int a=lua_gettop(vm);
    if(!lua_isnil(vm,a)){if(!plain(vm,a))return 0;cache.ordinary_owner=lua_topointer(vm,a);}
    lua_rawgeti(vm,quest,out->npc);const int b=lua_gettop(vm);
    if(!lua_isnil(vm,b)){if(!plain(vm,b))return 0;cache.quest_owner=lua_topointer(vm,b);}
    if(cache.ordinary_owner&&cache.ordinary_owner==cache.quest_owner)return 0;
    for(const auto& id:original_choices()){
        if(id=="98")continue;
        const auto first=cache.ordinary_owner?field(vm,a,id):std::optional<int>(-1);
        const auto second=cache.quest_owner?field(vm,b,id):std::optional<int>(-1);
        if(!first||!second||!cache.states.emplace(id,std::make_pair(*first,*second)).second)return 0;
    }
    if(!stock_quest_inquiry::valid(cache))return 0;
    if(!out->expected){out->ok=true;return 0;}
    if(!(cache==*out->expected)||!available(cache,out->selected)||!out->accepted||!(*out->accepted)())return 0;
    // Stock action_disable_quest_phrase sets one actual key, preserving
    // both entire tables and existing per-NPC owner identity. A new row is
    // staged privately and published once; unknown/failing actions fence.
    int owner=b;
    if(!cache.quest_owner){lua_createtable(vm,0,1);owner=lua_gettop(vm);}else out->mutated=true;
    lua_pushlstring(vm,out->selected.data(),out->selected.size());lua_pushboolean(vm,1);lua_rawset(vm,owner);
    if(!cache.quest_owner){lua_pushvalue(vm,owner);out->mutated=true;lua_rawseti(vm,quest,out->npc);}
    lua_rawgeti(vm,quest,out->npc);if(!lua_rawequal(vm,owner,-1))return 0;lua_pop(vm,1);
    for(const auto& [id,prior]:cache.states){
        const auto first=cache.ordinary_owner?field(vm,a,id):std::optional<int>(-1);
        const auto second=field(vm,owner,id);
        if(!first||!second||*first!=prior.first||*second!=(std::string_view(id)==out->selected?1:prior.second))return 0;
    }
    out->ok=true;return 0;
}
struct TerrainShapes{orig::Bytes helper;std::vector<orig::Bytes> wrappers;};
inline const TerrainShapes* terrain_shapes(){
    const auto& file=stock_dynamic_hello::inputs[1];
    if(!original_surge_task::cop_resource(file.alias,file.path,file.pin))return nullptr;
    static std::optional<TerrainShapes> cached;
    if(!cached){
        const auto text=stock_dynamic_reward::detail::mounted_current(file.alias,file.path,file.pin);if(!text)return nullptr;
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return nullptr;
        const auto compile=[&](std::string code)->std::optional<orig::Bytes>{
            lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_quest_smart_shape")||lua_pcall(scratch.vm,0,1,0))return {};
            return orig::code(scratch.vm,1,0);
        };
        auto helper=compile("return function(first_speaker,second_speaker,smart_name)"+text->substr(77,255-77));
        if(!helper)return nullptr;TerrainShapes out{*helper,{}};
        for(const auto& r:terrain_rules){
            auto code=compile("return function(first_speaker,second_speaker)"+text->substr(r.begin,r.end-r.begin));
            if(!code)return nullptr;out.wrappers.push_back(*code);
        }
        cached=std::move(out);
    }
    return cached?&*cached:nullptr;
}
struct TerrainQuery{const TerrainShapes* source{};bool ok{};};
inline int inspect_terrain(lua_State* vm){
    auto* out=static_cast<TerrainQuery*>(lua_touserdata(vm,1));if(!out||!out->source||!lua_checkstack(vm,96))return 0;
    if(!orig::module(vm,"dialogs"))return 0;const int module=lua_gettop(vm);
    if(!orig::raw_member(vm,module,"is_npc_in_current_smart"))return 0;const int helper=lua_gettop(vm);
    if(!rp::code_is(vm,helper,out->source->helper,0,"dialogs")||!orig::resolve(vm,helper,"xr_gulag"))return 0;
    const int gulag=lua_gettop(vm);if(!orig::module(vm,"xr_gulag")||!lua_rawequal(vm,gulag,-1))return 0;
    if(!orig::resolve(vm,helper,"who_is_npc"))return 0;
    const int who=lua_gettop(vm);if(!orig::raw_member(vm,module,"who_is_npc")||!lua_rawequal(vm,who,-1))return 0;
    // The full healthy-hello and actual native smart proof already checks
    // these exact source helpers without invoking the original Lua path.
    for(unsigned n=0;n<out->source->wrappers.size();++n){
        lua_settop(vm,helper);const auto cb=std::string(terrain_rules[n].callback.substr(8));
        if(!orig::raw_member(vm,module,cb.c_str()))return 0;const int fn=lua_gettop(vm);
        if(!rp::code_is(vm,fn,out->source->wrappers[n],0,"dialogs")||
           !orig::resolve(vm,fn,"is_npc_in_current_smart")||!lua_rawequal(vm,helper,-1))return 0;
    }
    out->ok=true;return 0;
}
inline std::optional<stock_universal::Smart> terrain(CAI_Stalker& npc){
    if(!GEnv.ScriptEngine||!g_ai_space||!ai().get_alife()||GEnv.ScriptEngine->current_thread())return {};
    auto* vm=GEnv.ScriptEngine->lua();const auto* expected=terrain_shapes();
    if(!vm||lua_gethook(vm)||!expected)return {};
    const auto* sim=ai().get_alife();
    const auto witness=stock_universal::native::review_smart(vm,*sim,npc);if(!witness)return {};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    TerrainQuery q{expected};lua_gc(vm,LUA_GCSTOP,0);const int rc=lua_cpcall(vm,inspect_terrain,&q);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(rc||!q.ok||ai().get_alife()!=sim)return {};
    const auto current=stock_universal::native::native_smart(*sim,npc);
    return current&&current==witness?witness:std::nullopt;
}
struct Result{std::optional<Cache> cache;bool committed{},fault{};};
inline Result review(CActor& actor,CAI_Stalker& npc,const Topic& topic,
    const Cache* expected=nullptr,std::string_view selected={},const std::function<bool()>* accepted=nullptr){
    if(!g_actor||g_actor!=&actor||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!stock_dynamic_hello::review(actor,npc))return {};
    const auto community=npc.CharacterInfo().Community().id();
    if(!community.c_str()||std::string_view(community.c_str())!=topic.community)return {};
    // Free/Duty use exact original selectors as well (healthy hello already
    // proves the shared who_is_npc body and actual two physical speakers).
    const auto source=shapes(topic);auto* vm=GEnv.ScriptEngine->lua();if(!source||!vm||lua_gethook(vm))return {};
    if(!actor.OXRMP_ExistingLuaGameObject()||!npc.OXRMP_ExistingLuaGameObject())return {};
    Query q{&*source,actor.OXRMP_ExistingLuaGameObject(),npc.OXRMP_ExistingLuaGameObject(),npc.ID(),&topic,{},expected,selected,accepted};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);const int rc=lua_cpcall(vm,inspect,&q);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !rc&&q.ok?Result{q.cache,bool(expected),false}:Result{{},false,q.mutated};
}
}
