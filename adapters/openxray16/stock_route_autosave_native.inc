#include "stock_route_autosave.hpp"
#include <set>
#include "stock_save_request.hpp"
#include "stock_route_autosave_binding.hpp"
#include "Actor_Flags.h"
#include "PhraseDialog.h"
#include "PhraseScript.h"
#include "xrEngine/StringTable/StringTable.h"
#include "ai/stalker/ai_stalker.h"
#include "party_rollback_hooks.hpp"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
#include "stock_registry_xml_pins.hpp"
#include "stock_alife_condition_native.hpp"
#include "stock_actor_wallet_binding_native.hpp"
#include "managed_scripted_emission.hpp"
#include "private_route_hooks.hpp"
#endif
namespace oxrmp::stock_route_autosave {
namespace {
bool shared_native_host()noexcept{
    return party_rollback::menu_host_marked()&&!dropin_local::opt_in()&&native::is_host()&&native::shared_campaign();
}
void refused()noexcept{
    try{native::talk_local(journal_view::tr(dialogue_hud::russian(),"Departure save not verified. Wait for the party and select the route again.",
        u8"Сохранение перед переходом не подтверждено. Дождитесь отряда и снова выберите переход."));}catch(...){}
}
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
namespace orig=ground_native::cop_supply;
using orig::Bytes;using orig::Pin;
inline constexpr Pin effects_pin{"xr_effects.script",92841,UINT64_C(0x67fd981c414a29b0),
    {{0xac,0x7e,0x43,0xd9,0xd2,0x90,0xe4,0xcd,0x3c,0x7a,0xf1,0x31,0xeb,0x66,0xb0,0xf8,0xf9,0xa9,0xaa,0x63}}};
struct Expected{Bytes wrapper,save;};
std::optional<Expected> source(const Rule& r){
    using stock_alife_condition::detail::mounted_slice;
    const auto wrapper=mounted_slice(stock_alife_condition::detail::inputs[0],r.begin,r.end);
    const auto effect=mounted_slice(effects_pin,62007,62299);
    if(!wrapper||!effect)return {};
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};
    const auto load=[&](const std::string& code)->std::optional<Bytes>{lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_route_autosave")||lua_pcall(scratch.vm,0,1,0))return {};
        return orig::code(scratch.vm,1,0);};
    const auto w=load("return function(first_speaker,second_speaker)"+*wrapper);
    const auto s=load("return function(actor,npc,p)"+*effect);
    if(!w||!s)return {};return Expected{*w,*s};
}
struct Read{const Rule* rule;const Expected* expected;const CScriptGameObject* actor;bool exact{};};
int inspect(lua_State* vm){
    auto* out=static_cast<Read*>(lua_touserdata(vm,1));if(!out||!out->rule||!out->expected||!out->actor||!lua_checkstack(vm,160))return 0;
    if(!orig::module(vm,"dialogs")||!orig::raw_member(vm,lua_gettop(vm),out->rule->callback.data()))return 0;
    const int wrapper=lua_gettop(vm);const auto actual=orig::code(vm,wrapper,0);
    if(!actual||!(*actual==out->expected->wrapper)||!orig::environment(vm,wrapper,"dialogs")||!orig::resolve(vm,wrapper,"db"))return 0;
    const int db=lua_gettop(vm);
    if(!orig::module(vm,"db")||!lua_rawequal(vm,db,-1)||!orig::raw_member(vm,db,"actor")||
       !stock_actor_wallet_condition::binding::exact_object(vm,lua_gettop(vm),out->actor)||!orig::resolve(vm,wrapper,"xr_effects"))return 0;
    const int effects=lua_gettop(vm);
    if(!orig::module(vm,"xr_effects")||!lua_rawequal(vm,effects,-1)||!orig::raw_member(vm,effects,"scenario_autosave"))return 0;
    const int fn=lua_gettop(vm);const auto body=orig::code(vm,fn,0);
    if(!body||!(*body==out->expected->save)||!orig::environment(vm,fn,"xr_effects")||!orig::resolve(vm,fn,"IsImportantSave")||
       !stock_route_autosave::binding::exact(vm,lua_gettop(vm)))return 0;
    out->exact=true;return 0;
}
bool loaded_script(const Rule& r,const CActor& actor){
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
    auto* vm=GEnv.ScriptEngine->lua();const auto* wrapper=actor.OXRMP_ExistingLuaGameObject();
    const auto expected=source(r);if(!vm||lua_gethook(vm)||!wrapper||!expected)return false;
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);Read read{&r,&*expected,wrapper};const int rc=lua_cpcall(vm,inspect,&read);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !rc&&read.exact&&wrapper==actor.OXRMP_ExistingLuaGameObject();
}
bool exact_xml(const Rule& r,const CPhraseDialog& actual,const CDialogScriptHelper& helper){
    if(typeid(helper)!=typeid(CDialogScriptHelper)||(helper.OXRMP_ContextFlags()&0x70u)||helper.Actions().size()!=1||
       !helper.Actions().front().c_str()||std::string_view(helper.Actions().front().c_str())!=std::string("dialogs.")+std::string(r.callback))return false;
    const auto count=CPhraseDialog::OXRMP_IndexCount();if(!count||count>8192)return false;
    const ITEM_DATA* row=nullptr;
    for(unsigned i=0;i<count;++i){const auto* n=CPhraseDialog::GetByIndex(i,true);if(n&&n->id.c_str()&&r.topic==n->id.c_str()){
        if(row)return false;row=n;}}
    if(!row||!row->_xml||r.xml>=stock_registry_xml::sources.size())return false;
    const auto& original=stock_registry_xml::sources[r.xml];
    if(stock_registry_xml::source(row->_xml->m_xml_file_name)!=&original||
       !original_surge_task::cop_resource("$game_config$",original.path,original.pin)||actual.GetDialogID()!=r.topic.data())return false;
    const auto& xml=*row->_xml;const auto topic=xml.NavigateToNode(xml.GetRoot(),"dialog",row->pos_in_file);
    if(!topic||xml.IsErrored()||xml.GetNodesNum(topic,"phrase_list")!=1)return false;
    const auto list=xml.NavigateToNode(topic,"phrase_list",0);const auto* data=actual.get_sd();
    if(!list||!data||!data->IsLoaded())return false;
    const auto nodes=xml.GetNodesNum(list,"phrase");
    if(!nodes||nodes>64||nodes!=data->m_PhraseGraph.vertices().size())return false;
    namespace md=typed_stock_quest::metadata;
    // Ordinary stock route graphs use silent and multi-action terminal
    // NPC rows. Validate the *whole actual loaded graph* as authored,
    // without substituting the cooperative generic graph parser (which
    // intentionally excludes those scripted scene branches).
    const auto same_helper=[&](CONST_XML_NODE node,const CDialogScriptHelper& helper){
        if(typeid(helper)!=typeid(CDialogScriptHelper)||(helper.OXRMP_ContextFlags()&64u))return false;
        const auto equal=[&](const char* key,const auto& values){
            const auto installed=md::sequence(xml,node,key),loaded=md::strings(values);
            return installed&&loaded&&*installed==*loaded;
        };
        return equal("has_info",helper.OXRMP_HasInfos())&&equal("dont_has_info",helper.OXRMP_LacksInfos())&&
            equal("precondition",helper.Preconditions())&&equal("action",helper.Actions())&&
            equal("give_info",helper.OXRMP_GiveInfos())&&equal("disable_info",helper.OXRMP_DisableInfos());
    };
    if(!same_helper(topic,data->m_ScriptDialogHelper))return false;
    bool selected=false;std::set<std::string> ids;
    for(std::size_t n=0;n<nodes;++n){
        const auto item=xml.NavigateToNode(list,"phrase",n);if(!item)return false;
        const auto* id=xml.ReadAttrib(item,"id",nullptr);if(!id||!*id||!ids.emplace(id).second)return false;
        const auto* v=data->m_PhraseGraph.vertex(id);if(!v)return false;
        auto* p=v->data();const auto* text=xml.Read(item,"text",0,"");
        if(!p||typeid(*p)!=typeid(CPhrase)||p->GetID()!=id||p->OXRMP_HasDynamicText()||!text||
           !md::same_text(p->GetText(),text)||p->IsDummy()!=!*text||p->IsFinalizer()!=bool(xml.ReadInt(item,"is_final",0,0))||
           p->GoodwillLevel()!=xml.ReadInt(item,"goodwill",0,-10000)||!p->GetScriptHelper()||!same_helper(item,*p->GetScriptHelper()))return false;
        const auto edges=md::sequence(xml,item,"next");if(!edges||edges->size()!=v->edges().size())return false;
        std::set<std::string> live;
        for(const auto& edge:v->edges()){const auto* to=edge.vertex_id().c_str();if(!to||!live.emplace(to).second)return false;}
        if(live!=std::set<std::string>(edges->begin(),edges->end()))return false;
        if(r.phrase==id){if(selected||p->GetScriptHelper()!=&helper)return false;selected=true;}
    }
    return selected;
}
bool exact_owner(const Rule& r,const CGameObject* first,const CGameObject* second){
    if(!g_pGameLevel||!g_actor||first!=g_actor||g_actor->ID()!=0||g_actor->getDestroy()||!g_actor->getReady()||!g_actor->g_Alive()||
       !Level().Server||!Level().name().c_str()||r.source_level!=Level().name().c_str()||Level().Objects.net_Find(0)!=g_actor||
       !second||second==first||second->getDestroy()||!second->getReady()||Level().Objects.net_Find(second->ID())!=second)return false;
    const auto* npc=dynamic_cast<const CAI_Stalker*>(second);
    if(!npc||typeid(*npc)!=typeid(CAI_Stalker)||!npc->g_Alive()||!g_actor->IsTalking()||g_actor->GetTalkPartner()!=static_cast<const CInventoryOwner*>(npc))return false;
    const auto profile=npc->CharacterInfo().OXRMP_SpecificCharacterId();
    const auto* local=Level().Server->GetServerClient();
    return profile.c_str()&&r.profile==profile.c_str()&&local&&party_rollback::stock_party_route_sender(local->ID.value());
}
#endif
}
Guard::Guard(const char* topic,const char* phrase,const CGameObject* first,const CGameObject* second,
             const CPhraseDialog& dialogue,const CDialogScriptHelper& helper,bool offered)noexcept{
    try{
        if(!topic||!phrase||!shared_native_host())return;
        rule_=find(topic,phrase);if(!rule_)return;
        denied_=true;
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        if(active||!offered||!exact_owner(*rule_,first,second)||!exact_xml(*rule_,dialogue,helper)||!loaded_script(*rule_,*g_actor))return;
        const auto text=StringTable().translate(rule_->translation.data());
        if(!text.c_str()||rule_->translation==text.c_str())return;
        const std::string slot=std::string(Core.UserName)+" - "+text.c_str();
        if(!stock_save_request::valid_slot(slot))return;
        actor_=first;npc_=second;scene_=g_pGameLevel;npc_id_=second->ID();actor_birth_=first->spawn_time();npc_birth_=second->spawn_time();
        scene_serial_=private_route_native::scene_serial(&Level());load_=managed_scripted_emission::native_load_serial();
        if(!scene_serial_||!load_)return;
        attempt_=std::make_unique<Attempt>(slot,psActorFlags.test(AF_IMPORTANT_SAVE));active=attempt_.get();denied_=false;
#else
        (void)first;(void)second;(void)dialogue;(void)helper;(void)offered;
#endif
    }catch(...){denied_=true;}
}
Guard::~Guard(){if(attempt_&&active==attempt_.get())active=nullptr;}
bool Guard::finish()noexcept{
    if(!tracked())return !denied_;
    bool ok=false;
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{ok=!denied_&&attempt_&&active==attempt_.get()&&attempt_->settled()&&scene_==g_pGameLevel&&
        scene_serial_==private_route_native::scene_serial(&Level())&&load_==managed_scripted_emission::native_load_serial()&&
        g_actor==actor_&&Level().Objects.net_Find(npc_id_)==npc_&&actor_->spawn_time()==actor_birth_&&npc_->spawn_time()==npc_birth_&&
        exact_owner(*rule_,actor_,npc_);}catch(...){}
#endif
    if(attempt_&&active==attempt_.get())active=nullptr;
    if(!ok)refused();return ok;
}
}
