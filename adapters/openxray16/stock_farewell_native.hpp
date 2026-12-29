#pragma once
#include "stock_dynamic_hello_native.hpp"
#include "stock_dialogue_graph.hpp"
#include "stock_farewell_translation_binding.hpp"
// The stock actor_break_dialog label is generated at catalogue display.
// Only the actual original mounted function and its one live rnd upvalue
// are admitted. No script_text or dialogue/action callback is executed.
namespace oxrmp::stock_farewell {
namespace orig=ground_native::cop_supply;
namespace rd=stock_dynamic_reward::detail;
namespace md=typed_stock_quest::metadata;
namespace sd=stock_dialogue;
inline const orig::Bytes* installed(){
    const auto& input=stock_dynamic_hello::inputs[0];
    if(!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!original_surge_task::cop_resource(input.alias,input.path,input.pin))return nullptr;
    static std::optional<orig::Bytes> shape;
    if(!shape){
        auto source=rd::mounted_current(input.alias,input.path,input.pin);if(!source)return nullptr;
        const auto body=std::string("local rnd;return function()")+source->substr(30083,30364-30083);
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm||luaL_loadbuffer(scratch.vm,body.data(),body.size(),"=oxrmp_original_farewell")||lua_pcall(scratch.vm,0,1,0))return nullptr;
        shape=orig::code(scratch.vm,1,1);
    }
    return shape?&*shape:nullptr;
}
struct Query{
    const orig::Bytes* shape{};sd::FarewellRead result{};const sd::FarewellRead* expected{};
    const std::function<bool()>* accepted{};bool ok{};
};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Query*>(lua_touserdata(vm,1));if(!out||!out->shape||!lua_checkstack(vm,48))return 0;
    if(!orig::module(vm,"dialog_manager")||!orig::raw_member(vm,lua_gettop(vm),"create_bye_phrase"))return 0;
    const int fn=lua_gettop(vm);const auto actual=orig::code(vm,fn,1);
    if(!actual||!(*actual==*out->shape)||!orig::environment(vm,fn,"dialog_manager"))return 0;
    const auto* up=lua_getupvalue(vm,fn,1);
    if(!up||std::strcmp(up,"rnd")||lua_type(vm,-1)!=LUA_TNUMBER)return 0;
    const auto seed=lua_tonumber(vm,-1);
    if(seed<0||seed>99||seed!=static_cast<unsigned>(seed))return 0;
    lua_pop(vm,1);out->result={lua_topointer(vm,fn),static_cast<unsigned>(seed)};
    if(!orig::resolve(vm,fn,"math"))return 0;
    const int math=lua_gettop(vm);lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!orig::raw_member(vm,lua_gettop(vm),"math")||!lua_rawequal(vm,math,-1)||
       !orig::resolve(vm,fn,"game")||!stock_farewell_translation::exact(vm,lua_gettop(vm)))return 0;
    unsigned draw=0;
    if(!GEnv.ScriptEngine||!GEnv.ScriptEngine->OXRMP_StockFarewellRandom(false,draw))return 0;
    if(out->expected){
        // No RNG or rnd write before the final authenticated Begin. Stock
        // selects one phrase at catalogue display and reuses the same rnd
        // on all later visits until its own normal script resets it.
        if(!(out->result==*out->expected)||!out->accepted||!(*out->accepted)())return 0;
        if(!out->result.seed){
            if(!GEnv.ScriptEngine->OXRMP_StockFarewellRandom(true,draw)||!draw||draw>99)return 0;
            lua_pushinteger(vm,draw);const auto* field=lua_setupvalue(vm,fn,1);
            if(!field||std::strcmp(field,"rnd"))return 0;
            const auto* verify=lua_getupvalue(vm,fn,1);
            if(!verify||std::strcmp(verify,"rnd")||lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=draw)return 0;
            lua_pop(vm,1);out->result.seed=draw;
        }
    }
    out->ok=true;return 0;
}
inline std::optional<sd::FarewellRead> review(const sd::FarewellRead* expected=nullptr,const std::function<bool()>* accepted=nullptr){
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return {};
    const auto* shape=installed();auto* vm=GEnv.ScriptEngine->lua();if(!shape||!vm||lua_gethook(vm))return {};
    Query q{shape,{},expected,accepted};const int top=lua_gettop(vm);
    const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;lua_gc(vm,LUA_GCSTOP,0);
    const int rc=lua_cpcall(vm,inspect,&q);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !rc&&q.ok?std::optional<sd::FarewellRead>(q.result):std::nullopt;
}
inline std::optional<sd::FarewellRead> from_source(CUIXml& xml,CONST_XML_NODE node){
    if(!node||xml.IsErrored()||!md::same_text(xml.ReadAttrib(node,"id",nullptr),"actor_break_dialog")||
       xml.ReadAttribInt(node,"priority",0)!=-5||xml.GetNodesNum(node,"phrase_list")!=1||
       !md::absent(xml,node,{"caption","init_func","action","precondition","has_info","dont_has_info","give_info","disable_info","script_text"}))return {};
    const auto list=xml.NavigateToNode(node,"phrase_list",0);
    if(!list||xml.GetNodesNum(list,"phrase")!=1)return {};
    const auto n=xml.NavigateToNode(list,"phrase",0);
    if(!n||!md::same_text(xml.ReadAttrib(n,"id",nullptr),"0")||xml.GetNodesNum(n,"text")!=1||
       !md::same_text(xml.Read(n,"text",0,nullptr),"actor_break_dialog_0")||xml.GetNodesNum(n,"script_text")!=1||
       !md::same_text(xml.Read(n,"script_text",0,nullptr),"dialog_manager.create_bye_phrase")||
       xml.GetNodesNum(n,"is_final")!=1||xml.ReadInt(n,"is_final",0,0)!=1||
       xml.GetNodesNum(n,"action")!=1||!md::same_text(xml.Read(n,"action",0,nullptr),"dialogs.break_dialog")||
       !md::absent(xml,n,{"next","precondition","has_info","dont_has_info","give_info","disable_info"}))return {};
    // The pinned static phrase_list loader does not invoke script_text or
    // callbacks. Check the actual shared native resource after loading.
    CPhraseDialog actual;actual.Load("actor_break_dialog");const auto* data=actual.get_sd();
    if(!data||!data->IsLoaded()||data->m_iPriority!=-5||data->m_sCaption.size()||
       data->m_PhraseGraph.vertices().size()!=1||!md::helper_exact(data->m_ScriptDialogHelper,{},{},{},""))return {};
    const auto* root=data->m_PhraseGraph.vertex("0");if(!root||!root->edges().empty())return {};
    auto* phr=root->data();
    if(!phr||typeid(*phr)!=typeid(CPhrase)||phr->GetID()!="0"||!phr->IsFinalizer()||
       phr->GoodwillLevel()!=-10000||!md::same_text(phr->GetText(),"actor_break_dialog_0")||
       !phr->OXRMP_HasDynamicText()||!md::same_text(phr->OXRMP_DynamicTextId(),"dialog_manager.create_bye_phrase")||
       !md::helper_exact(*phr->GetScriptHelper(),{},{},{},"","dialogs.break_dialog"))return {};
    return review();
}
}
