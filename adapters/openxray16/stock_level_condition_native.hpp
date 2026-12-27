#pragma once
#include "stock_script_shape_lua.hpp"

namespace oxrmp::stock_level_condition {
// The six original CoP map predicates use the global level.name binding,
// unlike a direct first-speaker Lua method. Capture the genuine stock
// registration and root its closure/upvalues in the same VM before scripts
// can replace it. Later read only exact raw identities; never call Lua.
namespace detail {
namespace shape=stock_script_shape::detail;
struct Stamp {
    lua_State* vm{};const void* level{};const void* name{};lua_CFunction function{};unsigned upvalues{};
    bool operator==(const Stamp& b)const noexcept{
        return vm==b.vm&&level==b.level&&name==b.name&&function==b.function&&upvalues==b.upvalues;
    }
};
inline thread_local Stamp registered{};
inline unsigned char registration_key{};
inline bool raw_member(lua_State* vm,int table,std::string_view name){
    if(!lua_istable(vm,table))return false;
    lua_pushlstring(vm,name.data(),name.size());lua_rawget(vm,table);return true;
}
inline bool rooted(lua_State* vm,int at,int index){
    lua_pushlightuserdata(vm,&registration_key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1)){lua_pop(vm,1);return false;}
    lua_rawgeti(vm,-1,index);const bool same=lua_rawequal(vm,at,-1)!=0;lua_pop(vm,2);return same;
}
inline bool root(lua_State* vm,int level,int name,unsigned upvalues){
    lua_pushlightuserdata(vm,&registration_key);lua_createtable(vm,int(2+upvalues),0);
    lua_pushvalue(vm,level);lua_rawseti(vm,-2,1);lua_pushvalue(vm,name);lua_rawseti(vm,-2,2);
    for(unsigned n=1;n<=upvalues;++n){
        if(!lua_getupvalue(vm,name,int(n)))return false;
        lua_rawseti(vm,-2,int(2+n));
    }
    lua_rawset(vm,LUA_REGISTRYINDEX);return true;
}
struct Read{const Stamp* expected{};std::string_view callback;Stamp actual{};shape::Raw raw{};bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Read*>(lua_touserdata(vm,1));if(!out||!lua_checkstack(vm,24))return 0;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    if(!raw_member(vm,globals,"level"))return 0;const int level=lua_gettop(vm);
    if(!raw_member(vm,level,"name"))return 0;const int name=lua_gettop(vm);
    if(!lua_iscfunction(vm,name))return 0;
    unsigned upvalues=0;
    for(unsigned n=1;n<=9;++n){
        if(!lua_getupvalue(vm,name,int(n)))break;
        if(n>8||(out->expected&&!rooted(vm,lua_gettop(vm),int(2+n))))return 0;
        ++upvalues;lua_pop(vm,1);
    }
    out->actual={vm,lua_topointer(vm,level),lua_topointer(vm,name),lua_tocfunction(vm,name),upvalues};
    if(!out->actual.level||!out->actual.name||!out->actual.function)return 0;
    if(!out->expected){out->ok=root(vm,level,name,upvalues);return 0;}
    if(!(out->actual==*out->expected)||!rooted(vm,level,1)||!rooted(vm,name,2))return 0;
    if(!raw_member(vm,globals,"dialogs"))return 0;const int module=lua_gettop(vm);
    if(!raw_member(vm,module,out->callback))return 0;const int fn=lua_gettop(vm);
    if(!lua_isfunction(vm,fn)||lua_iscfunction(vm,fn))return 0;
    // The pinned namespace loader gives actual functions the corresponding
    // namespace table. Accept its raw level reference or exact stock global
    // table inheritance only. A callable/shadowed __index is never evaluated.
    lua_getfenv(vm,fn);const int env=lua_gettop(vm);
    if(!lua_rawequal(vm,env,module)||!raw_member(vm,env,"level"))return 0;
    if(lua_isnil(vm,-1)){
        lua_pop(vm,1);
        if(!lua_getmetatable(vm,env)||!raw_member(vm,lua_gettop(vm),"__index")||
           !lua_rawequal(vm,-1,globals)||!raw_member(vm,globals,"level"))return 0;
    }
    if(!lua_rawequal(vm,-1,level))return 0;
    // Exact callback body and verified binding/environment are inspected in
    // ONE protected read. Only our finite template is compiled separately.
    lua_pushvalue(vm,fn);out->ok=lua_dump(vm,shape::write,&out->raw)==0;return 0;
}
inline bool read(lua_State* vm,Read& out)noexcept{
    if(!vm||lua_gethook(vm)||(out.expected&&out.expected->vm!=vm))return false;
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);const auto rc=lua_cpcall(vm,inspect,&out);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !rc&&out.ok;
}
}
inline void capture_registered_level_name(lua_State* vm)noexcept{
    detail::Read out;detail::registered=detail::read(vm,out)?out.actual:detail::Stamp{};
}
struct Result{std::string identity;bool passed{};};
inline std::optional<Result> review(lua_State* vm,std::string_view callback,std::string_view current)noexcept{
    try{
        struct Shape{std::string_view name,level;bool equal;};
        static constexpr std::array<Shape,6> shapes{{
            {"dialogs.level_zaton","zaton",true},{"dialogs.not_level_zaton","zaton",false},
            {"dialogs.level_jupiter","jupiter",true},{"dialogs.not_level_jupiter","jupiter",false},
            {"dialogs.level_pripyat","pripyat",true},{"dialogs.not_level_pripyat","pripyat",false}}};
        const auto found=std::find_if(shapes.begin(),shapes.end(),[&](const Shape& s){return callback==s.name;});
        if(found==shapes.end()||current.size()>64||!stock_script_shape::detail::bounded_info_id(current)||
           !detail::registered.vm||!detail::registered.name)return {};
        detail::Read proof{&detail::registered,callback.substr(8)};
        if(!detail::read(vm,proof))return {};
        const auto actual=stock_script_shape::detail::normalized(proof.raw);
        if(!actual||actual->params!=2)return {};
        stock_script_shape::detail::Scratch scratch;
        const auto op=found->equal?" == ":" ~= ";
        if(!stock_script_shape::detail::matches(scratch.vm,*actual,"return level.name()"+std::string(op)+"\""+std::string(found->level)+"\""))return {};
        return Result{std::string(found->equal?"stock_level_is=":"stock_level_not=")+std::string(found->level)+";current="+std::string(current),
            (current==found->level)==found->equal};
    }catch(...){return {};}
}
}
