#pragma once
#include "managed_pstor_source.hpp"
#include "oxrmp/local_lifetime.hpp"
#include "Actor.h"
#include <lua.hpp>
#include <cmath>
#include <memory>
namespace oxrmp::managed_pstor {
// One private Lua state for one exact protected actor and role. Its only
// gameplay code is three owner-installed original functions. No stock global
// VM, db.actor, script binder, standard library, module loader or filesystem
// API is installed. There is deliberately no post-restore counter setter.
class Store final{
    lua_State* vm_{};
    const CActor* actor_;
    const u16 id_;
    const lifetime::Mark role_;
    struct Init {const Store* self;const std::string* source;std::uint32_t seed;bool stored;};
    struct Read {std::optional<std::uint32_t> result;};
    Store(const CActor& actor,lifetime::Mark role):actor_(&actor),id_(actor.ID()),role_(role){}
    static int actor_id(lua_State* vm){
        const auto* self=static_cast<const Store*>(lua_touserdata(vm,lua_upvalueindex(1)));
        if(!self||self->vm_!=vm||!self->role_.alive()||!self->actor_||self->actor_->ID()!=self->id_)
            return luaL_error(vm,"expired guest pstor owner");
        lua_pushinteger(vm,self->actor_->ID());return 1;
    }
    static int type_value(lua_State* vm){luaL_checkany(vm,1);lua_pushstring(vm,lua_typename(vm,lua_type(vm,1)));return 1;}
    static int init(lua_State* vm){
        const auto& in=*static_cast<Init*>(lua_touserdata(vm,1));
        lua_pushcfunction(vm,type_value);lua_setglobal(vm,"type");
        lua_createtable(vm,0,1);lua_createtable(vm,0,1);lua_newtable(vm);
        lua_rawseti(vm,-2,in.self->id_);lua_setfield(vm,-2,"storage");lua_setglobal(vm,"db");
        lua_createtable(vm,0,1);lua_pushlightuserdata(vm,const_cast<Store*>(in.self));
        lua_pushcclosure(vm,actor_id,1);lua_setfield(vm,-2,"id");lua_setglobal(vm,"guest");
        if(luaL_loadbuffer(vm,in.source->data(),in.source->size(),"=oxrmp_private_pstor"))return lua_error(vm);
        lua_call(vm,0,0);
        // Fresh means the real original lookup will supply the default
        // through a genuinely missing key; never import the story counter.
        if(in.stored){
            lua_getglobal(vm,"pstor_store");lua_getglobal(vm,"guest");
            lua_pushliteral(vm,"actor_marked_by_zone_cnt");lua_pushnumber(vm,in.seed);lua_call(vm,3,0);
        }
        return 0;
    }
    static int read(lua_State* vm){
        auto& op=*static_cast<Read*>(lua_touserdata(vm,1));
        lua_getglobal(vm,"pstor_retrieve");lua_getglobal(vm,"guest");
        lua_pushliteral(vm,"actor_marked_by_zone_cnt");lua_pushnumber(vm,0);lua_call(vm,3,1);
        if(lua_type(vm,-1)!=LUA_TNUMBER)return 0;
        const auto n=lua_tonumber(vm,-1);
        // xr_logic serializes a Lua number as a float, not an arbitrary u32.
        if(!std::isfinite(n)||n<0||n>1000000||n!=std::floor(n)||static_cast<lua_Number>(static_cast<float>(n))!=n)return 0;
        op.result=static_cast<std::uint32_t>(n);return 0;
    }
public:
    Store(const Store&)=delete;Store& operator=(const Store&)=delete;
    ~Store(){if(vm_)lua_close(vm_);}
    std::optional<std::uint32_t> capture(const CActor& actor,const lifetime::Mark& role)const noexcept{
        if(!vm_||actor_!=&actor||!id_||id_==UINT16_MAX||actor.ID()!=id_||!role_.same(role)||!lua_checkstack(vm_,6)||lua_gettop(vm_)!=0)return {};
        Read op{};const auto err=lua_cpcall(vm_,read,&op);lua_settop(vm_,0);return err?std::nullopt:op.result;
    }
    static std::unique_ptr<Store> bind(const CActor& actor,const lifetime::Mark& role,
            const std::string& source,std::optional<std::uint32_t> seed){
        if(!role.alive()||!actor.ID()||actor.ID()==UINT16_MAX||(seed&&*seed>1000000u))return {};
        auto self=std::unique_ptr<Store>(new Store(actor,role));
        if(!(self->vm_=luaL_newstate()))return {};
        Init in{self.get(),&source,seed.value_or(0),seed.has_value()};
        if(lua_cpcall(self->vm_,init,&in))return {};
        const auto value=self->capture(actor,role);
        if(!value||*value!=in.seed)return {};
        return self;
    }
};
}
