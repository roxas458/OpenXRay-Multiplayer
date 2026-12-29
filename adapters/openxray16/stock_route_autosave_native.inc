#include "stock_route_autosave.hpp"
#include <set>
#include <algorithm>
#include <functional>
#include <stdexcept>
#include "stock_save_request.hpp"
#include "stock_route_autosave_binding.hpp"
#include "Actor_Flags.h"
#include "PhraseDialog.h"
#include "PhraseScript.h"
#include "xrEngine/StringTable/StringTable.h"
#include "ai/stalker/ai_stalker.h"
#include "CustomOutfit.h"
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
inline constexpr original_surge_task::cop::Pin guide_logic_pin{2173,
    {{0xf1,0x54,0x12,0x4a,0x7f,0xae,0xe1,0xa5,0xbc,0x4c,0xd6,0x91,0x2a,0x36,0x1d,0xc8,0xa7,0x7e,0xde,0xc6}},
    UINT64_C(0x3fcc3d0775385883)};
inline constexpr const char* guide_logic_path="scripts\\jupiter\\jup_b43_actor_teleport_restrictor.ltx";
// The two named Pilot routes use the original departure and arrival scripts.
inline bool pilot_logic(){
    using P=original_surge_task::cop::Pin;
    static constexpr P zat{1730,{{0x94,0x6a,0xb8,0x28,0xc8,0xf7,0x39,0x17,0xdc,0x8d,0xee,0xb9,0xdf,0xeb,0x95,0x5a,0x92,0x7c,0x3d,0x1c}},UINT64_C(0xf2e5ba0f22bab987)};
    static constexpr P jup{1354,{{0x72,0x36,0x19,0xef,0xe0,0x23,0x98,0xc4,0x26,0xe1,0xcb,0x25,0xe3,0x38,0x5d,0x6c,0xb2,0x4f,0xdc,0x7e}},UINT64_C(0xcaa608c3af4d3768)};
    return original_surge_task::cop_resource("$game_config$","scripts\\zaton\\zat_b215_logic_zaton.ltx",zat)&&
        original_surge_task::cop_resource("$game_config$","scripts\\jupiter\\zat_b215_logic_jupiter.ltx",jup);
}
// Keep these local-variable wrappers exclusive to route escrow, not a new
// generic wallet verb. Verify installed bytes, loaded bytecode/environment,
// and the entire stock relocation helper tree with the same money oracle.
const stock_dialogue_money::Rule* route_payment(lua_State* vm,const Fare& terms,const CScriptGameObject* canonical){
    // These are NOT generic stock-money operations. Only the exact stock
    // travel frame/escrow may resolve them. Garik's maps-dependent helper
    // needs a separate proof of its canonical has_alife_info closure.
    static constexpr stock_dialogue_money::Rule wrappers[]{
        {"dialogs_zaton.zat_b215_relocate_money_rich",0,3000,true,false,46572,46700},
        {"dialogs_zaton.zat_b215_relocate_money_poor",0,1000,true,false,46164,46292},
        {"dialogs_zaton.zat_b215_relocate_money_rich_pripyat",0,6000,true,false,46780,46908},
        {"dialogs_zaton.zat_b215_relocate_money_poor_pripyat",0,4000,true,false,46372,46500},
        {"dialogs_pripyat.pay_cost_to_guide_to_zaton",2,3000,true,false,1284,1497},
        {"dialogs_pripyat.pay_cost_to_guide_to_zaton",2,1000,true,false,1284,1497}};
    const stock_dialogue_money::Rule* rule=nullptr;
    for(const auto& row:wrappers)if(row.callback==terms.callback&&row.amount==terms.price){if(rule)return nullptr;rule=&row;}
    if(!rule||!vm||!canonical||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||vm!=GEnv.ScriptEngine->lua()||lua_gethook(vm))return nullptr;
    if(terms.topic==return_zaton){
        const stock_alife_condition::Rule mounted{rule->callback,3,rule->begin,rule->end,1,stock_alife_condition::Logic::both,{pilot_maps}};
        if(!stock_alife_condition::loaded(vm,mounted))return nullptr;
    }
    const auto expected=stock_dialogue_money::detail::installed(*rule);if(!expected)return nullptr;
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);stock_dialogue_money::detail::Proof proof{rule,&*expected,canonical};
    const int rc=lua_cpcall(vm,stock_dialogue_money::detail::inspect,&proof);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !rc&&proof.ok?rule:nullptr;
}
struct ZatonReturnWallet {const CScriptGameObject* actor;const Bytes* negative;bool exact{};};
int inspect_return_wallet(lua_State* vm){
    auto* out=static_cast<ZatonReturnWallet*>(lua_touserdata(vm,1));
    if(!out||!out->actor||!out->negative||!lua_checkstack(vm,96)||!orig::module(vm,"dialogs_pripyat"))return 0;
    const int module=lua_gettop(vm);
    if(!orig::raw_member(vm,module,"jup_b43_actor_do_not_has_10000_money"))return 0;
    const int neg=lua_gettop(vm);const auto bytes=orig::code(vm,neg,0);
    if(!bytes||!(*bytes==*out->negative)||!orig::environment(vm,neg,"dialogs_pripyat")||!orig::resolve(vm,neg,"jup_b43_actor_has_10000_money"))return 0;
    const int pos=lua_gettop(vm);
    if(!orig::raw_member(vm,module,"jup_b43_actor_has_10000_money")||!lua_rawequal(vm,pos,-1)||!orig::resolve(vm,pos,"db"))return 0;
    const int db=lua_gettop(vm);
    if(!orig::module(vm,"db")||!lua_rawequal(vm,db,-1)||!orig::raw_member(vm,db,"actor")||
       !stock_actor_wallet_condition::binding::exact_binding(vm,lua_gettop(vm),out->actor))return 0;
    out->exact=true;return 0;
}
bool zaton_return_wallet(lua_State* vm,const Fare& terms,const CScriptGameObject* canonical){
    if(terms.topic!=return_zaton||!canonical)return false;
    // Positive predicate has *two* real db.actor-money thresholds; the
    // negative delegates to it. Verify the whole positive source and
    // canonical A-Life binding, then the whole negative and exact delegate
    // plus native canonical actor method. Never invoke either original Lua
    // predicate, which would otherwise inspect actor0's personal wallet.
    const stock_alife_condition::Rule positive{terms.enough,3,1646,1773,1,stock_alife_condition::Logic::both,{pilot_maps}};
    if(!stock_alife_condition::loaded(vm,positive))return false;
    const auto slice=stock_alife_condition::detail::mounted_slice(stock_alife_condition::detail::inputs[3],1853,1932);
    if(!slice)return false;
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    const auto body="return function(first_speaker,second_speaker)"+*slice;
    if(!scratch.vm||luaL_loadbuffer(scratch.vm,body.data(),body.size(),"=oxrmp_zaton_return_wallet")||lua_pcall(scratch.vm,0,1,0))return false;
    const auto code=orig::code(scratch.vm,1,0);if(!code)return false;
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);ZatonReturnWallet proof{canonical,&*code};
    const int rc=lua_cpcall(vm,inspect_return_wallet,&proof);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !rc&&proof.exact;
}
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
bool exact_loaded_xml(std::string_view topic_id,unsigned xml_index,const CPhraseDialog& actual,
                      const Rule* rule=nullptr,const CDialogScriptHelper* chosen=nullptr){
    const auto count=CPhraseDialog::OXRMP_IndexCount();if(!count||count>8192)return false;
    const ITEM_DATA* row=nullptr;
    for(unsigned i=0;i<count;++i){const auto* n=CPhraseDialog::GetByIndex(i,true);if(n&&n->id.c_str()&&topic_id==n->id.c_str()){
        if(row)return false;row=n;}}
    if(!row||!row->_xml||xml_index>=stock_registry_xml::sources.size())return false;
    const auto& original=stock_registry_xml::sources[xml_index];
    if(stock_registry_xml::source(row->_xml->m_xml_file_name)!=&original||
       !original_surge_task::cop_resource("$game_config$",original.path,original.pin)||actual.GetDialogID()!=topic_id.data())return false;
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
        if(rule&&rule->phrase==id){if(selected||p->GetScriptHelper()!=chosen)return false;selected=true;}
    }
    return !rule||selected;
}
bool exact_xml(const Rule& r,const CPhraseDialog& actual,const CDialogScriptHelper& helper){
    if(typeid(helper)!=typeid(CDialogScriptHelper)||(helper.OXRMP_ContextFlags()&0x70u)||helper.Actions().size()!=1||
       !helper.Actions().front().c_str()||std::string_view(helper.Actions().front().c_str())!=std::string("dialogs.")+std::string(r.callback))return false;
    return exact_loaded_xml(r.topic,r.xml,actual,&r,&helper);
}
bool exact_owner(const Rule& r,const CGameObject* first,const CGameObject* second){
    // The original guide saves are member-side, but BOTH Zulus saves
    // belong to the NPC's question/answer before the next member choice.
    if(npc_save(r))std::swap(first,second);
    if(!g_pGameLevel||!g_actor||first!=g_actor||g_actor->ID()!=0||g_actor->getDestroy()||!g_actor->getReady()||!g_actor->g_Alive()||
       !Level().Server||!Level().name().c_str()||r.source_level!=Level().name().c_str()||Level().Objects.net_Find(0)!=g_actor||
       !second||second==first||second->getDestroy()||!second->getReady()||Level().Objects.net_Find(second->ID())!=second)return false;
    const auto* npc=dynamic_cast<const CAI_Stalker*>(second);
    if(!npc||typeid(*npc)!=typeid(CAI_Stalker)||!npc->g_Alive()||!g_actor->IsTalking()||g_actor->GetTalkPartner()!=static_cast<const CInventoryOwner*>(npc))return false;
    const auto profile=npc->CharacterInfo().OXRMP_SpecificCharacterId();
    const auto* local=Level().Server->GetServerClient();
    return profile.c_str()&&r.profile==profile.c_str()&&local&&party_rollback::stock_party_route_sender(local->ID.value());
}
namespace tq_native=typed_stock_quest::native;
struct RemotePending {
    native_guest_dialogue::Accepted accepted;guest_story::Scope scope;
    const void* actor;const void* guide;const void* scene;
    std::uint16_t guide_id{};std::uint32_t actor_birth{},guide_birth{},guest_birth{};
    std::uint64_t scene_serial{},load{},guide_agent{};
    bool paid{};std::optional<std::uint32_t> money;
    bool zulus{};std::string zulus_counter;const void* zulus_task{};const Fare* fare{};
};
std::optional<RemotePending> pending_remote;
struct PaidPending {RemotePending request;bootstrap::BaselineId saved;std::uint64_t deadline{};};
std::optional<PaidPending> pending_paid;
std::optional<PaidPending> pending_zulus;
struct PaymentContact {const guest_story::Scope& scope;const CGameObject* guide;const Fare& fare;};
const PaymentContact* paying_contact{};
struct PaymentAction {const CGameObject* guide;const CGameObject* actor;const std::function<bool()>& fee;const Fare& fare;bool claimed{},paid{},closed{},fault{};};
PaymentAction* paying_action{};
struct RemoteExecution {const RemotePending& request;RemoteEscrow escrow;std::optional<std::uint32_t> wallet;};
RemoteExecution* remote_execution{}; // actual owner thread, synchronous stock Action only
bool remote_binding_current(const RemotePending& p,bool require_guest){
    if(!shared_native_host()||!g_pGameLevel||!g_actor||g_actor!=p.actor||g_pGameLevel!=p.scene||g_actor->spawn_time()!=p.actor_birth||
       private_route_native::scene_serial(&Level())!=p.scene_serial||managed_scripted_emission::native_load_serial()!=p.load||
       !Level().Server||!g_actor->g_Alive())return false;
    auto* found=smart_cast<CGameObject*>(Level().Objects.net_Find(p.guide_id));
    if(!found||found!=p.guide||found->spawn_time()!=p.guide_birth||runtime::talk_agent(p.guide_id)!=p.guide_agent)return false;
    if(require_guest){
        if(!p.accepted.live(native_guest_motion::millis())||!guest_story::valid(p.scope)||
           !p.accepted.lease().body_lifetime().same(p.scope.lease_life))return false;
        auto* body=smart_cast<CActor*>(Level().Objects.net_Find(p.scope.native_actor));
        const auto* entity=dynamic_cast<const CSE_ALifeCreatureActor*>(Level().Server->ID_to_entity(p.scope.native_actor));
        if(!body||body!=p.scope.actor||body->spawn_time()!=p.guest_birth||!body->g_Alive()||body->getDestroy()||
           !entity||entity->owner!=p.scope.native_owner||entity->ID!=body->ID())return false;
        // Exact old guest is still the live nearby member immediately
        // before capture. The actual accepted ray was already checked
        // in inspect_graph; movement/ownership cannot stale it here.
        if(body->Position().distance_to_sqr(found->Position())>4.f)return false;
    }
    return true;
}
struct RemoteCloseRead {const CScriptGameObject* actor;const CScriptGameObject* guide;std::uint16_t guide_id;bool exact{};};
int inspect_remote_close(lua_State* vm){
    auto* out=static_cast<RemoteCloseRead*>(lua_touserdata(vm,1));
    namespace binding=stock_actor_wallet_condition::binding;
    if(!out||!out->actor||!out->guide||!lua_checkstack(vm,160)||!orig::module(vm,"db"))return 0;
    const int db=lua_gettop(vm);
    if(!orig::raw_member(vm,db,"actor")||!binding::exact_stop_talk(vm,lua_gettop(vm),out->actor)||
       !orig::raw_member(vm,db,"storage")||!orig::plain(vm,lua_gettop(vm)))return 0;
    lua_rawgeti(vm,-1,out->guide_id);const int row=lua_gettop(vm);
    if(!orig::plain(vm,row)||!orig::raw_member(vm,row,"object")||!binding::exact_stop_talk(vm,lua_gettop(vm),out->guide))return 0;
    out->exact=true;return 0;
}
bool exact_remote_close(const CActor& actor,const CAI_Stalker& guide){
    auto* vm=GEnv.ScriptEngine?GEnv.ScriptEngine->lua():nullptr;
    if(!vm||GEnv.ScriptEngine->current_thread()||lua_gethook(vm))return false;
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);RemoteCloseRead read{actor.OXRMP_ExistingLuaGameObject(),guide.OXRMP_ExistingLuaGameObject(),guide.ID()};
    const int rc=lua_cpcall(vm,inspect_remote_close,&read);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !rc&&read.exact&&actor.OXRMP_ExistingLuaGameObject()==read.actor&&guide.OXRMP_ExistingLuaGameObject()==read.guide;
}
struct NativeRoute {
    std::unique_ptr<CPhraseDialog> dialog;
    const CDialogScriptHelper* save{};const CDialogScriptHelper* reply{};
    CAI_Stalker* guide{};const Fare* fare{};
};
std::optional<NativeRoute> inspect_remote(const CGameObject& proposed,std::string_view topic=remote_topic,std::optional<std::uint32_t> money={}){
    if(!g_pGameLevel||!shared_native_host()||!g_actor||!g_ai_space||!ai().get_alife()||(!pilot_route(topic)&&topic!=remote_topic&&topic!=paid_topic&&topic!=return_zaton))return {};
    const auto known=tq_native::canonical_info(*g_actor);if(!known)return {};
    const bool pilot=pilot_route(topic);
    const auto* terms=fare(topic,known->count(std::string(pilot_maps))!=0);
    if(terms&&(!money||!funded(*terms,*money)))return {};
    const auto flag=terms?std::string_view(terms->flag):remote_flag;
    const auto* rule=find(topic,terms?terms->choose:"11");
    if(!rule||!shared_native_host()||!psActorFlags.test(AF_IMPORTANT_SAVE)||!g_pGameLevel||!g_actor||!g_actor->g_Alive()||
       !Level().Server||!g_ai_space||!ai().get_alife()||!Level().name().c_str()||rule->source_level!=Level().name().c_str()||
       !tq_native::story_callbacks_readable(*g_actor)||!tq_native::stock_story_queue_idle(*g_actor)||g_actor->GetTalkPartner())return {};
    auto* guide=dynamic_cast<CAI_Stalker*>(Level().Objects.net_Find(proposed.ID()));
    if(!guide||guide!=&proposed||typeid(*guide)!=typeid(CAI_Stalker)||guide->cNameSect()!=(terms?terms->section:"jup_b43_stalker_assistant_pri")||
       !guide->g_Alive()||guide->getDestroy()||!guide->getReady()||
       !guide->IsTalkEnabled()||guide->IsTalking()||guide->GetTalkPartner())return {};
    const auto* local=Level().Server->GetServerClient();const auto profile=guide->CharacterInfo().OXRMP_SpecificCharacterId();
    const auto* entity=dynamic_cast<const CSE_ALifeHumanStalker*>(Level().Server->ID_to_entity(guide->ID()));
    if(!local||!party_rollback::stock_party_route_sender(local->ID.value())||!profile.c_str()||rule->profile!=profile.c_str()||
       !entity||entity->ID!=guide->ID()||entity->s_name!=guide->cNameSect()||entity->owner!=local||!entity->m_bOnline||!entity->m_bALifeControl||!entity->g_Alive()||
       ai().alife().objects().object(entity->ID,true)!=entity)return {};
    if(guide->story_id()==INVALID_STORY_ID){if(!stock_registered_contact::review(*guide,*guide,*entity))return {};}
    else if(entity->m_story_id!=guide->story_id()||ai().alife().story_objects().object(entity->m_story_id,true)!=entity)return {};
    if(!known->count(std::string(pilot?pilot_known:remote_known))||(pilot&&!known->count(std::string(pilot_met)))||known->count(std::string(flag))||
       !tq_native::current_story_source(std::string(flag)))return {};
    if(topic==to_pripyat&&(!known->count("zat_b107_evacuation_info_full")||!known->count(std::string(remote_known))))return {};
    const auto topics=tq_native::available_topics(*g_actor,*guide);
    if(!topics||std::count_if(topics->begin(),topics->end(),[&](const shared_str& topic){return topic.c_str()&&rule->topic==topic.c_str();})!=1)return {};
    auto* vm=GEnv.ScriptEngine?GEnv.ScriptEngine->lua():nullptr;
    const auto level=stock_level_condition::review(vm,rule->source_level=="zaton"?"dialogs.level_zaton":rule->source_level=="jupiter"?"dialogs.level_jupiter":"dialogs.level_pripyat",rule->source_level);
    const auto running=stock_surge_condition::review(vm,"dialogs.is_surge_running");
    const auto clear=stock_surge_condition::review(vm,"dialogs.is_surge_not_running");
    if(!level||!level->passed||!running||running->passed||!clear||!clear->passed||
       !stock_script_shape::stock_close_pair(vm,"dialogs.break_dialog")||!exact_remote_close(*g_actor,*guide)||!loaded_script(*rule,*g_actor)||
       (pilot&&!pilot_logic())||
       ((!pilot||topic==to_pripyat)&&!original_surge_task::cop_resource("$game_config$",guide_logic_path,guide_logic_pin)))return {};
    if(terms){
        const auto wallet_read=[&](std::uint32_t threshold)->std::optional<bool>{return money?std::optional<bool>(*money>=threshold):std::nullopt;};
        if(topic==return_zaton){
            // Funded() already used the true threshold of this exact map
            // variant. The stock negative is its verified logical inverse.
            if(!zaton_return_wallet(vm,*terms,g_actor->OXRMP_ExistingLuaGameObject()))return {};
        }else{
            const auto enough=stock_actor_wallet_condition::review(vm,terms->enough,g_actor->OXRMP_ExistingLuaGameObject(),wallet_read);
            const auto poor=stock_actor_wallet_condition::review(vm,terms->poor,g_actor->OXRMP_ExistingLuaGameObject(),wallet_read);
            if(!enough||!*enough||!poor||*poor)return {};
        }
        const auto* fee=(pilot||topic==return_zaton)?route_payment(vm,*terms,g_actor->OXRMP_ExistingLuaGameObject()):stock_dialogue_money::review(vm,terms->callback,g_actor->OXRMP_ExistingLuaGameObject());
        if(!fee||fee->amount!=terms->price||!fee->payment||fee->reversed)return {};
    }
    const auto* row=tq_native::unique<CPhraseDialog>(rule->topic.data());
    if(!row||!row->_xml||stock_registry_xml::source(row->_xml->m_xml_file_name)!=&stock_registry_xml::sources[rule->xml]||
       !original_surge_task::cop_resource("$game_config$",stock_registry_xml::sources[rule->xml].path,stock_registry_xml::sources[rule->xml].pin))return {};
    auto dialog=std::make_unique<CPhraseDialog>();dialog->Load(rule->topic.data());
    const auto* data=dialog->get_sd();if(!data||!data->IsLoaded())return {};
    const auto* choice_vertex=data->m_PhraseGraph.vertex(rule->phrase.data());const auto* reply_vertex=data->m_PhraseGraph.vertex(terms?terms->finish:remote_reply.data());
    auto* choose=choice_vertex?choice_vertex->data():nullptr;auto* terminal=reply_vertex?reply_vertex->data():nullptr;
    if(!choose||!terminal||!choose->GetScriptHelper()||!terminal->GetScriptHelper()||!terminal->IsDummy()||
       !exact_xml(*rule,*dialog,*choose->GetScriptHelper()))return {};
    const auto* finish=terminal->GetScriptHelper();
    // This exact silent terminal has one authored travel flag and the
    // stock close; a paid variant additionally has its exact verified
    // relocation helper. Preserve their authored order, including Pilot's
    // close-before-fee Pripyat branch. No synthetic flag or UI effect.
    const auto& actions=finish->Actions();
    if(actions.size()!=(terms?2u:1u))return {};
    const bool close_first=terms&&terms->close_first;
    if(actions[close_first?0:actions.size()-1]!="dialogs.break_dialog"||
       (terms&&actions[close_first?1:0]!=terms->callback)||
       finish->OXRMP_GiveInfos().size()!=1||finish->OXRMP_GiveInfos().front()!=flag.data()||!finish->OXRMP_DisableInfos().empty())return {};
    return NativeRoute{std::move(dialog),choose->GetScriptHelper(),finish,guide,terms};
}
// The two genuine scientific-suit predicates read canonical db.actor's
// exact native inventory item, NOT any guest's independent suit inventory.
struct ZulusSuitProof {const CScriptGameObject* actor;const Bytes* yes;const Bytes* no;bool exact{};};
int zulus_suit_lua(lua_State* vm){
    auto* out=static_cast<ZulusSuitProof*>(lua_touserdata(vm,1));
    if(!out||!out->actor||!out->yes||!out->no||!lua_checkstack(vm,128)||!orig::module(vm,"dialogs_jupiter"))return 0;
    const int module=lua_gettop(vm);
    const std::array<std::pair<const char*,const Bytes*>,2> predicates{{
        {"jup_b15_actor_sci_outfit",out->yes},{"jup_b15_no_actor_sci_outfit",out->no}}};
    for(const auto& row:predicates){
        if(!orig::raw_member(vm,module,row.first))return 0;
        const int fn=lua_gettop(vm);const auto code=orig::code(vm,fn,0);
        if(!code||!(*code==*row.second)||!orig::environment(vm,fn,"dialogs_jupiter")||!orig::resolve(vm,fn,"db"))return 0;
        const int db=lua_gettop(vm);
        if(!orig::module(vm,"db")||!lua_rawequal(vm,db,-1)||!orig::raw_member(vm,db,"actor")||
           !stock_actor_wallet_condition::binding::exact_object(vm,lua_gettop(vm),out->actor))return 0;
        lua_settop(vm,module);
    }
    out->exact=true;return 0;
}
bool zulus_suit(CActor& actor){
    using stock_alife_condition::detail::mounted_slice;
    const auto yes=mounted_slice(stock_alife_condition::detail::inputs[1],48762,48822);
    const auto no=mounted_slice(stock_alife_condition::detail::inputs[1],48893,48953);
    if(!yes||!no||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!Level().Server)return false;
    auto* vm=GEnv.ScriptEngine->lua();const auto* wrapper=actor.OXRMP_ExistingLuaGameObject();if(!vm||lua_gethook(vm)||!wrapper)return false;
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return false;
    const auto compile=[&](const std::string& slice)->std::optional<Bytes>{lua_settop(scratch.vm,0);
        const auto text="return function(first_speaker,second_speaker)"+slice;
        if(luaL_loadbuffer(scratch.vm,text.data(),text.size(),"=oxrmp_zulus_suit")||lua_pcall(scratch.vm,0,1,0))return {};
        return orig::code(scratch.vm,1,0);};
    const auto a=compile(*yes),b=compile(*no);if(!a||!b)return false;
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);ZulusSuitProof proof{wrapper,&*a,&*b};const auto rc=lua_cpcall(vm,zulus_suit_lua,&proof);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(rc||!proof.exact||actor.OXRMP_ExistingLuaGameObject()!=wrapper)return false;
    auto* item=actor.inventory().GetItemFromInventory("scientific_outfit");auto* outfit=dynamic_cast<CCustomOutfit*>(item);
    if(!outfit||outfit->object().cNameSect()!="scientific_outfit"||outfit->object().H_Parent()!=&actor||outfit->object().getDestroy()||
       Level().Objects.net_Find(outfit->object().ID())!=&outfit->object())return false;
    const auto* stock=dynamic_cast<const CSE_ALifeInventoryItem*>(Level().Server->ID_to_entity(outfit->object().ID()));
    return stock&&stock->base()&&stock->base()->ID_Parent==0&&stock->base()->owner==Level().Server->GetServerClient()&&stock->base()->s_name=="scientific_outfit";
}
struct ZulusRoute {NativeRoute native;std::string counter;const void* task{};};
std::optional<ZulusRoute> inspect_zulus(const CGameObject& proposed){
    const auto* rule=find(zulus_topic,"1");
    if(!rule||!shared_native_host()||!psActorFlags.test(AF_IMPORTANT_SAVE)||!g_pGameLevel||!g_actor||!g_actor->g_Alive()||
       !Level().Server||!g_ai_space||!ai().get_alife()||!Level().name().c_str()||rule->source_level!=Level().name().c_str()||
       !tq_native::story_callbacks_readable(*g_actor)||!tq_native::stock_story_queue_idle(*g_actor)||g_actor->GetTalkPartner())return {};
    auto* guide=dynamic_cast<CAI_Stalker*>(Level().Objects.net_Find(proposed.ID()));
    if(!guide||guide!=&proposed||typeid(*guide)!=typeid(CAI_Stalker)||guide->cNameSect()!="jup_b15_zulus"||
       !guide->g_Alive()||guide->getDestroy()||!guide->getReady()||!guide->IsTalkEnabled()||guide->IsTalking()||guide->GetTalkPartner())return {};
    const auto* local=Level().Server->GetServerClient();const auto profile=guide->CharacterInfo().OXRMP_SpecificCharacterId();
    const auto* entity=dynamic_cast<const CSE_ALifeHumanStalker*>(Level().Server->ID_to_entity(guide->ID()));
    if(!local||!party_rollback::stock_party_route_sender(local->ID.value())||!profile.c_str()||rule->profile!=profile.c_str()||
       !entity||entity->ID!=guide->ID()||entity->s_name!=guide->cNameSect()||entity->owner!=local||!entity->m_bOnline||!entity->m_bALifeControl||!entity->g_Alive()||
       ai().alife().objects().object(entity->ID,true)!=entity)return {};
    if(guide->story_id()==INVALID_STORY_ID){if(!stock_registered_contact::review(*guide,*guide,*entity))return {};}
    else if(entity->m_story_id!=guide->story_id()||ai().alife().story_objects().object(entity->m_story_id,true)!=entity)return {};
    const auto known=tq_native::canonical_info(*g_actor);if(!known||known->count(std::string(zulus_flag))||
       !known->count(std::string(zulus_finished_intro))||!tq_native::current_story_source(std::string(zulus_flag)))return {};
    const auto journal=tq_native::canonical();if(!journal)return {};
    const CGameTask* exact_task=nullptr;
    for(const auto& row:journal->roots){const auto* task=static_cast<const CGameTask*>(row.second);if(task&&task->m_ID=="jup_b218_pripyat_group"){
        if(exact_task||task->GetTaskState()!=eTaskStateInProgress)return {};exact_task=task;}}
    if(!exact_task)return {};
    const auto topics=tq_native::available_topics(*g_actor,*guide);
    if(!topics||std::count_if(topics->begin(),topics->end(),[&](const shared_str& t){return t.c_str()&&zulus_topic==t.c_str();})!=1)return {};
    auto* vm=GEnv.ScriptEngine?GEnv.ScriptEngine->lua():nullptr;
    const auto count=stock_zulus_counter::review(vm,"dialogs_jupiter.jup_b218_counter_not_0",zulus_topic,"1",*g_actor,*guide);
    const auto not3=stock_zulus_counter::review(vm,"dialogs_jupiter.jup_b218_counter_not_3",zulus_topic,"1",*g_actor,*guide);
    const auto full=stock_zulus_counter::review(vm,"dialogs_jupiter.jup_b218_counter_equal_3",zulus_topic,"2",*g_actor,*guide);
    const auto running=stock_surge_condition::review(vm,"dialogs.is_surge_running"),clear=stock_surge_condition::review(vm,"dialogs.is_surge_not_running");
    // The full-three branch has a separate immediate disable_ui action.
    // Until its own exact bindings are reviewed, leave it to the original
    // host dialogue (now fixed). Never substitute the partial branch.
    if(!count||!count->passed||!not3||!not3->passed||!full||full->passed||count->identity!=not3->identity||count->identity!=full->identity||
       !running||running->passed||!clear||!clear->passed||!zulus_suit(*g_actor)||
       !stock_script_shape::stock_close_pair(vm,"dialogs.break_dialog")||!exact_remote_close(*g_actor,*guide)||!loaded_script(*rule,*g_actor))return {};
    const auto* row=tq_native::unique<CPhraseDialog>(zulus_topic.data());
    if(!row||!row->_xml||stock_registry_xml::source(row->_xml->m_xml_file_name)!=&stock_registry_xml::sources[rule->xml]||
       !original_surge_task::cop_resource("$game_config$",stock_registry_xml::sources[rule->xml].path,stock_registry_xml::sources[rule->xml].pin))return {};
    // Exact original authored cutscene and destination changer logic, not
    // locally minted group-spawn/teleport commands.
    static constexpr original_surge_task::cop::Pin logic{5280,{{0x92,0xfc,0x24,0xbc,0xb2,0xa3,0xd7,0x9b,0x53,0x0d,0x15,0x2e,0x68,0x9e,0x0e,0xf9,0xc1,0xd3,0xef,0xd3}},UINT64_C(0x013050324f195b28)};
    if(!original_surge_task::cop_resource("$game_config$","scripts\\jupiter\\jup_b219_sr_control.ltx",logic))return {};
    auto dialog=std::make_unique<CPhraseDialog>();dialog->Load(zulus_topic.data());
    const auto* data=dialog->get_sd();if(!data||!data->IsLoaded())return {};
    const auto* saved=data->m_PhraseGraph.vertex("1");const auto* confirm=data->m_PhraseGraph.vertex("11");const auto* refuse=data->m_PhraseGraph.vertex("12");
    if(!saved||!confirm||!refuse||!saved->data()||!confirm->data()||!refuse->data())return {};
    const auto* save=saved->data()->GetScriptHelper();const auto* finish=confirm->data()->GetScriptHelper();const auto* decline=refuse->data()->GetScriptHelper();
    if(!save||!finish||!decline||!exact_xml(*rule,*dialog,*save)||finish->Actions().size()!=1||finish->Actions().front()!="dialogs.break_dialog"||
       finish->OXRMP_GiveInfos().size()!=1||finish->OXRMP_GiveInfos().front()!=zulus_flag.data()||!finish->OXRMP_DisableInfos().empty()||
       decline->OXRMP_ContextFlags()!=0u||!confirm->edges().empty()||!refuse->edges().empty())return {};
    return ZulusRoute{NativeRoute{std::move(dialog),save,finish,guide},count->identity,exact_task};
}
bool zulus_current(const RemotePending& old,const ZulusRoute& actual){
    return old.zulus&&old.zulus_counter==actual.counter&&old.zulus_task==actual.task&&remote_binding_current(old,false);
}
bool new_zulus_role(const PaidPending& pending,const guest_story::Scope& scope,const checkpoint_transfer::NativeReceipt& receipt){
    const auto& old=pending.request;
    const auto saved=party_rollback::host_live_package_proof();
    return native_guest_motion::millis()<pending.deadline&&remote_binding_current(old,false)&&saved&&saved->package.base==pending.saved&&
        receipt.live()&&receipt.side()==checkpoint_transfer::NativeSide::host&&receipt.offer().base==pending.saved&&
        pending_inventory::same(receipt.member(),scope.member)&&pending_inventory::same(scope.member,old.scope.member)&&guest_story::valid(scope)&&scope.managed&&old.scope.managed&&
        !old.scope.lease_life.alive()&&!old.scope.actor_life.alive()&&!old.scope.owner_life.alive()&&
        !scope.lease_life.same_retirement_origin(old.scope.lease_life)&&!scope.actor_life.same_retirement_origin(old.scope.actor_life)&&
        !scope.owner_life.same_retirement_origin(old.scope.owner_life);
}
#endif
}
bool remote_available(const CGameObject& guide,std::string_view topic,std::optional<std::uint32_t> money)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{return !pending_remote&&!pending_paid&&!pending_zulus&&!remote_execution&&
        (topic==zulus_topic?bool(inspect_zulus(guide)):bool(inspect_remote(guide,topic,money)));}catch(...){return false;}
#else
    (void)guide;(void)topic;(void)money;return false;
#endif
}
bool stage_remote(const native_guest_dialogue::Accepted& accepted,const guest_story::Scope& scope,const CGameObject& guide,std::string_view topic,
                  std::optional<std::uint32_t> money,const Fare* offered)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{
        if(pending_remote||pending_paid||pending_zulus||remote_execution||active||!guest_story::valid(scope)||scope.role!=guest_story::Role::managed_host_participant||
           !scope.managed||accepted.request().verb!=native_guest_dialogue::Verb::choose||!accepted.live(native_guest_motion::millis())||
           !accepted.lease().body_lifetime().same(scope.lease_life)||accepted.lease().peer()!=scope.peer)return false;
        const auto zulus=topic==zulus_topic?inspect_zulus(guide):std::nullopt;
        const auto route=topic==zulus_topic?std::nullopt:inspect_remote(guide,topic,money);
        if(topic==zulus_topic?(!zulus||offered):(!route||route->fare!=offered))return false;
        auto* body=smart_cast<CActor*>(Level().Objects.net_Find(scope.native_actor));
        if(!body||body!=scope.actor)return false;
        RemotePending next{accepted,scope,g_actor,&guide,g_pGameLevel,guide.ID(),g_actor->spawn_time(),guide.spawn_time(),body->spawn_time(),
            private_route_native::scene_serial(&Level()),managed_scripted_emission::native_load_serial(),runtime::talk_agent(guide.ID()),offered!=nullptr,money,topic==zulus_topic,zulus?zulus->counter:std::string{},zulus?zulus->task:nullptr,offered};
        if(!next.scene_serial||!next.load||!next.guide_agent||!remote_binding_current(next,true))return false;
        pending_remote=std::move(next);return true;
    }catch(...){return false;}
#else
    (void)accepted;(void)scope;(void)guide;(void)topic;(void)money;(void)offered;return false;
#endif
}
bool remote_capture_required()noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    return remote_execution!=nullptr;
#else
    return false;
#endif
}
void observe_remote_capture(const personal::Binding& member)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{if(remote_execution&&pending_inventory::same(member,remote_execution->request.scope.member)&&remote_binding_current(remote_execution->request,true))remote_execution->escrow.capture();}catch(...){}
#else
    (void)member;
#endif
}
void observe_remote_wallet(const personal::Binding& member,std::optional<std::uint32_t> money)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{if(remote_execution&&remote_execution->request.paid&&pending_inventory::same(member,remote_execution->request.scope.member)&&
           remote_binding_current(remote_execution->request,true)&&money==remote_execution->request.money)remote_execution->wallet=money;}catch(...){}
#else
    (void)member;(void)money;
#endif
}
bool remote_capture_ready()noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    return remote_execution&&remote_execution->escrow.captured()&&(!remote_execution->request.paid||
        (remote_execution->wallet&&remote_execution->wallet==remote_execution->request.money));
#else
    return false;
#endif
}
void confirm_remote_retirement()noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{if(remote_execution&&!remote_execution->request.accepted.lease().alive()&&remote_binding_current(remote_execution->request,false))remote_execution->escrow.retire();}catch(...){}
#endif
}
void tick_remote()noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    if(pending_paid){
        try{
            const auto current=party_rollback::host_live_package_proof();
            if(native_guest_motion::millis()>=pending_paid->deadline||!remote_binding_current(pending_paid->request,false)||
               (current&&!(current->package.base==pending_paid->saved))){pending_paid.reset();refused();}
        }catch(...){pending_paid.reset();refused();}
    }
    if(pending_zulus){
        try{const auto current=party_rollback::host_live_package_proof();
            if(native_guest_motion::millis()>=pending_zulus->deadline||!remote_binding_current(pending_zulus->request,false)||
               (current&&!(current->package.base==pending_zulus->saved))){pending_zulus.reset();refused();}}
        catch(...){pending_zulus.reset();refused();}
    }
    if(!pending_remote||remote_execution||active)return;
    // Called only AFTER the actual Registry/bridge visitor and exclusive
    // typed Window unwind. Consume the selected request exactly once.
    auto selected=std::move(*pending_remote);pending_remote.reset();
    bool began_reply=false;
    try{
        if(!remote_binding_current(selected,true)){refused();return;}
        auto* guide=smart_cast<CGameObject*>(Level().Objects.net_Find(selected.guide_id));
        if(!guide){refused();return;}
        const auto topic=selected.zulus?zulus_topic:selected.fare?selected.fare->topic:remote_topic;
        auto zulus=selected.zulus?inspect_zulus(*guide):std::nullopt;
        if(selected.zulus&&(!zulus||!zulus_current(selected,*zulus))){refused();return;}
        auto before=selected.zulus?std::optional<NativeRoute>(std::move(zulus->native)):inspect_remote(*guide,topic,selected.money);
        if(!before||before->fare!=selected.fare){refused();return;}
        const auto* rule=find(topic,selected.zulus?"1":selected.fare?selected.fare->choose:"11");const auto translation=StringTable().translate(rule->translation.data());
        if(!translation.c_str()||rule->translation==translation.c_str()){refused();return;}
        const std::string slot=std::string(Core.UserName)+" - "+translation.c_str();
        if(!stock_save_request::valid_slot(slot)){refused();return;}
        Attempt attempt(slot,true);RemoteExecution execution{selected,{}};
        struct End{~End(){remote_execution=nullptr;active=nullptr;}} end;
        active=&attempt;remote_execution=&execution;
        // Actual original player phrase helper, actual actor0 and guide.
        // The helper invokes only the source-pinned scenario autosave, no
        // fabricated save name, checkpoint, Lua call or direct travel.
        if(selected.zulus){
            // CAI_PhraseDialogManager::AnswerPhrase draws once even when
            // the verified stock predicate admits exactly one NPC line.
            (void)Random.randI(0,1);
            before->save->Action(before->guide,g_actor,rule->topic.data(),rule->phrase.data()); // original NPC answer
        }
        else before->save->Action(g_actor,before->guide,rule->topic.data(),rule->phrase.data());
        const bool same_scene=remote_binding_current(selected,false);
        if(!execution.escrow.consume(attempt.settled(),same_scene)||!same_scene){refused();return;}
        remote_execution=nullptr;active=nullptr;
        if(selected.paid||selected.zulus){
            const auto saved=party_rollback::host_live_package_proof();
            if((selected.paid&&(!execution.wallet||execution.wallet!=selected.money))||!saved||saved->package.campaign!=selected.scope.member.campaign()||
               !bootstrap::newer(saved->package.base,selected.accepted.lease().offer().base)||
               saved->package.base.level!=selected.accepted.lease().offer().base.level){refused();return;}
            // No call to the original fee/helper on an expired actor. Retain
            // only the exact old choice and newly published pre-fee base;
            // the same member's newly admitted native role must rebind.
            const bool ask_zulus=selected.zulus;
            auto& target=ask_zulus?pending_zulus:pending_paid;
            target.emplace(PaidPending{std::move(selected),saved->package.base,native_guest_motion::millis()+120000});
            native::talk_local(journal_view::tr(dialogue_hud::russian(),ask_zulus?"Zulus: reconnect and talk again to answer the original question.":"Guide: waiting for the requesting player to reconnect and approach again.",
                ask_zulus?u8"Зулус: переподключитесь и продолжите исходный разговор.":u8"Проводник: ждём переподключения и возвращения игрока к проводнику."));return;
        }
        // Old guest lifetime is retired. Refetch the actual surviving guide
        // and full original conditions on the new durable common checkpoint;
        // NEVER read or reuse old native member pointers after retirement.
        guide=smart_cast<CGameObject*>(Level().Objects.net_Find(selected.guide_id));
        const auto after=guide?inspect_remote(*guide):std::nullopt;
        if(!after||after->dialog->get_sd()!=before->dialog->get_sd()||!remote_binding_current(selected,false)){refused();return;}
        const auto rows=tq_native::canonical_info_rows(*g_actor);if(!rows){refused();return;}
        const auto earliest=Level().GetGameTime();began_reply=true;
        // The real stock silent NPC reply performs TransferInfo and
        // dialogs.break_dialog in their AUTHORED native order. Its original
        // guide script and existing group route owner perform any travel.
        after->reply->Action(after->guide,g_actor,rule->topic.data(),remote_reply.data());
        if(!remote_binding_current(selected,false)||!g_actor->HasInfo(remote_flag.data()))throw std::runtime_error("stock guide continuation scope");
        const auto written=tq_native::canonical_info_rows(*g_actor);
        if(!written||!typed_stock_quest::metadata::exact_info_append(*rows,*written,
              remote_flag,earliest,Level().GetGameTime()))throw std::runtime_error("stock guide continuation readback");
        if(!stock_quest::refresh_canonical_journal())native::invalidate_journal_observation();
        Msg("OXRMP: original guest free guide departure continued after verified common save");
    }catch(...){
        if(began_reply){tq_native::corrupt.store(true);native::invalidate_journal_observation();native::fence_dropin_base();}
        refused();
    }
#endif
}
bool zulus_finished_opening(const CGameObject& proposed)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{
        if(!g_pGameLevel)return false;
        auto* zulus=dynamic_cast<CAI_Stalker*>(Level().Objects.net_Find(proposed.ID()));
        if(!zulus||zulus!=&proposed||zulus->cNameSect()!="jup_b15_zulus"||zulus->GetStartDialog()!=zulus_start.data()||!g_actor||
           !tq_native::story_callbacks_readable(*g_actor)||!tq_native::stock_story_queue_idle(*g_actor))return false;
        const auto profile=zulus->CharacterInfo().OXRMP_SpecificCharacterId();
        const auto known=tq_native::canonical_info(*g_actor);
        if(profile!="jup_b15_zulus"||!known||!known->count(std::string(zulus_finished_intro))||!known->count(std::string(zulus_setup))||
           !tq_native::current_story_source(std::string(zulus_setup)))return false;
        const auto* source=tq_native::unique<CPhraseDialog>(zulus_start.data());
        if(!source||!source->_xml||stock_registry_xml::source(source->_xml->m_xml_file_name)!=&stock_registry_xml::sources[2]||
           !original_surge_task::cop_resource("$game_config$",stock_registry_xml::sources[2].path,stock_registry_xml::sources[2].pin))return false;
        // Exact stock greeting: root repeats the existing setup info (no
        // new receive); the already completed drinking/cutscene condition
        // selects silent member 2 then actual passive NPC answer 21.
        CPhraseDialog actual;actual.Load(zulus_start.data());return exact_loaded_xml(zulus_start,2,actual);
    }catch(...){return false;}
#else
    (void)proposed;return false;
#endif
}
bool zulus_resume_ready(const guest_story::Scope& scope,const CGameObject& guide,const checkpoint_transfer::NativeReceipt& receipt)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{
        if(!pending_zulus||pending_zulus->request.guide!=&guide||!new_zulus_role(*pending_zulus,scope,receipt))return false;
        const auto stock=inspect_zulus(guide);return stock&&zulus_current(pending_zulus->request,*stock);
    }catch(...){return false;}
#else
    (void)scope;(void)guide;(void)receipt;return false;
#endif
}
bool finish_zulus(const native_guest_dialogue::Accepted& accepted,const guest_story::Scope& scope,const CGameObject& guide,
                  const checkpoint_transfer::NativeReceipt& receipt,bool confirm)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    bool started=false;
    try{
        if(!zulus_resume_ready(scope,guide,receipt)||accepted.request().verb!=native_guest_dialogue::Verb::choose||
           !accepted.live(native_guest_motion::millis())||!accepted.lease().body_lifetime().same(scope.lease_life)||
           !accepted.lease().control_lifetime().same(receipt.link_lifetime()))return false;
        const auto stock=inspect_zulus(guide);if(!stock||!zulus_current(pending_zulus->request,*stock))return false;
        auto selected=std::move(*pending_zulus);pending_zulus.reset(); // one exact resumed member choice
        if(!confirm)return true; // actual stock phrase 12 has no action or flag
        const auto rows=tq_native::canonical_info_rows(*g_actor);if(!rows)return false;
        const auto earliest=Level().GetGameTime();tq_native::EffectWindow effect;started=true;
        // Genuine original member 11 after the NPC's earlier verified save.
        // Canonical actor0 is the stock script owner; the actual original
        // cutscene and group level changer respond to its native info call.
        stock->native.reply->Action(g_actor,stock->native.guide,zulus_topic.data(),"11");
        if(!remote_binding_current(selected.request,false)||!g_actor->HasInfo(zulus_flag.data()))throw std::runtime_error("stock Zulus continuation scope");
        const auto written=tq_native::canonical_info_rows(*g_actor);
        if(!written||!typed_stock_quest::metadata::exact_info_append(*rows,*written,zulus_flag,earliest,Level().GetGameTime()))
            throw std::runtime_error("stock Zulus continuation readback");
        if(!stock_quest::refresh_canonical_journal())native::invalidate_journal_observation();
        tq_native::managed_conversations().invalidate_after_write();
        Msg("OXRMP: original guest Zulus departure confirmed after verified NPC save and member rejoin");return true;
    }catch(...){
        if(started){pending_zulus.reset();tq_native::corrupt.store(true);native::invalidate_journal_observation();native::fence_dropin_base();}
        refused();return false;
    }
#else
    (void)accepted;(void)scope;(void)guide;(void)receipt;(void)confirm;return false;
#endif
}
bool paid_wallet_contact(const guest_story::Scope& scope,const CGameObject& guide)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{return paying_contact&&paying_contact->guide==&guide&&guest_story::same_owner_scope(paying_contact->scope,scope)&&
        guide.cNameSect()==paying_contact->fare.section;}catch(...){return false;}
#else
    (void)scope;(void)guide;return false;
#endif
}
int paid_action(const char* action,const CGameObject* first,const CGameObject* second,const char* topic,const char* phrase)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    if(paying_action){
        auto& current=*paying_action;
        try{
            if(current.fault||!action||!topic||!phrase||first!=current.guide||second!=current.actor||current.fare.topic!=topic||std::string_view(current.fare.finish)!=phrase){current.fault=true;return -1;}
            if(std::string_view(current.fare.callback)==action&&fee_turn(current.fare,current.claimed,current.paid,current.closed)){
                current.claimed=true; // cannot reenter the same relocation
                // The exact original helper calls db.actor:transfer_money.
                // Adapt ONLY its proved amount/direction to the actual
                // independent member and stock NPC, not the host wallet.
                if(!current.fee()||current.fault){current.fault=true;return -1;}
                current.paid=true;return 1;
            }
            if(std::string_view(action)=="dialogs.break_dialog"&&close_turn(current.fare,current.claimed,current.paid,current.closed)){current.closed=true;return 0;}
            current.fault=true;return -1;
        }catch(...){current.fault=true;return -1;}
    }
#else
    (void)action;(void)first;(void)second;(void)topic;(void)phrase;
#endif
    return 0;
}
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
bool try_paid_member(const checkpoint_transfer::NativeReceipt& receipt,const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,
                     const guest_story::Scope& scope,const personal_currency::native::WalletRead& wallet)noexcept{
    namespace currency=personal_currency::native;
    namespace tq=typed_stock_quest;
    if(!pending_paid||paying_contact||paying_action||!wallet)return false;
    bool started=false;
    try{
        const auto& pending=*pending_paid;const auto& old=pending.request;
        if(!pending_inventory::same(scope.member,old.scope.member))return false;
        const auto saved=party_rollback::host_live_package_proof();
        if(native_guest_motion::millis()>=pending.deadline||!remote_binding_current(old,false)||
           (saved&&!(saved->package.base==pending.saved))){pending_paid.reset();refused();return true;}
        if(!saved||!receipt.live()||receipt.side()!=checkpoint_transfer::NativeSide::host||
           !pending_inventory::same(receipt.member(),scope.member)||!(receipt.offer().base==pending.saved)||
           !guest_story::valid(scope)||!scope.managed||!old.scope.managed||
           old.scope.lease_life.alive()||old.scope.actor_life.alive()||old.scope.owner_life.alive()||
           scope.lease_life.same_retirement_origin(old.scope.lease_life)||scope.actor_life.same_retirement_origin(old.scope.actor_life)||
           scope.owner_life.same_retirement_origin(old.scope.owner_life))return false;
        const auto actual=guest_story::native::verified_managed_dialogue_contact(ticket,witness);const auto journal=tq_native::canonical();
        if(!actual||!actual->actor||!guest_story::same_owner_scope(actual->scope,scope)||!journal)return false;
        const auto live=tq_native::contact(*actual->actor,journal->context,scope,true);
        if(!live||live->simulation||live->object!=old.guide||live->agent!=old.guide_agent||!tq_native::stock_close_idle(*actual->actor,*live))return false;
        const auto expected=wallet(scope);
        const auto amount=expected?currency::managed_wallet_observed(ticket,witness,scope,*expected,wallet):std::nullopt;
        if(!old.fare||!expected||!amount||amount!=old.money||!funded(*old.fare,*amount)){pending_paid.reset();refused();return true;}
        auto route=inspect_remote(*live->object,old.fare->topic,amount);if(!route||route->fare!=old.fare)return false;
        const auto& terms=*old.fare;
        const tq::Scope contact{journal->context,scope.peer,scope.native_actor,scope.native_client,live->object->ID(),
            live->object->story_id(),live->agent,scope.member.player(),scope.lease_life,scope.actor_life,scope.scene_life,scope.owner_life,
            live->object,scope.actor,scope.native_owner,tq_native::visit_identity(scope),live->script,live->registry_identity};
        PaymentContact contact_scope{scope,live->object,terms};
        struct EndContact{~EndContact(){paying_contact=nullptr;paying_action=nullptr;}} end_contact;
        paying_contact=&contact_scope;
        stock_quest::Window exclusive(true);if(!exclusive.clean())return false;
        const auto cash=currency::managed_npc_balance(ticket,witness,scope,contact);
        const tq::MintReward fee{terms.callback,terms.price,false,true,false};
        const auto story_before=tq_native::bag(*g_actor);const auto info=tq_native::canonical_info_rows(*g_actor);
        if(!cash||!story_before||!info||!currency::managed_observed_wallet_available(ticket,witness,scope,contact,*expected,cash,fee,wallet)||
           !exclusive.clean()||!remote_binding_current(old,false))return false;
        // Move the one selected route out BEFORE native actions. After
        // this boundary a fault cannot re-run the debit or original flag.
        auto selected=std::move(*pending_paid);pending_paid.reset();
        const auto earliest=Level().GetGameTime();
        const std::function<bool()> settle=[&]{return exclusive.clean()&&remote_binding_current(selected.request,false)&&
            currency::managed_observed_wallet_reward(ticket,witness,scope,contact,*expected,cash,fee,wallet);};
        PaymentAction payment{route->guide,g_actor,settle,terms};paying_action=&payment;
        tq_native::EffectWindow effect;started=true;
        route->reply->Action(route->guide,g_actor,terms.topic.data(),terms.finish);
        paying_action=nullptr;
        if(payment.fault||!payment.paid||!payment.closed||!exclusive.clean()||!remote_binding_current(selected.request,false)||!g_actor->HasInfo(terms.flag))
            throw std::runtime_error("stock paid guide continuation");
        auto member_after=*expected;member_after.money=*amount-terms.price;
        auto npc_after=*cash;npc_after.money+=terms.price;
        const auto verified=wallet(scope);const auto counter=currency::managed_npc_balance(ticket,witness,scope,contact);
        const auto written=tq_native::canonical_info_rows(*g_actor);const auto host_after=tq_native::bag(*g_actor);
        if(!verified||!(*verified==member_after)||!counter||!(*counter==npc_after)||!host_after||!(*host_after==*story_before)||!written||
           !typed_stock_quest::metadata::exact_info_append(*info,*written,terms.flag,earliest,Level().GetGameTime()))
            throw std::runtime_error("stock paid guide wallet readback");
        if(!stock_quest::refresh_canonical_journal())native::invalidate_journal_observation();
        tq_native::managed_conversations().invalidate_after_write();
        Msg("OXRMP: original guest paid guide departure settled from verified new personal wallet after common save");return true;
    }catch(...){
        paying_contact=nullptr;paying_action=nullptr;
        // The last common immutable save was BEFORE any fee or travel
        // flag. If the stock terminal began, only real common rollback may
        // recover a partial native effect; never guess a compensating fee.
        if(started){pending_paid.reset();tq_native::corrupt.store(true);native::invalidate_journal_observation();native::fence_dropin_base();}
        refused();return true;
    }
}
#endif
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
        actor_=npc_save(*rule_)?second:first;npc_=npc_save(*rule_)?first:second;scene_=g_pGameLevel;
        npc_id_=npc_->ID();actor_birth_=actor_->spawn_time();npc_birth_=npc_->spawn_time();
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
        exact_owner(*rule_,npc_save(*rule_)?npc_:actor_,npc_save(*rule_)?actor_:npc_);}catch(...){}
#endif
    if(attempt_&&active==attempt_.get())active=nullptr;
    if(!ok)refused();return ok;
}
}
