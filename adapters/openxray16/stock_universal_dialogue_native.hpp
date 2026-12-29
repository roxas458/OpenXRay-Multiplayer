#pragma once
#include "stock_universal_dialogue.hpp"
#include "stock_dynamic_hello_native.hpp"
#include "stock_level_condition_native.hpp"
#include "stock_smart_dialogue_binding.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "alife_object_registry.h"
// The stock universal topic is shared with solo CActor dialogs. Admit its
// actual existing native dynamic graph and exact original category predicates.
// Anomalies additionally requires a proven native smart-terrain identity;
// unknown/modded terrain state does not disable ordinary job/news topics.
namespace oxrmp::stock_universal::native {
namespace orig=ground_native::cop_supply;
namespace rd=stock_dynamic_reward::detail;
namespace md=typed_stock_quest::metadata;
namespace hello=stock_dynamic_hello;
inline constexpr const char* names[]{"job","anomalies","information"};
inline constexpr hello::Source gulag_input{"$game_scripts$","xr_gulag.script",{5728,{{0x2e,0xee,0xe3,0x56,0x7a,0x4d,0xde,0xbf,0x10,0x1b,0x19,0xc5,0xd6,0x50,0xa8,0xc5,0x4d,0xff,0x68,0xe7}},UINT64_C(0xe5a7700fb49e9feb)}};
struct Source{std::array<std::vector<Row>,3> rows;std::vector<orig::Bytes> shapes,init_shapes;std::string initializer;unsigned max_id{};};
inline constexpr hello::Fn init_shapes[]{
    {0,"dialog_manager","get_id",1020,1078,"local id_counter;return function()",1},
    {0,"dialog_manager","init_new_dialog",14264,16834,"return function(dialog)",0}
};
inline constexpr hello::Fn shapes[]={
    {0,"dialog_manager","uni_dialog_precond",30425,30673,"return function(first_speaker,second_speaker)",0},
    {0,"dialog_manager","told",20952,20995,"return function(PRT_subtable,npc)",0},
    {0,"dialog_manager","is_told",17330,17506,"return function(npc,str)",0},
    {0,"dialog_manager","get_highest_priority_phrase",22930,23497,"return function(PT_subtable,PRT_subtable,npc)",0},
    {0,"dialog_manager","precondition_no_more",17614,17945,"return function(npc,str)",0},
    {0,"dialog_manager","fill_priority_job_table",24175,24246,"return function(actor,npc,dialog_name,phrase_id)",0},
    {0,"dialog_manager","precondition_job_dialogs",25616,25691,"return function(npc,actor,dialog_name,parent_id,id)",0},
    {0,"dialog_manager","precondition_job_dialogs_no_more",25263,25343,"return function(npc,actor,dialog_name,parent_id,id)",0},
    {0,"dialog_manager","precondition_job_dialogs_do_not_know",25431,25479,"return function(npc,actor,dialog_name,parent_id,id)",0},
    {0,"dialog_manager","action_job_dialogs",25796,25890,"return function(npc,actor,dialog_name,id)",0},
    {0,"dialog_manager","fill_priority_information_table",24633,24720,"return function(actor,npc,dialog_name,phrase_id)",0},
    {0,"dialog_manager","precondition_information_dialogs",28839,28930,"return function(npc,actor,dialog_name,parent_id,id)",0},
    {0,"dialog_manager","precondition_information_dialogs_no_more",28455,28543,"return function(npc,actor,dialog_name,parent_id,id)",0},
    {0,"dialog_manager","precondition_information_dialogs_do_not_know",28639,28695,"return function(npc,actor,dialog_name,parent_id,id)",0},
    {0,"dialog_manager","action_information_dialogs",29044,29162,"return function(npc,actor,dialog_name,id)",0},
    {1,"dialogs","npc_freedom",11521,11630,"return function(first_speaker,second_speaker)",0},
    {1,"dialogs","npc_dolg",11681,11787,"return function(first_speaker,second_speaker)",0},
    {3,nullptr,"has_alife_info",4703,4783,"local aa;return function(info_id)",1},
};
inline constexpr hello::Fn anomaly_shapes[]{
    {0,"dialog_manager","fill_priority_anomalies_table",24321,24403,"return function(actor,npc,dialog_name,phrase_id)",0},
    {0,"dialog_manager","precondition_anomalies_dialogs",26420,26705,"return function(npc,actor,dialog_name,parent_id,id)",0},
    {0,"dialog_manager","precondition_anomalies_dialogs_no_more",26046,26131,"return function(npc,actor,dialog_name,parent_id,id)",0},
    {0,"dialog_manager","precondition_anomalies_dialogs_do_not_know",26226,26279,"return function(npc,actor,dialog_name,parent_id,id)",0},
    {0,"dialog_manager","action_anomalies_dialogs",26818,26929,"return function(npc,actor,dialog_name,id)",0},
    {5,"xr_gulag","get_npc_smart",1740,2031,"return function(obj)",0}
};
struct SmartSource{std::vector<orig::Bytes> shapes;lua_CFunction tostring_fn{};};
inline const SmartSource* smart_source(){
    if(!original_surge_task::cop_resource(gulag_input.alias,gulag_input.path,gulag_input.pin))return nullptr;
    static std::optional<SmartSource> cached;
    if(!cached){
        const auto& dm=hello::inputs[0];
        auto dialogue=rd::mounted_current(dm.alias,dm.path,dm.pin),gulag=rd::mounted_current(gulag_input.alias,gulag_input.path,gulag_input.pin);
        if(!dialogue||!gulag)return nullptr;
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return nullptr;auto* vm=scratch.vm;luaL_openlibs(vm);lua_getglobal(vm,"tostring");
        SmartSource out;out.tostring_fn=lua_tocfunction(vm,-1);if(!out.tostring_fn||lua_getupvalue(vm,-1,1))return nullptr;
        for(const auto& f:anomaly_shapes){
            const auto body=std::string(f.prefix)+(f.file==5?*gulag:*dialogue).substr(f.begin,f.end-f.begin);
            lua_settop(vm,0);
            if(luaL_loadbuffer(vm,body.data(),body.size(),"=oxrmp_anomaly_shape")||lua_pcall(vm,0,1,0))return nullptr;
            const auto code=orig::code(vm,1,0,0,512);if(!code)return nullptr;out.shapes.push_back(*code);
        }
        cached=std::move(out);
    }
    return cached?&*cached:nullptr;
}
inline std::optional<Smart> native_smart(const CALifeSimulator& sim,const CAI_Stalker& npc){
    if(!g_pGameLevel||!Level().Server||!g_ai_space||ai().get_alife()!=&sim||!sim.initialized()||
       npc.getDestroy()||!npc.g_Alive()||Level().Objects.net_Find(npc.ID())!=&npc)return {};
    const auto* entity=dynamic_cast<const CSE_ALifeHumanStalker*>(sim.objects().object(npc.ID(),true));
    if(!entity||entity->ID!=npc.ID()||!entity->m_bALifeControl||!entity->m_bOnline||
       !entity->g_Alive()||Level().Server->ID_to_entity(npc.ID())!=entity)return {};
    Smart out;out.npc=entity;out.id=entity->m_smart_terrain_id;
    // Original xr_gulag returns nil only for the unassigned sentinel or a
    // missing lookup. A dangling assigned ID is conservatively unavailable.
    if(out.id==UINT16_MAX)return out;
    const auto* terrain=dynamic_cast<const CSE_ALifeSmartZone*>(sim.objects().object(out.id,true));
    if(!terrain||terrain->ID!=out.id||terrain->ID_Parent!=UINT16_MAX||!terrain->m_bALifeControl||
       !terrain->name_replace()||!stock_registered_contact::key(terrain->name_replace())||
       !ai().get_game_graph()||!ai().game_graph().valid_vertex_id(terrain->m_tGraphID)||
       ai().game_graph().vertex(terrain->m_tGraphID)->level_id()!=sim.graph().level().level_id())return {};
    const auto* online=Level().Server->ID_to_entity(out.id);
    if(terrain->m_bOnline?online!=terrain:online!=nullptr)return {};
    out.entity=terrain;out.name=terrain->name_replace();return stock_universal::valid(out)?std::optional<Smart>(out):std::nullopt;
}
struct SmartQuery{const SmartSource* source;const CALifeSimulator* sim;const CAI_Stalker* npc;Smart witness;bool ok{};};
inline int inspect_smart(lua_State* vm){
    namespace bind=stock_smart_dialogue::binding;
    auto* out=static_cast<SmartQuery*>(lua_touserdata(vm,1));if(!out||!out->source||!out->sim||!out->npc||!lua_checkstack(vm,180))return 0;
    for(unsigned n=0;n<out->source->shapes.size();++n){
        lua_settop(vm,1);const auto& f=anomaly_shapes[n];
        if(!orig::module(vm,f.module)||!orig::raw_member(vm,lua_gettop(vm),f.name))return 0;const int fn=lua_gettop(vm);
        const auto actual=orig::code(vm,fn,0,0,512);
        if(!actual||!(*actual==out->source->shapes[n])||!orig::environment(vm,fn,f.module))return 0;
        if(n==1){
            if(!orig::resolve(vm,fn,"xr_gulag"))return 0;const int resolved=lua_gettop(vm);
            if(!orig::module(vm,"xr_gulag")||!lua_rawequal(vm,resolved,-1)||!orig::resolve(vm,fn,"tostring")||
               lua_tocfunction(vm,-1)!=out->source->tostring_fn||lua_getupvalue(vm,-1,1))return 0;
        }
        if(n+1==out->source->shapes.size()&&(!orig::resolve(vm,fn,"alife")||
           !stock_alife_condition::binding::rooted(vm,lua_gettop(vm),17)))return 0;
    }
    lua_settop(vm,1);lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!orig::raw_member(vm,lua_gettop(vm),"has_alife_info"))return 0;
    const auto* aa=lua_getupvalue(vm,lua_gettop(vm),1);
    if(!aa||std::strcmp(aa,"aa")||!stock_alife_condition::binding::lookup_bound(vm,lua_gettop(vm),out->sim))return 0;
    // Stock npc:id() already agrees with the rooted native game object in
    // healthy hello review. Inspect the same actual server objects here.
    lua_settop(vm,1);const auto* npc=static_cast<const CSE_ALifeHumanStalker*>(out->witness.npc);
    const auto* monster=static_cast<const CSE_ALifeMonsterAbstract*>(npc);
    if(!luabind::get_back_reference(vm,npc)||!bind::exact(vm,lua_gettop(vm),1,monster))return 0;
    if(out->witness.entity){
        lua_settop(vm,1);const auto* zone=static_cast<const CSE_ALifeSmartZone*>(out->witness.entity);
        if(!luabind::get_back_reference(vm,zone)||!bind::exact(vm,lua_gettop(vm),0,static_cast<const CSE_Abstract*>(zone)))return 0;
    }
    const auto current=native_smart(*out->sim,*out->npc);
    out->ok=current&&*current==out->witness;return 0;
}
inline std::optional<Smart> review_smart(lua_State* vm,const CALifeSimulator& sim,const CAI_Stalker& npc){
    const auto* src=smart_source();const auto witness=native_smart(sim,npc);if(!src||!witness||!vm||lua_gethook(vm))return {};
    SmartQuery query{src,&sim,&npc,*witness};const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);const int rc=lua_cpcall(vm,inspect_smart,&query);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !rc&&query.ok?witness:std::nullopt;
}
inline std::optional<Source> read_source(){
    std::array<std::string,5> text;
    for(unsigned n=0;n<5;++n){const auto& pin=hello::inputs[n];auto data=rd::mounted_current(pin.alias,pin.path,pin.pin);if(!data)return {};text[n]=std::move(*data);}
    Source out;struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};
    for(const auto& f:shapes){
        const auto body=std::string(f.prefix)+text[f.file].substr(f.begin,f.end-f.begin);
        lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,body.data(),body.size(),"=oxrmp_universal_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        const auto code=orig::code(scratch.vm,1,f.captures,0,512);if(!code)return {};out.shapes.push_back(*code);
    }
    for(const auto& f:init_shapes){
        auto fragment=text[f.file].substr(f.begin,f.end-f.begin);
        const auto shape=std::string(f.prefix)+fragment;lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,shape.data(),shape.size(),"=oxrmp_universal_init_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        const auto code=orig::code(scratch.vm,1,f.captures,0,512,128);if(!code)return {};out.init_shapes.push_back(*code);
        const auto prefix=std::string(f.prefix);out.initializer+="function "+std::string(f.name)+prefix.substr(prefix.find("function(")+8)+fragment+"\n";
    }
    IReader reader(text[4].data(),text[4].size());CInifile ini(&reader);
    if(!ini.section_exist("list")||ini.line_count("list")>1024)return {};
    unsigned serial=5;
    for(u32 n=0;n<ini.line_count("list");++n){
        pcstr section=nullptr,value=nullptr;if(!ini.r_line("list",n,&section,&value)||!section||!ini.line_exist(section,"category"))return {};
        const std::string group=ini.r_string(section,"category");
        if(group!="hello"&&group!="job"&&group!="anomalies"&&group!="place"&&group!="information")continue;
        ++serial;unsigned category=3;
        for(unsigned i=0;i<3;++i)if(group==names[i])category=i;
        if(category==3)continue;
        if(!ini.line_exist(section,"npc_community")||!ini.line_exist(section,"level")||ini.line_exist(section,"actor_community")||
           ini.line_exist(section,"wounded")||ini.line_exist(section,"once"))return {};
        Row row{std::to_string(serial),section,ini.r_string(section,"npc_community"),{},{}};
        if(!stock_registered_contact::key(row.key)||!stock_registered_contact::key(row.community))return {};
        std::string_view levels=ini.r_string(section,"level");
        while(!levels.empty()){
            const auto comma=levels.find(',');const auto token=stock_registered_contact::trim(levels.substr(0,comma));
            if(!stock_registered_contact::key(token))return {};row.levels.emplace_back(token);
            levels=comma==std::string_view::npos?std::string_view{}:levels.substr(comma+1);
        }
        if(row.levels.empty()||row.levels.size()>2)return {};
        if(ini.line_exist(section,"info")){
            std::string_view info=ini.r_string(section,"info");
            while(!(info=stock_registered_contact::trim(info)).empty()){
                const auto end=info.find_first_of(" \t");const auto token=info.substr(0,end);
                if(token.size()<2||(token.front()!='+'&&token.front()!='-')||!stock_registered_contact::key(token.substr(1)))return {};
                row.flags.emplace_back(std::string(token.substr(1)),token.front()=='+');
                info=end==std::string_view::npos?std::string_view{}:info.substr(end+1);
            }
        }
        if(category==1&&ini.line_exist(section,"smart")){
            row.smart=ini.r_string(section,"smart");if(!stock_registered_contact::key(row.smart))return {};
        }
        if(row.flags.size()>2)return {};out.rows[category].push_back(std::move(row));
    }
    out.max_id=serial;
    return out.rows[0].size()==15&&out.rows[1].size()==24&&out.rows[2].size()==63?std::optional<Source>(std::move(out)):std::nullopt;
}
inline const Source* source(){
    if(!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return nullptr;
    for(const auto& pin:hello::inputs)if(!original_surge_task::cop_resource(pin.alias,pin.path,pin.pin))return nullptr;
    static std::optional<Source> loaded;if(!loaded)loaded=read_source();return loaded?&*loaded:nullptr;
}
inline std::optional<std::string> label(const std::string& key){
    const auto text=StringTable().translate(key.c_str());if(!text.c_str()||text==key.c_str())return {};
    auto out=dialogue_view::label(text.c_str(),dialogue_hud::russian(),dialogue_label_max);
    return valid_dialogue_label(out)?std::optional<std::string>(std::move(out)):std::nullopt;
}
inline bool graph_current(const Source& src,Read& out,const SPhraseDialogData* prepared=nullptr){
    const auto* graph=prepared?prepared:CPhraseDialog::OXRMP_ExistingShared("dm_universal_dialog");
    if(!graph||!graph->IsLoaded()||graph->m_PhraseGraph.vertices().size()!=195||graph->m_iPriority||graph->m_sCaption.size()||
       !md::helper_exact(graph->m_ScriptDialogHelper,{},{},{"dialog_manager.uni_dialog_precond"},""))return false;
    out.graph=graph;std::set<std::string> seen;
    const auto phrase=[&](const std::string& id,const std::string& key,const std::vector<std::string>& pre={},const std::string& action={}){
        const auto* v=graph->m_PhraseGraph.vertex(id.c_str());
        if(!v||!hello::leaf(v->data(),id,key)||!md::helper_exact(*v->data()->GetScriptHelper(),{},{},pre,"",action))return (const CPhraseGraph::CVertex*)nullptr;
        seen.insert(id);return v;
    };
    const auto* entry=phrase("0","dm_universal_actor_start");if(!entry||entry->edges().size()!=4)return false;
    const std::string groups[]{"stalker","bandit","freedom","dolg"};
    unsigned next_id=0;
    for(unsigned j=0;j<4;++j){
        const auto id=std::to_string(j+1),key="dm_universal_npc_start_"+std::to_string(j);
        if(entry->edges()[j].vertex_id()!=id.c_str())return false;
        const auto* npc=phrase(id,key,{"dialogs.npc_"+groups[j]});if(!npc||npc->edges().size()!=4)return false;
        const bool current=groups[j]==out.community;
        if(current){auto text=label(key);if(!text)return false;out.npc_id=id;out.npc_label=*text;}
        for(unsigned c=0;c<3;++c){
            const auto raw=npc->edges()[c].vertex_id().c_str();if(!raw||!stock_registered_contact::key(raw))return false;
            const std::string qid=raw;
            for(char ch:qid)if(ch<'0'||ch>'9')return false;
            if(qid.size()>6)return false;
            const auto n=static_cast<unsigned>(std::stoul(qid));if(!next_id)next_id=n;
            if(n!=next_id||n<6)return false;++next_id;
            const std::string kind=names[c],qkey="dm_"+kind+"_general";
            const auto* q=phrase(qid,qkey,c==1?std::vector<std::string>{"dialogs.npc_stalker"}:std::vector<std::string>{},
                "dialog_manager.fill_priority_"+kind+"_table");
            if(!q||q->edges().size()!=6+src.rows[c].size())return false;
            Question question;question.category=c==0?Category::job:c==1?Category::anomalies:Category::information;question.id=qid;
            const bool show=current&&(c!=1||out.smart.has_value());
            if(show){auto text=label(qkey);if(!text)return false;question.label=*text;}
            for(unsigned k=0;k<6;++k){
                const auto rid=std::to_string(next_id++);const auto* edge=q->edges()[k].vertex_id().c_str();if(!edge||rid!=edge)return false;
                const auto suffix=k%2?"do_not_know":"no_more";
                const auto text="dm_"+kind+"_"+suffix+"_"+std::to_string(k/2+1);
                const auto* v=phrase(rid,text,{"dialog_manager.precondition_"+kind+"_dialogs_"+suffix});
                if(!v||!v->edges().empty())return false;
                if(show){auto translated=label(text);if(!translated)return false;question.replies.push_back({rid,text,*translated,false});}
            }
            std::set<std::string> actual;
            for(unsigned k=6;k<q->edges().size();++k){
                const auto* edge=q->edges()[k].vertex_id().c_str();if(!edge||!actual.insert(edge).second)return false;
                const auto row=std::find_if(src.rows[c].begin(),src.rows[c].end(),[&](const Row& x){return x.id==edge;});
                if(row==src.rows[c].end())return false;
                const auto* v=phrase(row->id,row->key,{"dialog_manager.precondition_"+kind+"_dialogs"},"dialog_manager.action_"+kind+"_dialogs");
                if(!v||!v->edges().empty())return false;
                if(show){auto translated=label(row->key);if(!translated)return false;question.replies.push_back({row->id,row->key,*translated,true});}
            }
            if(show)out.questions.push_back(std::move(question));
        }
        const auto exit=std::to_string(next_id++);if(npc->edges().back().vertex_id()!=exit.c_str())return false;
        const auto* leave=phrase(exit,"dm_universal_actor_exit");if(!leave||!leave->edges().empty())return false;
        if(current){auto text=label("dm_universal_actor_exit");if(!text)return false;out.exit_id=exit;out.exit_label=*text;}
    }
    return seen.size()==195&&out.questions.size()==(out.smart?3u:2u);
}
inline bool exact_list(lua_State* vm,int table,const char* key,const std::vector<std::string>& list){
    if(!orig::raw_member(vm,table,key)||!rd::plain(vm,lua_gettop(vm),static_cast<unsigned>(list.size())))return false;
    const int idx=lua_gettop(vm);for(unsigned n=0;n<list.size();++n){
        lua_rawgeti(vm,idx,n+1);if(!rd::text(vm,lua_gettop(vm),list[n]))return false;lua_pop(vm,1);
    }
    lua_pop(vm,1);return true;
}
inline bool row_current(lua_State* vm,int table,const Row& row,bool anomalies){
    if(!orig::raw_member(vm,table,row.id.c_str()))return false;const int at=lua_gettop(vm);
    if(!rd::plain(vm,at,anomalies?9u:8u)||!rd::field_text(vm,at,"id",row.id)||!rd::field_text(vm,at,"name",row.key)||
       !rd::field_text(vm,at,"wounded","false")||!rd::field_text(vm,at,"once","always")||!rd::field_text(vm,at,"actor_community","not_set")||
       (anomalies&&!rd::field_text(vm,at,"smart",row.smart))||
       !exact_list(vm,at,"npc_community",{row.community})||!exact_list(vm,at,"level",row.levels)||
       !orig::raw_member(vm,at,"info")||!rd::plain(vm,lua_gettop(vm),static_cast<unsigned>(row.flags.size())))return false;
    const int info=lua_gettop(vm);
    for(unsigned n=0;n<row.flags.size();++n){
        lua_settop(vm,info);lua_rawgeti(vm,info,n+1);const int field=lua_gettop(vm);
        if(!rd::plain(vm,field,2)||!rd::field_text(vm,field,"name",row.flags[n].first)||!orig::raw_member(vm,field,"required")||
           !lua_isboolean(vm,-1)||bool(lua_toboolean(vm,-1))!=row.flags[n].second)return false;
    }
    lua_settop(vm,table);return true;
}
// The stock initializer uses the live per-category Lua table enumeration
// order and one shared id_counter. Execute its exact mounted original body
// in a scratch VM with ONLY those value tables and a bounded graph collector;
// publish the complete native SPhraseDialogData in the real shared pool.
struct Init{
    const Source* source{};const std::function<bool()>* accepted{};std::string community;
    unsigned base{};std::array<std::vector<std::string>,3> order;bool ok{},fault{};
};
inline bool construct(hello::Prepared& prepared,const Init& init){
    if(!prepared.graph||!init.base||!init.source)return false;
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return false;auto* vm=scratch.vm;luaL_openlibs(vm);
    std::string program="local id_counter="+std::to_string(init.base)+"\nlocal phrase_table={job={},anomalies={},information={}}\n";
    for(unsigned c=0;c<3;++c){
        const auto& rows=init.source->rows[c];if(init.order[c].size()!=rows.size())return false;
        for(const auto& id:init.order[c]){
            const auto r=std::find_if(rows.begin(),rows.end(),[&](const Row& x){return x.id==id;});
            if(r==rows.end()||!stock_registered_contact::key(r->id)||!stock_registered_contact::key(r->key))return false;
            const std::string table="phrase_table."+std::string(names[c]);
            program+=table+"[#"+table+"+1]={id=\""+r->id+"\",name=\""+r->key+"\"}\n";
        }
    }
    program+=R"LUA(
local pairs=ipairs
local function printf(...) end
local nodes={}
local by_id={}
local dialog={}
function dialog:AddPhrase(text,id,parent,goodwill)
    if parent~="" then
        local p=by_id[parent]
        p.next[#p.next+1]=id
    end
    if by_id[id]~=nil then return nil end
    local f={text=text,id=id,goodwill=goodwill,pre={},actions={},next={}}
    by_id[id]=f
    nodes[#nodes+1]=f
    function f:GetPhraseScript() return self end
    function f:AddPrecondition(name) self.pre[#self.pre+1]=name end
    function f:AddAction(name) self.actions[#self.actions+1]=name end
    return f
end
)LUA";
    program+=init.source->initializer;
    program+="init_new_dialog(dialog)\nreturn nodes,id_counter";
    if(luaL_loadbuffer(vm,program.data(),program.size(),"=oxrmp_original_universal_initialization"))return false;
    lua_createtable(vm,0,2);const int env=lua_gettop(vm);
    for(const char* key:{"ipairs","tostring"}){lua_getglobal(vm,key);if(!lua_isfunction(vm,-1))return false;lua_setfield(vm,env,key);}
    if(!lua_setfenv(vm,1)||lua_pcall(vm,0,2,0)||!rd::plain(vm,1,195)||lua_type(vm,2)!=LUA_TNUMBER||lua_tonumber(vm,2)!=init.base+88)return false;
    struct Node{std::string id,key;std::vector<std::string> pre,actions,next;};std::vector<Node> nodes;
    const auto get=[&](int at,const char* key)->std::optional<std::string>{
        if(!orig::raw_member(vm,at,key)||lua_type(vm,-1)!=LUA_TSTRING)return {};
        std::size_t n=0;const char* value=lua_tolstring(vm,-1,&n);if(!value||n>128)return {};std::string result(value,n);lua_pop(vm,1);return result;
    };
    for(int n=1;n<=195;++n){
        lua_settop(vm,2);lua_rawgeti(vm,1,n);const int row=lua_gettop(vm);
        auto id=get(row,"id"),key=get(row,"text");
        if(!id||!key||!stock_registered_contact::key(*id)||!stock_registered_contact::key(*key)||
           !orig::raw_member(vm,row,"goodwill")||lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=-10000)return false;
        Node out{*id,*key};
        for(auto* list:{&out.pre,&out.actions,&out.next}){
            const auto field=list==&out.pre?"pre":list==&out.actions?"actions":"next";
            if(!orig::raw_member(vm,row,field)||!orig::plain(vm,-1)||lua_objlen(vm,-1)>(list==&out.next?69u:1u))return false;
            const int tbl=lua_gettop(vm);const auto count=lua_objlen(vm,tbl);
            for(unsigned k=1;k<=count;++k){
                lua_rawgeti(vm,tbl,k);std::size_t size=0;const auto* raw=lua_tolstring(vm,-1,&size);
                if(!raw||size>128||!size)return false;list->emplace_back(raw,size);lua_pop(vm,1);
            }
            lua_pop(vm,1);
        }
        nodes.push_back(std::move(out));
    }
    for(const auto& node:nodes){
        if(prepared.graph->m_PhraseGraph.vertex(node.id.c_str()))return false;
        auto* p=xr_new<CPhrase>();p->SetID(node.id.c_str());p->SetText(node.key.c_str());p->SetGoodwillLevel(-10000);
        for(const auto& pre:node.pre)p->GetScriptHelper()->AddPrecondition(pre.c_str());
        for(const auto& action:node.actions)p->GetScriptHelper()->AddAction(action.c_str());
        prepared.graph->m_PhraseGraph.add_vertex(p,shared_str(node.id.c_str()));
    }
    for(const auto& node:nodes){
        std::set<std::string> edges;
        for(const auto& next:node.next){
            if(!edges.insert(next).second||!prepared.graph->m_PhraseGraph.vertex(next.c_str()))return false;
            prepared.graph->m_PhraseGraph.add_edge(shared_str(node.id.c_str()),shared_str(next.c_str()),0.f);
        }
    }
    prepared.graph->m_ScriptDialogHelper.AddPrecondition("dialog_manager.uni_dialog_precond");
    prepared.graph->SetLoad();
    Read checked;checked.community=init.community;
    if(!graph_current(*init.source,checked,prepared.graph))return false;
    // The full structural validator enforces the contiguous generated
    // ranges; independently anchor their FIRST value to the live counter.
    const auto* first=prepared.graph->m_PhraseGraph.vertex("1");
    return first&&!first->edges().empty()&&first->edges().front().vertex_id()==std::to_string(init.base+1).c_str();
}
inline int initialize_graph(lua_State* vm){
    auto* out=static_cast<Init*>(lua_touserdata(vm,1));
    if(!out||!out->source||!out->accepted||!lua_checkstack(vm,180)||!(*out->accepted)()||CPhraseDialog::OXRMP_ExistingShared("dm_universal_dialog"))return 0;
    if(!orig::module(vm,"dialog_manager"))return 0;const int dm=lua_gettop(vm);
    // init_new_dialog sets its module-global 'phrase' on each stock AddPhrase.
    // The final repeated row returns nil; require the existing field nil too.
    if(!orig::raw_member(vm,dm,"phrase")||!lua_isnil(vm,-1))return 0;lua_pop(vm,1);
    int counter=0;
    for(unsigned n=0;n<2;++n){
        const auto& f=init_shapes[n];
        if(!orig::raw_member(vm,dm,f.name))return 0;const int fn=lua_gettop(vm);
        const auto code=orig::code(vm,fn,f.captures,0,512,128);
        if(!code||!(*code==out->source->init_shapes[n])||!orig::environment(vm,fn,f.module))return 0;
        lua_settop(vm,fn);
        if(n==0){
            counter=fn;const auto* up=lua_getupvalue(vm,fn,1);if(!up||std::strcmp(up,"id_counter")||lua_type(vm,-1)!=LUA_TNUMBER)return 0;
            const auto actual=lua_tonumber(vm,-1);
            if(!std::isfinite(actual)||actual<out->source->max_id||actual>100000||actual!=static_cast<unsigned>(actual))return 0;
            out->base=static_cast<unsigned>(actual);lua_pop(vm,1);
        }
    }
    if(!counter||!orig::raw_member(vm,dm,"phrase_table")||!orig::plain(vm,lua_gettop(vm)))return 0;
    const int phrases=lua_gettop(vm);
    for(unsigned c=0;c<3;++c){
        lua_settop(vm,phrases);const auto& rows=out->source->rows[c];
        if(!orig::raw_member(vm,phrases,names[c])||!rd::plain(vm,lua_gettop(vm),static_cast<unsigned>(rows.size())))return 0;
        const int cat=lua_gettop(vm);
        for(const auto& row:rows)if(!row_current(vm,cat,row,c==1))return 0;
        lua_pushnil(vm);
        while(lua_next(vm,cat)){
            const char* key=lua_type(vm,-2)==LUA_TSTRING?lua_tostring(vm,-2):nullptr;
            if(!key||out->order[c].size()>=rows.size()||std::none_of(rows.begin(),rows.end(),[&](const Row& x){return x.id==key;}))return 0;
            out->order[c].emplace_back(key);lua_pop(vm,1);
        }
    }
    hello::Prepared graph;
    if(!construct(graph,*out)||!(*out->accepted)()||CPhraseDialog::OXRMP_ExistingShared("dm_universal_dialog"))return 0;
    // Publish only after the actual source initializer produced every
    // expected native vertex, link and script metadata. Update the same
    // original Lua upvalue exactly once; no category cache or RNG touched.
    auto* field=lua_getupvalue(vm,counter,1);
    if(!field||std::strcmp(field,"id_counter")||lua_tonumber(vm,-1)!=out->base)return 0;lua_pop(vm,1);
    if(!CPhraseDialog::OXRMP_PublishUniversal(graph.graph))return 0;
    out->fault=true;graph.graph=nullptr;
    lua_pushinteger(vm,out->base+88);field=lua_setupvalue(vm,counter,1);
    if(!field||std::strcmp(field,"id_counter"))return 0;
    field=lua_getupvalue(vm,counter,1);if(!field||std::strcmp(field,"id_counter")||lua_tonumber(vm,-1)!=out->base+88)return 0;
    Read checked;checked.community=out->community;
    if(!graph_current(*out->source,checked))return 0;
    out->fault=false;out->ok=true;return 0;
}
struct Initialization{bool ready{},fault{};};
inline Initialization initialize(CActor& actor,CAI_Stalker& npc,CUIXml& xml,CONST_XML_NODE node,const std::function<bool()>& accepted){
    if(!node||xml.IsErrored()||!md::same_text(xml.ReadAttrib(node,"id",nullptr),"dm_universal_dialog")||
       !md::same_text(xml.Read(node,"init_func",0,nullptr),"dialog_manager.init_new_dialog")||
       xml.GetNodesNum(node,"init_func")!=1||xml.GetNodesNum(node,"precondition")!=1||
       !md::same_text(xml.Read(node,"precondition",0,nullptr),"dialog_manager.uni_dialog_precond")||
       xml.ReadAttribInt(node,"priority",0)||!md::absent(xml,node,{"caption","phrase_list","action","has_info","dont_has_info","give_info","disable_info","script_text"})||
       !accepted()||!hello::review(actor,npc))return {};
    const auto* src=source();const auto group=npc.CharacterInfo().Community().id();
    if(!src||!group.c_str())return {};
    const std::string community=group.c_str();
    if(community!="stalker"&&community!="bandit"&&community!="freedom"&&community!="dolg")return {};
    if(CPhraseDialog::OXRMP_ExistingShared("dm_universal_dialog")){
        Read checked;checked.community=community;return {graph_current(*src,checked),false};
    }
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return {};
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return {};
    Init init{src,&accepted,community};const int top=lua_gettop(vm);
    const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;lua_gc(vm,LUA_GCSTOP,0);
    const int rc=lua_cpcall(vm,initialize_graph,&init);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return {!rc&&init.ok,init.fault};
}
struct Query{
    const Source* src{};const CALifeSimulator* sim{};const std::map<std::string,bool>* info{};
    u16 npc{};const CAI_Stalker* npc_object{};Read* out{};const Read* expected{};std::optional<Category> category;
    const std::function<bool()>* accepted{};std::optional<Reply> answer;bool ok{},mutated{};
};
inline int inspect(lua_State* vm){
    auto* a=static_cast<Query*>(lua_touserdata(vm,1));if(!a||!lua_checkstack(vm,180))return 0;
    for(unsigned i=0;i<a->src->shapes.size();++i){
        lua_settop(vm,1);const auto& f=shapes[i];
        if(f.module){if(!orig::module(vm,f.module))return 0;}else lua_pushvalue(vm,LUA_GLOBALSINDEX);
        if(!orig::raw_member(vm,lua_gettop(vm),f.name))return 0;const int fn=lua_gettop(vm);
        const auto bytes=orig::code(vm,fn,f.captures,0,512);
        if(!bytes||!(*bytes==a->src->shapes[i])||!orig::environment(vm,fn,f.module))return 0;
        if(f.captures){
            const auto* up=lua_getupvalue(vm,fn,1);if(!up||std::strcmp(up,"aa")||
               !stock_alife_condition::binding::exact_binding(vm,lua_gettop(vm),a->sim))return 0;
        }
    }
    lua_settop(vm,1);if(!orig::module(vm,"dialog_manager"))return 0;const int dm=lua_gettop(vm);
    // Canonical stock level/info helpers must resolve from this actual
    // priority body to the native-verified globals, not a local override.
    if(!orig::raw_member(vm,dm,"calculate_priority"))return 0;const int calc=lua_gettop(vm);
    for(const char* key:{"level","has_alife_info"}){
        if(!orig::resolve(vm,calc,key))return 0;const int resolved=lua_gettop(vm);
        lua_pushvalue(vm,LUA_GLOBALSINDEX);if(!orig::raw_member(vm,lua_gettop(vm),key)||!lua_rawequal(vm,resolved,-1))return 0;
    }
    lua_settop(vm,dm);
    if(!orig::raw_member(vm,dm,"phrase_table")||!orig::plain(vm,lua_gettop(vm)))return 0;const int phrases=lua_gettop(vm);
    if(!orig::raw_member(vm,dm,"priority_table")||!orig::plain(vm,lua_gettop(vm)))return 0;const int priorities=lua_gettop(vm);
    for(auto& q:a->out->questions){
        lua_settop(vm,priorities);const auto* cat=name(q.category);const auto& rows=a->src->rows[q.category==Category::job?0:q.category==Category::anomalies?1:2];
        if(!orig::raw_member(vm,phrases,cat)||!rd::plain(vm,lua_gettop(vm),static_cast<unsigned>(rows.size())))return 0;
        const int source=lua_gettop(vm);q.cache.catalogue=lua_topointer(vm,source);
        for(const auto& row:rows){
            lua_settop(vm,source);if(!row_current(vm,source,row,q.category==Category::anomalies))return 0;
            auto value=priority(row,a->out->community,a->out->level,*a->info);if(!value)return 0;
            q.cache.values.emplace(row.id,*value);
        }
        lua_settop(vm,priorities);
        if(!orig::raw_member(vm,priorities,cat)||!orig::plain(vm,lua_gettop(vm)))return 0;const int table=lua_gettop(vm);q.cache.table=lua_topointer(vm,table);
        lua_rawgeti(vm,table,a->npc);const int owner=lua_gettop(vm);
        if(!lua_isnil(vm,owner)){
            if(!orig::plain(vm,owner))return 0;q.cache.owner=lua_topointer(vm,owner);lua_pushnil(vm);
            while(lua_next(vm,owner)){
                const auto* key=lua_type(vm,-2)==LUA_TSTRING?lua_tostring(vm,-2):nullptr;if(!key)return 0;
                if(!std::strcmp(key,"told")||!std::strcmp(key,"ignore_once")){
                    if(!lua_isboolean(vm,-1))return 0;(!std::strcmp(key,"told")?q.cache.told:q.cache.ignore)=lua_toboolean(vm,-1)?1:0;
                }else if(!q.cache.values.count(key)||lua_type(vm,-1)!=LUA_TNUMBER)return 0;
                else{
                    const auto p=lua_tonumber(vm,-1);if(p!= -1&&p!=2&&p!=3)return 0;
                    q.cache.old.emplace(key,static_cast<int>(p));
                }
                lua_pop(vm,1);
            }
        }
        int maximum=-1;for(const auto& [id,p]:q.cache.values)maximum=std::max(maximum,p);
        std::optional<Decision> anomaly_decision;
        if(q.category==Category::anomalies){
            if(!a->out->smart)return 0;
            Anomaly proof;proof.filled=q.cache.values;
            for(const auto& reply:q.replies)if(reply.authored)proof.order.push_back(reply.id);
            for(const auto& row:rows)if(a->out->smart->entity&&row.smart==a->out->smart->name)proof.masked.insert(row.id);
            anomaly_decision=decide_anomalies(proof,q.cache.told);if(!anomaly_decision)return 0;
            q.cache.values=anomaly_decision->values;q.anomaly=std::move(proof);
        }
        q.replies.erase(std::remove_if(q.replies.begin(),q.replies.end(),[&](const Reply& r){
            if(r.authored){
                if(anomaly_decision)return !anomaly_decision->authored.count(r.id);
                const auto at=q.cache.values.find(r.id);return q.cache.told==1||at==q.cache.values.end()||at->second<0||at->second!=maximum;
            }
            const bool more=r.key.find("_no_more_")!=std::string::npos;
            return anomaly_decision?(more?!anomaly_decision->more:!anomaly_decision->unknown):(more?q.cache.told!=1:maximum>=0);
        }),q.replies.end());
        // The real CPhraseDialog::SayPhrase sorts its eligible NPC pointer
        // list by stock GoodwillLevel before the AI consumes Random.randI.
        // Reproduce that exact native ordering, even for equal priorities.
        PHRASE_VECTOR ordered;
        const auto* graph=static_cast<const SPhraseDialogData*>(a->out->graph);
        for(const auto& r:q.replies){const auto* v=graph->m_PhraseGraph.vertex(r.id.c_str());if(!v||!v->data())return 0;ordered.push_back(v->data());}
        std::sort(ordered.begin(),ordered.end(),[](const CPhrase* a,const CPhrase* b){return a->GoodwillLevel()>b->GoodwillLevel();});
        std::vector<Reply> sorted;for(const auto* p:ordered){
            const auto found=std::find_if(q.replies.begin(),q.replies.end(),[&](const Reply& x){return p->GetID()==x.id.c_str();});
            if(found==q.replies.end())return 0;sorted.push_back(*found);
        }
        q.replies=std::move(sorted);
    }
    if(!stock_universal::valid(*a->out))return 0;
    if(!a->category){a->ok=true;return 0;}
    if(!a->expected||!(*a->expected==*a->out)||!a->accepted||!(*a->accepted)())return 0;
    const auto choice=std::find_if(a->out->questions.begin(),a->out->questions.end(),[&](const Question& q){return q.category==*a->category;});
    if(choice==a->out->questions.end()||choice->replies.empty())return 0;
    lua_settop(vm,priorities);if(!orig::raw_member(vm,priorities,name(*a->category))||lua_topointer(vm,-1)!=choice->cache.table)return 0;
    const int table=lua_gettop(vm);lua_rawgeti(vm,table,a->npc);const int old=lua_gettop(vm);
    if(choice->cache.owner?(lua_topointer(vm,old)!=choice->cache.owner):!lua_isnil(vm,old))return 0;
    // Exact original category fill then NPC priority selection. Prepare a
    // brand new owner table privately; preserve an existing table's identity.
    if(!(*a->accepted)())return 0;
    if(*a->category==Category::anomalies){
        const auto current=a->npc_object?native_smart(*a->sim,*a->npc_object):std::nullopt;
        if(!current||!(current==a->out->smart))return 0;
    }
    int row=old;if(!choice->cache.owner){lua_createtable(vm,0,static_cast<int>(choice->cache.values.size()+2));row=lua_gettop(vm);}
    if(choice->cache.owner)a->mutated=true;
    for(const auto& [id,p]:choice->cache.values){lua_pushlstring(vm,id.data(),id.size());lua_pushinteger(vm,p);lua_rawset(vm,row);}
    if(!choice->cache.owner){lua_pushvalue(vm,row);a->mutated=true;lua_rawseti(vm,table,a->npc);}
    lua_rawgeti(vm,table,a->npc);if(!lua_rawequal(vm,row,-1))return 0;lua_pop(vm,1);
    for(const auto& [id,p]:choice->cache.values){
        if(!orig::raw_member(vm,row,id.c_str())||lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=p)return 0;lua_pop(vm,1);
    }
    // In the native host dialogue, fill and edge predicates precede NPC
    // RNG, then the selected authored reply sets told/ignore_once.
    a->answer=choice->replies[Random.randI(0,static_cast<int>(choice->replies.size()))];
    if(a->answer->authored){
        lua_pushliteral(vm,"ignore_once");lua_pushboolean(vm,1);lua_rawset(vm,row);
        lua_pushliteral(vm,"told");lua_pushboolean(vm,1);lua_rawset(vm,row);
    }
    for(const char* k:{"ignore_once","told"}){
        if(!orig::raw_member(vm,row,k))return 0;
        const int prior=!std::strcmp(k,"told")?choice->cache.told:choice->cache.ignore;
        const int want=a->answer->authored?1:prior;
        if(want<0?!lua_isnil(vm,-1):(!lua_isboolean(vm,-1)||bool(lua_toboolean(vm,-1))!=bool(want)))return 0;lua_pop(vm,1);
    }
    a->ok=true;return 0;
}
struct Result{std::optional<Read> read;std::optional<Reply> answer;bool fault{};};
inline std::optional<std::map<std::string,bool>> observed_flags(const std::set<std::string>& known){
    const auto* src=source();if(!src)return {};
    std::map<std::string,bool> out;
    for(const auto& rows:src->rows)for(const auto& row:rows)for(const auto& check:row.flags)
        out.emplace(check.first,known.count(check.first)!=0);
    return out;
}
inline Result review(CActor& actor,CAI_Stalker& npc,const std::map<std::string,bool>& info,
    const Read* expected=nullptr,std::optional<Category> category={},const std::function<bool()>* accepted=nullptr){
    if(!g_actor||g_actor!=&actor||!hello::review(actor,npc)||!g_ai_space||!ai().get_alife()||!Level().name().c_str()||
       !GEnv.ScriptEngine||!stock_level_condition::review(GEnv.ScriptEngine->lua(),"dialogs.level_zaton",Level().name().c_str()))return {};
    const auto* src=source();const auto group=npc.CharacterInfo().Community().id();
    if(!src||!group.c_str())return {};
    Read out;out.community=group.c_str();out.level=Level().name().c_str();
    if(out.community!="stalker"&&out.community!="bandit"&&out.community!="freedom"&&out.community!="dolg")return {};
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return {};
    if(out.community=="stalker"&&(!expected||expected->smart))out.smart=review_smart(vm,*ai().get_alife(),npc);
    const auto attempt=[&](Read candidate)->Result{
        if(!graph_current(*src,candidate))return {};
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        Query q{src,ai().get_alife(),&info,npc.ID(),&npc,&candidate,expected,category,accepted};
        lua_gc(vm,LUA_GCSTOP,0);const int rc=lua_cpcall(vm,inspect,&q);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        if(rc||!q.ok)return {{},{},q.mutated};
        return {std::move(candidate),std::move(q.answer),false};
    };
    auto result=attempt(out);
    // Unknown anomaly cache/text does not hide otherwise exact job/news.
    // A held frame or accepted choice never falls back to another catalogue.
    if(!result.read&&!result.fault&&out.smart&&!expected&&!category){out.smart.reset();result=attempt(std::move(out));}
    return result;
}
}
