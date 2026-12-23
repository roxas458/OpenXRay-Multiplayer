// Fixed upstream xr_logic.script in a disposable xrLuaJIT state. Player/NPC
// tables are deliberately synthetic: this tests which reference the actual
// code selects, not xrGame objects, a GOG game, a dialog or a reward.
#include <lua.hpp>
#include <cstdio>
#include <cstring>
#include <initializer_list>
namespace {
void open_lib(lua_State* vm, lua_CFunction fn, const char* name){
    lua_pushcfunction(vm,fn);lua_pushstring(vm,name);lua_call(vm,1,0);
}
int run(lua_State* vm){
    open_lib(vm,luaopen_base,"");open_lib(vm,luaopen_string,LUA_STRLIBNAME);
    for(const char* key:{"dofile","loadfile","loadstring","load","require"}){
        lua_pushnil(vm);lua_setglobal(vm,key);
    }
    // No OS, debug, package, FFI, filesystem or retail UI in the script
    // environment. Only this test process reads the fixed build-time input.
    if(luaL_loadfile(vm,OXRMP_PINNED_XR_LOGIC)||lua_pcall(vm,0,0,0))return 1;
    const char* cases=R"lua(
local story,member={},{}
db={actor=story,storage={}}
local observed,range,relation,recipient,grant
local npc={
 alive=function() return true end,
 id=function() return 19 end,
 see=function(_,who) observed=who; return who==member end,
 set_relation=function(_,ignored,who) relation=who end,
 set_sympathy=function() error("unexpected sympathy") end
}
-- This real helper sees the story actor rather than the member.
assert(not see_actor(npc) and observed==story)
distance_between=function(who,which) assert(who==member and which==npc);range=true;return 1 end
local st={logic={{name="on_actor_dist_le",v1=2,condlist={}}}}
try_switch_to_another_section(npc,st,member)
assert(observed==story and range==nil)
-- The nonvisible branch checks the passed actor but is NOT a safe ready-made
-- interaction: the subsequent condition/effect path is still arbitrary.
st.logic[1].name="on_actor_dist_le_nvis"
switch_to_section=function() return false end
try_switch_to_another_section(npc,st,member)
assert(range==true)
get_customdata_or_ini_file=function() return {} end
xr_logic={configure_schemes=function() return {} end,determine_section_to_activate=function() return "fixture" end,activate_by_section=function() end}
utils={cfg_get_string=function() return "friend" end,cfg_get_number=function() return nil end};game_object={friend=1}
initialize_obj(npc,{},false,member,0)
assert(relation==story)
-- Positive control: this specific write receives the explicit actor, but
-- reaching it first requires a nonnil db.actor. We must not label *every*
-- callback as unconditionally using the host for actual item mutations.
has_alife_info=function() return false end
member.give_info_portion=function(who,id) recipient=who;grant=id end
local cond={{section="next",infop_check={},infop_set={{name="fixture_info",required=true}}}}
assert(pick_section_from_condlist(member,npc,cond)=="next" and recipient==member and grant=="fixture_info")
db.actor=nil;recipient=nil;abort=error
assert(not pcall(pick_section_from_condlist,member,npc,cond) and recipient==nil)
)lua";
    if(luaL_loadbuffer(vm,cases,std::strlen(cases),"fixed_actor_context_fixture")||lua_pcall(vm,0,0,0))return 2;
    return 0;
}
}
int main(){
    auto* vm=luaL_newstate();if(!vm)return 3;
    const auto rc=run(vm);
    if(rc)std::fprintf(stderr,"stock Lua reference fixture (%d): %s\n",rc,lua_tostring(vm,-1));
    lua_close(vm);
    if(!rc)std::puts("Pinned xr_logic / xrLuaJIT: story visibility + relation; member distance, guarded recipient; no retail action");
    return rc;
}
