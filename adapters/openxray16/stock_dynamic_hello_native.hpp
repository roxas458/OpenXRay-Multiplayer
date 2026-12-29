#pragma once
#include "stock_dynamic_reward_native.hpp"
#include "stock_faction_dialogue_native.hpp"
#include "typed_stock_metadata.hpp"
#include "xrCore/xr_ini.h"
#include <functional>
// CoP's generated greeting is not a pure XML opening. Inspect an already
// generated stock graph, actual installed catalogue, and original Lua state.
// Unknown wounded/simulation paths and any mandatory story override stay shut.
namespace oxrmp::stock_dynamic_hello {
namespace orig=ground_native::cop_supply;
namespace rd=stock_dynamic_reward::detail;
namespace md=typed_stock_quest::metadata;
using Pin=stock_task_party::Pin;
struct Row {std::string id,text,community;bool wounded{};};
using Rows=std::vector<Row>;
struct Line {std::string id,key;bool operator==(const Line& x)const{return id==x.id&&key==x.key;}};
struct View {
    const SPhraseDialogData* graph{};const void* catalogue{};const void* priorities{};const void* owner{};int previous_ignore{-1};
    std::vector<Line> lines;
    bool operator==(const View& b)const{return graph==b.graph&&catalogue==b.catalogue&&priorities==b.priorities&&owner==b.owner&&previous_ignore==b.previous_ignore&&lines==b.lines;}
};
struct Source{const char* alias;const char* path;Pin pin;};
inline constexpr Source inputs[]={
    {"$game_scripts$","dialog_manager.script",{32981,{{0xb2,0x97,0xd9,0x21,0xb8,0x4d,0xad,0x02,0xd5,0xa7,0xd6,0xcd,0xda,0xaf,0xbf,0x85,0xfd,0x52,0x31,0xbd}},UINT64_C(0xae36158fbdc1c9de)}},
    {"$game_scripts$","dialogs.script",{31661,{{0x6d,0x88,0xb4,0x15,0xb9,0x36,0xa0,0x4d,0xa9,0x56,0x73,0xa4,0x95,0x62,0xdb,0x77,0x66,0x70,0x31,0xe5}},UINT64_C(0xa88d984bff058820)}},
    {"$game_scripts$","xr_wounded.script",{17852,{{0x83,0xbb,0xac,0x4f,0x8d,0xce,0x0d,0x6d,0xf8,0xa4,0x43,0x32,0xaa,0x7c,0xbe,0x3f,0xd8,0xd3,0xaf,0x93}},UINT64_C(0xdb589f1b167634a8)}},
    {"$game_scripts$","_g.script",{23059,{{0x84,0x0c,0x15,0xba,0x7d,0x40,0xdc,0xaf,0xbf,0x67,0x5b,0x59,0xc4,0xa1,0x0f,0xc0,0x36,0x07,0x70,0xdb}},UINT64_C(0x161d673d2305c7bd)}},
    {"$game_config$","misc\\dialog_manager.ltx",{16954,{{0x38,0x54,0x4e,0xb2,0xd2,0x81,0x03,0xfc,0x24,0x72,0x65,0x81,0x3b,0x45,0x9d,0x68,0xde,0xc6,0x07,0x7c}},UINT64_C(0x8e2b25b4fc10f588)}},
};
struct Fn{unsigned file;const char* module;const char* name;std::size_t begin,end;const char* prefix;unsigned captures;};
inline constexpr Fn functions[]={
    {0,"dialog_manager","fill_priority_hello_table",23983,24058,"return function(actor,npc,dialog_name,phrase_id)",0},
    {0,"dialog_manager","calculate_priority",18555,20891,"return function(PRT_subtable,PTID_subtable,npc,phrase_id)",0},
    {0,"dialog_manager","fill_priority_table",16930,17301,"return function(npc,PT_subtable,PRT_subtable)",0},
    {0,"dialog_manager","precondition_hello_dialogs",24859,24938,"return function(npc,actor,dialog_name,parent_id,id)",0},
    {0,"dialog_manager","precondition",18049,18450,"return function(npc,PT_subtable,PRT_subtable,phrase_id)",0},
    {0,"dialog_manager","is_highest_priority_phrase",22166,22814,"return function(PT_subtable,PRT_subtable,npc,phrase_id)",0},
    {0,"dialog_manager","action_hello_dialogs",25046,25112,"return function(npc,actor,dialog_name,id)",0},
    {0,"dialog_manager","action",21060,21297,"return function(PT_subtable,PRT_subtable,cur_phrase_id,npc)",0},
    {1,"dialogs","is_wounded",1238,1510,"return function(first_speaker,second_speaker)",0},
    {1,"dialogs","is_not_wounded",1872,1933,"return function(first_speaker,second_speaker,dn)",0},
    {1,"dialogs","who_is_npc",17223,17336,"return function(first_speaker,second_speaker)",0},
    {2,"xr_wounded","is_wounded",16636,17015,"return function(npc)",0},
    {3,nullptr,"character_community",11095,11187,"return function(obj)",0},
    {3,nullptr,"get_clsid",7217,7280,"return function(npc)",0},
    {3,nullptr,"IsStalker",10455,10543,"local stalker_classes;return function(object,class_id)",1},
};
struct Sources {Rows rows;std::vector<orig::Bytes> shapes;};
inline std::optional<Sources> load_sources(){
    std::array<std::string,5> text;
    for(unsigned i=0;i<5;++i){
        auto v=rd::mounted_current(inputs[i].alias,inputs[i].path,inputs[i].pin);if(!v)return {};text[i]=std::move(*v);
    }
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};Sources out;
    for(const auto& f:functions){
        auto body=std::string(f.prefix)+text[f.file].substr(f.begin,f.end-f.begin);
        lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,body.data(),body.size(),"=oxrmp_hello_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        auto bytes=orig::code(scratch.vm,1,f.captures,0,512);if(!bytes)return {};out.shapes.push_back(*bytes);
    }
    IReader reader(text[4].data(),text[4].size());CInifile catalog(&reader);
    if(!catalog.section_exist("list")||catalog.line_count("list")>1024)return {};
    unsigned serial=5;
    for(u32 n=0;n<catalog.line_count("list");++n){
        pcstr name=nullptr,val=nullptr;if(!catalog.r_line("list",n,&name,&val)||!name||!catalog.line_exist(name,"category"))return {};
        const std::string group=catalog.r_string(name,"category");
        if(group!="hello"&&group!="job"&&group!="anomalies"&&group!="place"&&group!="information")continue;
        ++serial;if(group!="hello")continue;
        if(!catalog.line_exist(name,"level")||std::strcmp(catalog.r_string(name,"level"),"all")||
           !catalog.line_exist(name,"npc_community")||catalog.line_exist(name,"actor_community")||catalog.line_exist(name,"once")||catalog.line_exist(name,"info"))return {};
        const bool wounded=catalog.line_exist(name,"wounded");
        if(wounded&&std::strcmp(catalog.r_string(name,"wounded"),"true"))return {};
        out.rows.push_back({std::to_string(serial),name,catalog.r_string(name,"npc_community"),wounded});
    }
    if(out.rows.size()!=30)return {};return out;
}
// The compiled shapes contain only comparisons to the fixed, verified source;
// FS is still checked on every visit; no dynamic graph or Lua state is cached.
inline const Sources* sources(){
    for(const auto& src:inputs)if(!original_surge_task::cop_resource(src.alias,src.path,src.pin))return nullptr;
    static std::optional<Sources> out;if(!out)out=load_sources();return out?&*out:nullptr;
}
inline bool leaf(const CPhrase* p,const std::string& id,const std::string& text){
    return p&&typeid(*p)==typeid(CPhrase)&&!p->IsFinalizer()&&!p->OXRMP_HasDynamicText()&&
        p->GetID()==id.c_str()&&md::same_text(p->GetText(),text)&&p->GoodwillLevel()==-10000;
}
inline bool graph_current(const Sources& src,std::string_view community,View& out){
    const auto* g=CPhraseDialog::OXRMP_ExistingShared("hello_dialog");
    if(!g||!g->IsLoaded()||g->m_iPriority||g->m_sCaption.size()||!md::helper_exact(g->m_ScriptDialogHelper,{},{},{},""))return false;
    const auto* root=g->m_PhraseGraph.vertex("0");const auto* hub=g->m_PhraseGraph.vertex("1");
    if(!root||!hub||!leaf(root->data(),"0","")||!leaf(hub->data(),"1","")||
       !md::helper_exact(*root->data()->GetScriptHelper(),{},{},{},"")||
       !md::helper_exact(*hub->data()->GetScriptHelper(),{},{},{},"","dialog_manager.fill_priority_hello_table")||
       root->edges().size()!=1||root->edges().front().vertex_id()!="1"||hub->edges().size()!=src.rows.size())return false;
    std::set<std::string> seen;out.graph=g;
    for(const auto& e:hub->edges()){
        const auto* key=e.vertex_id().c_str();if(!key||!seen.insert(key).second)return false;
        const auto row=std::find_if(src.rows.begin(),src.rows.end(),[&](const Row& x){return x.id==key;});
        const auto* v=g->m_PhraseGraph.vertex(key);if(row==src.rows.end()||!v||!leaf(v->data(),key,row->text)||
           !md::helper_exact(*v->data()->GetScriptHelper(),{},{},{"dialog_manager.precondition_hello_dialogs",row->wounded?"dialogs.is_wounded":"dialogs.is_not_wounded"},"","dialog_manager.action_hello_dialogs"))return false;
        if(!row->wounded){
            if(!v->edges().empty())return false;
            if(community==row->community)out.lines.push_back({row->id,row->text});
        }else if(v->edges().size()!=2)return false; // never follow the wounded aid/transfer branch
    }
    return out.lines.size()==3;
}
inline bool single(lua_State* vm,int table,const char* key,const std::string& text){
    if(!orig::raw_member(vm,table,key)||!rd::plain(vm,lua_gettop(vm),1))return false;
    lua_rawgeti(vm,-1,1);const bool ok=rd::text(vm,lua_gettop(vm),text);lua_pop(vm,2);return ok;
}
struct LuaRead{
    const Sources* src{};CActor* actor{};CAI_Stalker* npc{};const char* group{};View* view{};const View* expected{};bool commit{},ok{};const std::function<bool()>* live{};
};
inline int lua_check(lua_State* vm){
    auto* a=static_cast<LuaRead*>(lua_touserdata(vm,1));if(!a||!lua_checkstack(vm,180))return 0;
    for(unsigned i=0;i<a->src->shapes.size();++i){
        lua_settop(vm,1);const auto& f=functions[i];
        if(f.module){if(!orig::module(vm,f.module))return 0;}else lua_pushvalue(vm,LUA_GLOBALSINDEX);
        if(!orig::raw_member(vm,lua_gettop(vm),f.name))return 0;const int fn=lua_gettop(vm);
        const auto actual=orig::code(vm,fn,f.captures,0,512);
        if(!actual||!(*actual==a->src->shapes[i])||!orig::environment(vm,fn,f.module))return 0;
        if(f.captures){
            const auto* up=lua_getupvalue(vm,fn,1);if(!up||std::strcmp(up,"stalker_classes")||!rd::plain(vm,lua_gettop(vm),2))return 0;
            const int classes=lua_gettop(vm);
            for(const auto* wrap:{a->actor->OXRMP_ExistingLuaGameObject(),a->npc->OXRMP_ExistingLuaGameObject()}){
                if(!wrap)return 0;lua_rawgeti(vm,classes,wrap->clsid());if(!lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return 0;lua_pop(vm,1);
            }
        }
    }
    // Require canonical db.actor/actual speaker and health in BOTH the native
    // actor and original wound manager; do not call mutable Lua predicates.
    lua_settop(vm,1);if(!orig::module(vm,"db"))return 0;const int db=lua_gettop(vm);
    if(!orig::raw_member(vm,db,"actor")||!stock_faction_dialogue::binding::exact_binding(vm,lua_gettop(vm),a->actor->OXRMP_ExistingLuaGameObject(),true)||
       !orig::raw_member(vm,db,"storage")||!orig::plain(vm,lua_gettop(vm)))return 0;
    lua_rawgeti(vm,-1,a->npc->ID());const int storage=lua_gettop(vm);
    if(!orig::plain(vm,storage)||!orig::raw_member(vm,storage,"object")||
       !stock_faction_dialogue::binding::exact_binding(vm,lua_gettop(vm),a->npc->OXRMP_ExistingLuaGameObject(),true)||!orig::raw_member(vm,storage,"wounded"))return 0;
    if(!lua_isnil(vm,-1)){
        if(!orig::plain(vm,lua_gettop(vm))||!orig::raw_member(vm,lua_gettop(vm),"wound_manager"))return 0;
        const int manager=lua_gettop(vm);const auto* klass=orig::klass(vm,"xr_wounded","Cwound_manager");
        if(!klass||!orig::exact_instance(vm,manager,klass,"Cwound_manager")||!orig::member(vm,manager,"state")||
           (!lua_isnil(vm,-1)&&!rd::text(vm,lua_gettop(vm),"nil")))return 0;
    }
    lua_settop(vm,1);if(!orig::module(vm,"dialog_manager"))return 0;const int dm=lua_gettop(vm);
    if(!orig::raw_member(vm,dm,"phrase_table")||!orig::plain(vm,lua_gettop(vm))||!orig::raw_member(vm,lua_gettop(vm),"hello"))return 0;
    const int cat=lua_gettop(vm);if(!rd::plain(vm,cat,static_cast<unsigned>(a->src->rows.size())))return 0;
    a->view->catalogue=lua_topointer(vm,cat);
    for(const auto& row:a->src->rows){
        lua_settop(vm,cat);if(!orig::raw_member(vm,cat,row.id.c_str()))return 0;const int at=lua_gettop(vm);
        if(!rd::plain(vm,at,8)||!rd::field_text(vm,at,"id",row.id)||!rd::field_text(vm,at,"name",row.text)||
           !rd::field_text(vm,at,"wounded",row.wounded?"true":"false")||!rd::field_text(vm,at,"actor_community","not_set")||
           !rd::field_text(vm,at,"once","always")||!single(vm,at,"level","all")||!single(vm,at,"npc_community",row.community)||
           !orig::raw_member(vm,at,"info")||!rd::plain(vm,lua_gettop(vm),0))return 0;
    }
    lua_settop(vm,cat);if(!orig::raw_member(vm,dm,"priority_table")||!orig::plain(vm,lua_gettop(vm))||!orig::raw_member(vm,lua_gettop(vm),"hello"))return 0;
    const int priorities=lua_gettop(vm);if(!orig::plain(vm,priorities))return 0;
    lua_rawgeti(vm,priorities,a->npc->ID());const int owner=lua_gettop(vm);auto& view=*a->view;
    view.priorities=lua_topointer(vm,priorities);const bool fresh=lua_isnil(vm,owner);
    view.owner=fresh?nullptr:lua_topointer(vm,owner);
    bool acknowledged=false;
    if(!fresh){
        if(!orig::plain(vm,owner)||!orig::raw_member(vm,owner,"ignore_once"))return 0;
        const bool has_ignore=!lua_isnil(vm,-1);if(has_ignore&&!lua_isboolean(vm,-1))return 0;
        acknowledged=lua_toboolean(vm,-1)!=0;view.previous_ignore=has_ignore?int(acknowledged):-1;lua_pop(vm,1);
        // Full existing stock image only. A 255 priority, any extra override,
        // told bit, partial population or changed faction isn't an ordinary hello.
        if(!rd::plain(vm,owner,static_cast<unsigned>(a->src->rows.size())+has_ignore))return 0;
        for(const auto& row:a->src->rows){
            if(!orig::raw_member(vm,owner,row.id.c_str())||lua_type(vm,-1)!=LUA_TNUMBER||
               lua_tonumber(vm,-1)!=(!row.wounded&&row.community==a->group?2:-1))return 0;lua_pop(vm,1);
        }
    }
    if(!a->commit){a->ok=true;return 0;}
    if(!a->expected||!(view==*a->expected)||!a->live||!(*a->live)())return 0;
    // Exactly the benign cache writes performed by the original healthy
    // fill/action. Stage a first visit off-table; publish with one raw write.
    // The existing owner table is never replaced; the stock save sees it.
    const void* published=view.owner;
    if(fresh){
        lua_createtable(vm,0,static_cast<int>(a->src->rows.size()+1));const int staged=lua_gettop(vm);published=lua_topointer(vm,staged);
        for(const auto& row:a->src->rows){
            lua_pushlstring(vm,row.id.data(),row.id.size());lua_pushinteger(vm,!row.wounded&&row.community==a->group?2:-1);lua_rawset(vm,staged);
        }
        lua_pushliteral(vm,"ignore_once");lua_pushboolean(vm,1);lua_rawset(vm,staged);
        lua_rawseti(vm,priorities,a->npc->ID());
    }else if(!acknowledged){lua_pushliteral(vm,"ignore_once");lua_pushboolean(vm,1);lua_rawset(vm,owner);}
    lua_rawgeti(vm,priorities,a->npc->ID());const int saved=lua_gettop(vm);
    if(!published||lua_topointer(vm,saved)!=published||!orig::raw_member(vm,saved,"ignore_once")||
       !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return 0;
    for(const auto& row:a->src->rows){
        lua_settop(vm,saved);if(!orig::raw_member(vm,saved,row.id.c_str())||lua_type(vm,-1)!=LUA_TNUMBER||
           lua_tonumber(vm,-1)!=(!row.wounded&&row.community==a->group?2:-1))return 0;
    }
    a->ok=true;return 0;
}
inline std::optional<View> review(CActor& actor,CAI_Stalker& npc,bool commit=false,const View* expected=nullptr,const std::function<bool()>* live=nullptr){
    if(!g_actor||g_actor!=&actor||actor.ID()!=0||!actor.g_Alive()||actor.getDestroy()||
       npc.wounded()||!npc.g_Alive()||npc.getDestroy()||!g_pGameLevel||Level().Objects.net_Find(npc.ID())!=&npc||
       !GEnv.ScriptEngine||!npc.OXRMP_ExistingLuaGameObject()||!actor.OXRMP_ExistingLuaGameObject())return {};
    const auto start=npc.GetStartDialog();if(start.c_str()&&start!="hello_dialog")return {};
    const auto* src=sources();const auto group=npc.CharacterInfo().Community().id();
    if(!src||!group.c_str())return {};View v;if(!graph_current(*src,group.c_str(),v))return {};
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return {};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    LuaRead q{src,&actor,&npc,group.c_str(),&v,expected,commit,false,live};
    lua_gc(vm,LUA_GCSTOP,0);const int rc=lua_cpcall(vm,lua_check,&q);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(rc||!q.ok)return {};return v;
}
} // namespace oxrmp::stock_dynamic_hello
