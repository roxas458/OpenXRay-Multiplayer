// Runs the actual pinned xr_logic selection code, parameterized in a test-only
// generated copy. No retail mission, live actor, inventory or reward is created.
#include <lua.hpp>
#include <cstdio>
#include <cstring>
#include <initializer_list>
namespace {
void open_lib(lua_State* vm,lua_CFunction fn,const char* name){lua_pushcfunction(vm,fn);lua_pushstring(vm,name);lua_call(vm,1,0);}
int run(lua_State* vm,const char* path){
    open_lib(vm,luaopen_base,"");open_lib(vm,luaopen_string,LUA_STRLIBNAME);open_lib(vm,luaopen_math,LUA_MATHLIBNAME);open_lib(vm,luaopen_table,LUA_TABLIBNAME);
    for(const char* key:{"dofile","loadfile","loadstring","load","require"}){lua_pushnil(vm);lua_setglobal(vm,key);}
    if(luaL_loadfile(vm,path)||lua_pcall(vm,0,0,0))return 1;
    const char* cases=R"lua(
-- Fixed, test-only host context: two separate participants, one canonical
-- world, and a reviewed native transaction boundary represented by a fixture.
-- The source under test still selects its original stock condlist branch.
local story={infos={},medkits=5,money=0}
function story:has_info(id) return self.infos[id]==true end
local fox={medkits=0,money=0,infos={}}
local raven={medkits=1,money=0,infos={}}
local npc={}
local global_reads,global_writes,callbacks,transactions=0,0,0,0
db={actor=story}
local global_actor=db.actor
has_alife_info=function(id) global_reads=global_reads+1;return story:has_info(id) end
disable_info=function(id) global_writes=global_writes+1;story.infos[id]=nil end
xr_conditions={has_personal_medkit=function() error("global predicate on scoped request") end}
xr_effects={accept_canonical_task=function() error("global effect on scoped request") end,
    turn_in_personal_medkit=function() error("global effect on scoped request") end}
function fox:give_info_portion(id) self.infos[id]=true end
function raven:give_info_portion(id) self.infos[id]=true end
local function actor_context(member)
    local ctx={participant=member,npc=npc,story=story,
        predicates={has_personal_medkit=function(actor,who,params)
            assert(actor==member and who==npc and params[1]=="medkit" and params[2]==1)
            callbacks=callbacks+1
            return actor.medkits==1
        end},effects={accept_canonical_task=true,turn_in_personal_medkit=true}}
    ctx.commit=function(actor,who,world,section,plan)
        -- In the actual engine this must verify the live native owner/item,
        -- shared registry epoch, durable intent and atomic payment receipt.
        -- These test counters merely witness explicit receiver selection.
        assert(actor==member and who==npc and world==story and db.actor==global_actor)
        assert(#plan==2 and plan[1].kind=="effect")
        assert(plan[2].kind=="info" and plan[2].required==true)
        if section=="completed" then
            assert(plan[1].name=="turn_in_personal_medkit" and plan[1].params[1]=="medkit" and plan[1].params[2]==1 and plan[2].name=="errand_done")
            if actor.medkits~=1 or world.infos.errand_done then return false end
            actor.medkits=actor.medkits-1;actor.money=actor.money+250
        else
            assert(section=="accepted" and plan[1].name=="accept_canonical_task" and plan[1].params[1]=="errand" and plan[2].name=="errand_active")
            if world.infos.errand_active then return false end
        end
        world.infos[plan[2].name]=true;transactions=transactions+1;return true
    end
    return ctx
end
-- Parse the representative authored rule with the actual stock parser, not a
-- substitute quest database. This is a fixture rule, not a shipped CoP mission.
local function authored_accept()
 return parse_condlist(npc,"fixture","accept","{-errand_active}accepted%=accept_canonical_task(errand) +errand_active%")
end
local function authored_turnin()
 return parse_condlist(npc,"fixture","turnin","{+errand_active -errand_done =has_personal_medkit(medkit:1)}completed%=turn_in_personal_medkit(medkit:1) +errand_done%")
end
local f,r=actor_context(fox),actor_context(raven)
-- Fox accepts the common authored quest, then only Raven has the required
-- *personal* item, although the host story actor has five.
assert(pick_section_from_condlist(fox,npc,authored_accept(),f)=="accepted")
assert(story.infos.errand_active and not fox.infos.errand_active and transactions==1)
assert(pick_section_from_condlist(fox,npc,authored_turnin(),f)==nil and transactions==1 and story.medkits==5)
assert(pick_section_from_condlist(raven,npc,authored_turnin(),r)=="completed")
assert(story.infos.errand_done and not raven.infos.errand_done and fox.money==0 and raven.money==250 and raven.medkits==0 and story.medkits==5)
assert(pick_section_from_condlist(raven,npc,authored_turnin(),r)==nil and transactions==2 and raven.money==250)
assert(db.actor==global_actor and global_reads==0 and global_writes==0)
-- Invalid/mismatched context and unsupported names reject BEFORE even a
-- read-only participant predicate, not after a partial effect.
local before=callbacks
local bad=authored_turnin();bad[1].infop_set[1].func="opaque_real_retail_effect"
local sec,why=pick_section_from_condlist(raven,npc,bad,r);assert(sec==nil and why=="unsupported" and callbacks==before and transactions==2)
bad=authored_turnin();bad[1].infop_check[1]={func="opaque_condition",expected=false}
sec,why=pick_section_from_condlist(raven,npc,bad,r);assert(sec==nil and why=="unsupported" and callbacks==before)
sec,why=pick_section_from_condlist(fox,npc,authored_turnin(),r);assert(sec==nil and why=="context")
local wrong=actor_context(raven);wrong.story=17
sec,why=pick_section_from_condlist(raven,npc,authored_turnin(),wrong);assert(sec==nil and why=="context")
-- A supported current branch cannot commit before a later unsupported rule
-- has been checked; the entire fixed host-authored list is preflighted.
local mixed=authored_accept();mixed[2]=authored_turnin()[1];mixed[2].infop_set[1].func="opaque_real_retail_effect"
story.infos.errand_active=nil;sec,why=pick_section_from_condlist(fox,npc,mixed,f)
assert(sec==nil and why=="unsupported" and not story.infos.errand_active and transactions==2)
story.infos.errand_active=true
bad=authored_turnin();bad[1].infop_check[1]={prob=100}
sec,why=pick_section_from_condlist(raven,npc,bad,r);assert(sec==nil and why=="unsupported")
-- A stale final transaction can decline even after a valid predicate.
story.infos.errand_done=nil;raven.medkits=1;r.commit=function() return false end
sec,why=pick_section_from_condlist(raven,npc,authored_turnin(),r)
assert(sec==nil and why=="transaction_rejected" and raven.medkits==1 and raven.money==250 and not story.infos.errand_done)
local first_info=authored_turnin();local plan=first_info[1].infop_set;plan[1],plan[2]=plan[2],plan[1]
r.commit=function(actor,who,world,section,selected)
    assert(actor==raven and world==story and selected[1].kind=="info" and selected[2].kind=="effect")
    return false
end
sec,why=pick_section_from_condlist(raven,npc,first_info,r)
assert(sec==nil and why=="transaction_rejected" and not story.infos.errand_done and raven.medkits==1)
r.predicates.has_personal_medkit=function() return "not-a-boolean" end
sec,why=pick_section_from_condlist(raven,npc,authored_turnin(),r)
assert(sec==nil and why=="invalid_predicate" and transactions==2)
-- Existing unscoped calls retain the actual old stock behavior. No global
-- actor replacement or changed legacy callback convention is required.
local legacy={{section="legacy",infop_check={},infop_set={{name="legacy_info",required=true}}}}
assert(pick_section_from_condlist(fox,npc,legacy)=="legacy" and fox.infos.legacy_info and not story.infos.legacy_info and global_reads==1)
assert(db.actor==global_actor)
)lua";
    if(luaL_loadbuffer(vm,cases,std::strlen(cases),"authored_participant_context_fixture")||lua_pcall(vm,0,0,0))return 2;
    return 0;
}
}
int main(int argc,char** argv){if(argc!=2)return 4;auto* vm=luaL_newstate();if(!vm)return 3;const auto rc=run(vm,argv[1]);
    if(rc)std::fprintf(stderr,"stock participant condlist fixture (%d): %s\n",rc,lua_tostring(vm,-1));
    lua_close(vm);
    if(!rc)std::puts("ACTUAL_STOCK_CONDLIST_EXPLICIT_CONTEXT_OK (authored fixture receiver/transaction only, no retail mission)");
    return rc;}
