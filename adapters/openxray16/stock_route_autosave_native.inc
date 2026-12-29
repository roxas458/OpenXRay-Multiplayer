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
#include "Torch.h"
#include "UIGameCustom.h"
#include "xrEngine/CustomHUD.h"
extern bool g_bDisableAllInput;
#include "party_rollback_hooks.hpp"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
#include "stock_registry_xml_pins.hpp"
#include "stock_alife_condition_native.hpp"
#include "stock_actor_wallet_binding_native.hpp"
#include "managed_scripted_emission.hpp"
#include "private_route_hooks.hpp"
#endif
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "PhysicObject.h"
#include "xrEngine/XR_IOConsole.h"
#include "xrServerEntities/xrServer_Objects_ALife.h"
#include "xrServerEntities/script_ini_file.h"
#include "cop_box_script.hpp"
#include "stock_task_shared_effect_native.hpp"
#include "managed_npc_fire_stock.hpp"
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
    bool zulus{},zulus_full_crew{};std::string zulus_counter;const void* zulus_task{};const Fare* fare{};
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
// The actual full-crew terminal runs the original UI callback only after
// every active member's pre-cutscene checkpoint has retired. Its original
// closures capture three small restoration variables; require idle values
// and rooted native UI/game bindings instead of a generic Lua action grant.
struct ZulusUiFunction {const char* module;const char* name;const char* args;const char* capture;const Pin* pin;unsigned begin,end;};
constexpr ZulusUiFunction zulus_ui_sources[]{
    {"dialogs","disable_ui","first_speaker,second_speaker",nullptr,&stock_alife_condition::detail::inputs[0],20538,20598},
    {"xr_effects","disable_ui","actor,npc,p","ui_active_slot",&effects_pin,1481,1938},
    {"xr_effects","disable_actor_nightvision","actor,npc","actor_nightvision",&effects_pin,84103,84283},
    {"xr_effects","disable_actor_torch","actor,npc","actor_torch",&effects_pin,84582,84724}};
struct ZulusUiRead {const CScriptGameObject* actor;const std::array<Bytes,4>* source;bool exact{};};
int zulus_ui_lua(lua_State* vm){
    auto* out=static_cast<ZulusUiRead*>(lua_touserdata(vm,1));
    if(!out||!out->actor||!out->source||!lua_checkstack(vm,180))return 0;
    int functions[4]{};
    for(unsigned n=0;n<4;++n){
        const auto& rule=zulus_ui_sources[n];
        if(!orig::module(vm,rule.module)||!orig::raw_member(vm,lua_gettop(vm),rule.name))return 0;
        const int fn=lua_gettop(vm);functions[n]=fn;
        const auto bytes=orig::code(vm,fn,rule.capture?1:0);
        if(!bytes||!(*bytes==(*out->source)[n])||!orig::environment(vm,fn,rule.module))return 0;
        if(rule.capture){
            const auto* name=lua_getupvalue(vm,fn,1);if(!name||std::strcmp(name,rule.capture)||
               (n==1?(lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=0):(lua_type(vm,-1)!=LUA_TBOOLEAN||lua_toboolean(vm,-1))))return 0;
            lua_pop(vm,1);
        }
        if(lua_getupvalue(vm,fn,rule.capture?2:1))return 0;
    }
    if(!orig::resolve(vm,functions[0],"xr_effects")||!orig::raw_member(vm,lua_gettop(vm),"disable_ui")||!lua_rawequal(vm,functions[1],-1)||
       !orig::resolve(vm,functions[1],"disable_actor_nightvision")||!lua_rawequal(vm,functions[2],-1)||
       !orig::resolve(vm,functions[1],"disable_actor_torch")||!lua_rawequal(vm,functions[3],-1)||
       !orig::resolve(vm,functions[1],"level")||!cutscene_binding::exact(vm,1,0,lua_gettop(vm))||
       !orig::resolve(vm,functions[1],"get_hud")||!cutscene_binding::exact(vm,3,0,lua_gettop(vm))||!cutscene_binding::exact(vm,2))return 0;
    if(!orig::module(vm,"db"))return 0;const int db=lua_gettop(vm);
    for(unsigned n=1;n<4;++n)if(!orig::resolve(vm,functions[n],"db")||!lua_rawequal(vm,db,-1))return 0;
    if(!orig::raw_member(vm,db,"actor"))return 0;const int actor=lua_gettop(vm);
    if(!stock_actor_wallet_condition::binding::exact_object(vm,actor,out->actor)||!cutscene_binding::exact(vm,0,actor))return 0;
    out->exact=true;return 0;
}
CTorch* zulus_torch(CActor& actor){
    auto* item=actor.inventory().GetItemFromInventory("device_torch");auto* torch=smart_cast<CTorch*>(item);
    if(!torch||!Level().Server||!item||item->m_pInventory!=&actor.inventory()||torch->H_Parent()!=&actor||torch->getDestroy()||
       Level().Objects.net_Find(torch->ID())!=torch)return nullptr;
    const auto* entity=dynamic_cast<const CSE_ALifeInventoryItem*>(Level().Server->ID_to_entity(torch->ID()));
    return entity&&entity->base()&&entity->base()->ID_Parent==actor.ID()&&entity->base()->owner==Level().Server->GetServerClient()&&entity->base()->s_name=="device_torch"?torch:nullptr;
}
bool zulus_full_ui(CActor& actor){
    if(!g_pGameLevel||&actor!=g_actor||Level().CurrentEntity()!=&actor||Level().CurrentControlEntity()!=&actor||
       !actor.g_Alive()||actor.Holder()||actor.input_external_handler_installed()||g_bDisableAllInput||Device.Paused()||Device.dwPrecacheFrame||
       psActorFlags.test(AF_GODMODE)||!CurrentGameUI()||CurrentGameUI()->TopInputReceiver()||!CurrentGameUI()->GameIndicatorsShown()||!zulus_torch(actor))return false;
    auto* vm=GEnv.ScriptEngine?GEnv.ScriptEngine->lua():nullptr;
    if(!vm||GEnv.ScriptEngine->current_thread()||lua_gethook(vm)||!actor.OXRMP_ExistingLuaGameObject())return false;
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return false;std::array<Bytes,4> prototypes;
    for(unsigned n=0;n<4;++n){
        const auto& row=zulus_ui_sources[n];const auto body=stock_alife_condition::detail::mounted_slice(*row.pin,row.begin,row.end);if(!body)return false;
        const auto prefix=row.capture?std::string("local ")+row.capture+"; ":std::string{};
        const auto chunk=prefix+"return function("+row.args+")"+*body;lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,chunk.data(),chunk.size(),"=oxrmp_zulus_cutscene")||lua_pcall(scratch.vm,0,1,0))return false;
        const auto code=orig::code(scratch.vm,1,row.capture?1:0);if(!code)return false;prototypes[n]=*code;
    }
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);ZulusUiRead read{actor.OXRMP_ExistingLuaGameObject(),&prototypes};const auto rc=lua_cpcall(vm,zulus_ui_lua,&read);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !rc&&read.exact&&actor.OXRMP_ExistingLuaGameObject()==read.actor;
}
bool zulus_ui_settled(CActor& actor){
    auto* torch=zulus_torch(actor);return torch&&!torch->torch_active()&&!torch->GetNightVisionStatus()&&g_bDisableAllInput&&
        psActorFlags.test(AF_GODMODE_RT)&&!psHUD_Flags.test(HUD_WEAPON_RT2)&&CurrentGameUI()&&!CurrentGameUI()->GameIndicatorsShown()&&!actor.IsTalking();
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
struct ZulusRoute {NativeRoute native;std::string counter;const void* task{};bool full_crew{};};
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
    // Both genuine complementary counters and the original shared task
    // gate determine which NPC response exists. A mismatch is never a
    // fallback to the other departure, nor a synthetic all-three crew.
    if(!count||!count->passed||!not3||!full||full->passed==not3->passed||count->identity!=not3->identity||count->identity!=full->identity||
       !running||running->passed||!clear||!clear->passed||!zulus_suit(*g_actor)||
       !stock_script_shape::stock_close_pair(vm,"dialogs.break_dialog")||!exact_remote_close(*g_actor,*guide))return {};
    const bool all_three=full->passed;
    const auto save_id=all_three?"2":"1";const auto finish_id=all_three?"21":"11";
    rule=find(zulus_topic,save_id);
    if(!rule||!loaded_script(*rule,*g_actor)||(all_three&&!zulus_full_ui(*g_actor)))return {};
    const auto* row=tq_native::unique<CPhraseDialog>(zulus_topic.data());
    if(!row||!row->_xml||stock_registry_xml::source(row->_xml->m_xml_file_name)!=&stock_registry_xml::sources[rule->xml]||
       !original_surge_task::cop_resource("$game_config$",stock_registry_xml::sources[rule->xml].path,stock_registry_xml::sources[rule->xml].pin))return {};
    // Exact original authored cutscene and destination changer logic, not
    // locally minted group-spawn/teleport commands.
    static constexpr original_surge_task::cop::Pin logic{5280,{{0x92,0xfc,0x24,0xbc,0xb2,0xa3,0xd7,0x9b,0x53,0x0d,0x15,0x2e,0x68,0x9e,0x0e,0xf9,0xc1,0xd3,0xef,0xd3}},UINT64_C(0x013050324f195b28)};
    if(!original_surge_task::cop_resource("$game_config$","scripts\\jupiter\\jup_b219_sr_control.ltx",logic))return {};
    auto dialog=std::make_unique<CPhraseDialog>();dialog->Load(zulus_topic.data());
    const auto* data=dialog->get_sd();if(!data||!data->IsLoaded())return {};
    const auto* saved=data->m_PhraseGraph.vertex(save_id);const auto* confirm=data->m_PhraseGraph.vertex(finish_id);const auto* refuse=data->m_PhraseGraph.vertex("12");
    if(!saved||!confirm||!refuse||!saved->data()||!confirm->data()||!refuse->data())return {};
    const auto* save=saved->data()->GetScriptHelper();const auto* finish=confirm->data()->GetScriptHelper();const auto* decline=refuse->data()->GetScriptHelper();
    if(!save||!finish||!decline||!exact_xml(*rule,*dialog,*save)||finish->Actions().size()!=(all_three?2u:1u)||
       finish->Actions().back()!="dialogs.break_dialog"||(all_three&&finish->Actions().front()!="dialogs.disable_ui")||
       confirm->data()->IsFinalizer()!=all_three||finish->OXRMP_GiveInfos().size()!=1||finish->OXRMP_GiveInfos().front()!=zulus_flag.data()||!finish->OXRMP_DisableInfos().empty()||
       decline->OXRMP_ContextFlags()!=0u||!confirm->edges().empty()||!refuse->edges().empty())return {};
    return ZulusRoute{NativeRoute{std::move(dialog),save,finish,guide},count->identity,exact_task,all_three};
}
bool zulus_current(const RemotePending& old,const ZulusRoute& actual){
    return old.zulus&&old.zulus_full_crew==actual.full_crew&&old.zulus_counter==actual.counter&&old.zulus_task==actual.task&&remote_binding_current(old,false);
}
bool new_zulus_role(const PaidPending& pending,const guest_story::Scope& scope,const checkpoint_transfer::NativeReceipt& receipt){
    const auto& old=pending.request;
    const auto saved=party_rollback::host_live_package_proof();
    return !old.zulus_full_crew&&native_guest_motion::millis()<pending.deadline&&remote_binding_current(old,false)&&saved&&saved->package.base==pending.saved&&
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
std::optional<bool> zulus_branch(const CGameObject& guide)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{if(pending_remote||pending_paid||pending_zulus||remote_execution||active)return {};
        const auto route=inspect_zulus(guide);if(route)return route->full_crew;
    }catch(...){}
#else
    (void)guide;
#endif
    return {};
}
bool stage_remote(const native_guest_dialogue::Accepted& accepted,const guest_story::Scope& scope,const CGameObject& guide,std::string_view topic,
                  std::optional<std::uint32_t> money,const Fare* offered,bool zulus_full_crew)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{
        if(pending_remote||pending_paid||pending_zulus||remote_execution||active||!guest_story::valid(scope)||scope.role!=guest_story::Role::managed_host_participant||
           !scope.managed||accepted.request().verb!=native_guest_dialogue::Verb::choose||!accepted.live(native_guest_motion::millis())||
           !accepted.lease().body_lifetime().same(scope.lease_life)||accepted.lease().peer()!=scope.peer)return false;
        const auto zulus=topic==zulus_topic?inspect_zulus(guide):std::nullopt;
        const auto route=topic==zulus_topic?std::nullopt:inspect_remote(guide,topic,money);
        if(topic==zulus_topic?(!zulus||offered||zulus->full_crew!=zulus_full_crew):(!route||route->fare!=offered||zulus_full_crew))return false;
        auto* body=smart_cast<CActor*>(Level().Objects.net_Find(scope.native_actor));
        if(!body||body!=scope.actor)return false;
        RemotePending next{accepted,scope,g_actor,&guide,g_pGameLevel,guide.ID(),g_actor->spawn_time(),guide.spawn_time(),body->spawn_time(),
            private_route_native::scene_serial(&Level()),managed_scripted_emission::native_load_serial(),runtime::talk_agent(guide.ID()),offered!=nullptr,money,topic==zulus_topic,zulus_full_crew,zulus?zulus->counter:std::string{},zulus?zulus->task:nullptr,offered};
        if(!next.scene_serial||!next.load||!next.guide_agent||!remote_binding_current(next,true))return false;
        pending_remote=std::move(next);return true;
    }catch(...){return false;}
#else
    (void)accepted;(void)scope;(void)guide;(void)topic;(void)money;(void)offered;(void)zulus_full_crew;return false;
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
        const auto* rule=find(topic,selected.zulus?(selected.zulus_full_crew?"2":"1"):selected.fare?selected.fare->choose:"11");const auto translation=StringTable().translate(rule->translation.data());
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
            if(selected.zulus_full_crew){
                // No second member choice exists in the authored all-three
                // graph. The original finalizer must run now, with actor0
                // and the surviving story NPC, never an old guest pointer.
                guide=smart_cast<CGameObject*>(Level().Objects.net_Find(selected.guide_id));
                const auto after=guide?inspect_zulus(*guide):std::nullopt;
                if(!after||after->native.dialog->get_sd()!=before->dialog->get_sd()||!zulus_current(selected,*after)||!zulus_full_ui(*g_actor)){refused();return;}
                const auto rows=tq_native::canonical_info_rows(*g_actor);if(!rows){refused();return;}
                const auto earliest=Level().GetGameTime();began_reply=true;
                tq_native::EffectWindow effect;
                after->native.reply->Action(g_actor,after->native.guide,zulus_topic.data(),"21");
                const auto written=tq_native::canonical_info_rows(*g_actor);
                if(!remote_binding_current(selected,false)||!g_actor->HasInfo(zulus_flag.data())||!zulus_ui_settled(*g_actor)||!written||
                   !typed_stock_quest::metadata::exact_info_append(*rows,*written,zulus_flag,earliest,Level().GetGameTime()))
                    throw std::runtime_error("stock full Zulus cutscene continuation");
                if(!stock_quest::refresh_canonical_journal())native::invalidate_journal_observation();
                tq_native::managed_conversations().invalidate_after_write();
                Msg("OXRMP: original full crew Zulus departure started after verified common save");return;
            }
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
// The two original X8 physical routes start effects *inside* the stock
// ph_idle pick_section callback; unlike guide phrases, checking a save
// after the callback is too late. Establish the exact same original slot
// synchronously before permitting any of that stock script's effects.
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace {
namespace lift_lua=ground_native::cop_box;
namespace lift_row=stock_story_zone::detail;
namespace lift_effect=stock_dynamic_reward::source;
struct LiftRule {const char *name,*level,*path,*section,*tip,*info,*translation,*use;original_surge_task::cop::Pin pin;};
constexpr LiftRule lifts[]{
    {"pri_b306_ph_button","pripyat",R"(scripts\pripyat\pri_b306_ph_button.ltx)","ph_idle@open","st_pri_b306_go_down",
     "{!actor_has_item(zat_a23_labx8_key)}ph_idle@closed","st_save_uni_pri_to_labx8",
     "ph_idle@teleport%=scenario_autosave(st_save_uni_pri_to_labx8)+pri_b306_actor_to_lab=disable_ui=run_postprocess(fade_in)%",
     {964,{{0x7d,0x24,0x33,0x7c,0x13,0x0c,0x0d,0xaf,0xa5,0x6d,0x9d,0x58,0x77,0x2f,0x06,0x41,0xb7,0x9a,0x2d,0xe0}},UINT64_C(0x131b923d737bd9ab)}},
    {"lx8_lift_button","labx8",R"(scripts\labx8\lx8_lift_button.ltx)","ph_idle@closed","st_lx8_lift_button",
     "{!actor_has_item(zat_a23_labx8_key)}ph_idle@locked","st_save_uni_labx8_to_pri",
     "ph_idle@teleport%=scenario_autosave(st_save_uni_labx8_to_pri)=disable_ui=run_postprocess(fade_in)%",
     {827,{{0xc7,0x90,0xaf,0x06,0xd1,0x96,0x8c,0x83,0x82,0x64,0x51,0x15,0x2a,0x43,0x0c,0x54,0x59,0xd2,0x77,0x5a}},UINT64_C(0x12b31402e50ee9cb)}}};
constexpr orig::Pin ph_idle_pin{"ph_idle.script",2911,UINT64_C(0x841420d0e70ed887),
    {{0x61,0x0f,0x28,0x3e,0x6d,0x66,0x7d,0x61,0xae,0x49,0x22,0xcc,0xaf,0xf9,0x6b,0xb8,0x06,0x5d,0x2e,0x85}}};
bool lift_pins(const LiftRule& r){
    using original_surge_task::cop_resource;using managed_shelter_native::cop_cover_callback;
    return cop_resource("$game_config$",r.path,r.pin)&&
        cop_resource("$game_scripts$","xr_logic.script",{53145,{{0xf5,0x27,0x79,0x6a,0x76,0x2a,0x0b,0x8a,0xd8,0x57,0x60,0x9e,0x2a,0x14,0x3c,0x5a,0xa1,0x39,0x88,0x1b}},UINT64_C(0xfa3f65b57448548e)})&&
        cop_cover_callback("xr_logic","issue_event","xr_logic.script",530,550)&&
        cop_cover_callback("xr_logic","pick_section_from_condlist","xr_logic.script",567,678)&&
        cop_cover_callback("xr_logic","switch_to_section","xr_logic.script",682,710)&&
        cop_cover_callback("xr_effects","disable_ui","xr_effects.script",48,69)&&
        cop_cover_callback("xr_effects","run_postprocess","xr_effects.script",163,176);
}
const LiftRule* lift_rule(CGameObject& object){
    const auto* name=object.cName().c_str();if(!name)return nullptr;
    for(const auto& r:lifts)if(!std::strcmp(r.name,name))return &r;
    return nullptr;
}
std::optional<Bytes> lift_use_prototype(){
    const auto body=stock_alife_condition::detail::mounted_slice(ph_idle_pin,1543,1759);
    if(!body)return {};
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    const auto text="return function(self,obj,actor)"+*body;
    if(!scratch.vm||luaL_loadbuffer(scratch.vm,text.data(),text.size(),"=oxrmp_x8_use_shape")||lua_pcall(scratch.vm,0,1,0))return {};
    return orig::code(scratch.vm,1,0);
}
struct LiftRead {CGameObject* button;const LiftRule* rule;const Bytes* use,*save;int current{};}; // 0 unknown, -1 inert, +1 route
int inspect_lift(lua_State* vm){
    try{
        auto* out=static_cast<LiftRead*>(lua_touserdata(vm,1));if(!out||!out->button||!out->rule||!out->use||!out->save||!lua_checkstack(vm,180))return 0;
        auto* object=out->button;const auto& r=*out->rule;auto* binder=object->GetScriptBinderObject();
        const auto* cls=orig::klass(vm,"bind_physic_object","generic_physics_binder");
        if(!cls||!binder||!binder->m_object||binder->m_object!=object->OXRMP_ExistingLuaGameObject()||!luabind::get_back_reference(vm,binder)||
           !orig::exact_instance(vm,lua_gettop(vm),cls,"generic_physics_binder"))return 0;
        const int userdata=lua_gettop(vm);lua_getfenv(vm,userdata);const int own=lua_gettop(vm);
        if(!lua_istable(vm,own)||!lift_lua::bool_field(vm,own,"initialized",true)||!orig::raw_member(vm,own,"st")||!orig::plain(vm,lua_gettop(vm)))return 0;
        const int storage=lua_gettop(vm);
        if(!orig::module(vm,"db")||!orig::raw_member(vm,lua_gettop(vm),"storage")||!orig::plain(vm,lua_gettop(vm)))return 0;
        lua_pushinteger(vm,object->ID());lua_rawget(vm,-2);
        if(!lua_rawequal(vm,-1,storage)||!lift_lua::string_field(vm,storage,"active_scheme","ph_idle")||
           !lift_lua::string_field(vm,storage,"ini_filename",r.path)||!orig::raw_member(vm,storage,"overrides")||!orig::plain(vm,lua_gettop(vm))||
           !orig::raw_member(vm,storage,"active_section")||lua_type(vm,-1)!=LUA_TSTRING)return 0;
        const std::string section=lua_tostring(vm,-1);lua_pop(vm,1);
        if(section!="ph_idle@open"&&section!="ph_idle@closed"&&section!="ph_idle@locked"&&section!="ph_idle@wait_for_start"&&section!="ph_idle@teleport"&&section!="ph_idle@in"&&section!="ph_idle@wait"&&section!="ph_idle@out")return 0;
        if(!orig::raw_member(vm,storage,"ini")||lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(luabind::detail::object_rep))return 0;
        const int ini_userdata=lua_gettop(vm);const auto* rep=luabind::detail::get_instance(vm,ini_userdata);
        auto* ini=rep?static_cast<CScriptIniFile*>(rep->get_instance(luabind::detail::registered_class<CScriptIniFile>::id).first):nullptr;
        if(!ini||!ini->section_exist(section.c_str()))return 0;
        const auto same=[&](const char* key,const char* expected){
            if(!ini->line_exist(section.c_str(),key))return false;const auto* raw=ini->r_string(section.c_str(),key);
            return raw&&xr_strlen(raw)<1024&&lift_effect::compact(raw)==expected;};
        if(!orig::raw_member(vm,storage,"ph_idle")||!orig::plain(vm,lua_gettop(vm)))return 0;
        const int scheme=lua_gettop(vm);
        if(!lift_lua::string_field(vm,scheme,"scheme","ph_idle")||!lift_lua::string_field(vm,scheme,"section",section.c_str())||
           !orig::raw_member(vm,scheme,"ini")||!lua_rawequal(vm,ini_userdata,-1)||!orig::raw_member(vm,scheme,"npc")||
           !stock_actor_wallet_condition::binding::exact_object(vm,lua_gettop(vm),binder->m_object))return 0;
        if(!orig::raw_member(vm,scheme,"actions")||!orig::plain(vm,lua_gettop(vm)))return 0;
        const int actions=lua_gettop(vm);lua_pushnil(vm);if(!lua_next(vm,actions)||!lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return 0;
        const int action=lua_gettop(vm)-1;const int keep=lua_gettop(vm);
        const auto* idle_cls=orig::klass(vm,"ph_idle","action_idle");
        if(!idle_cls||!orig::exact_instance(vm,action,idle_cls,"action_idle")||!orig::member(vm,action,"use_callback"))return 0;
        const int fn=lua_gettop(vm);const auto loaded=orig::code(vm,fn,0);
        if(!loaded||!(*loaded==*out->use)||!orig::environment(vm,fn,"ph_idle"))return 0;
        lua_getfenv(vm,action);const int action_fields=lua_gettop(vm);
        if(!orig::raw_member(vm,action_fields,"object")||!stock_actor_wallet_condition::binding::exact_object(vm,lua_gettop(vm),binder->m_object)||
           !orig::raw_member(vm,action_fields,"st")||!lua_rawequal(vm,scheme,-1))return 0;
        lua_settop(vm,keep);lua_pop(vm,1);if(lua_next(vm,actions))return 0; // sole actual active action
        if(section!=r.section){if(!ini->line_exist(section.c_str(),"on_use")&&lift_lua::absent(vm,scheme,"on_use"))out->current=-1;return 0;}
        if(ini->line_count(r.section)!=4||!same("on_info",r.info)||!same("on_use",r.use)||!same("tips",r.tip)||
           !ini->line_exist(r.section,"nonscript_usable")||!ini->r_bool(r.section,"nonscript_usable"))return 0;
        if(!orig::raw_member(vm,scheme,"on_use")||!lift_row::plain(vm,lua_gettop(vm),2))return 0;
        const int on_use=lua_gettop(vm);
        if(!lift_row::field(vm,on_use,"name","on_use")||!orig::raw_member(vm,on_use,"condlist")||!lift_row::plain(vm,lua_gettop(vm),1))return 0;
        lua_rawgeti(vm,-1,1);const int row=lua_gettop(vm);
        if(!lift_row::plain(vm,row,3)||!lift_row::field(vm,row,"section","ph_idle@teleport")||
           !orig::raw_member(vm,row,"infop_check")||!lift_row::plain(vm,lua_gettop(vm),0))return 0;
        std::vector<lift_effect::Effect> effects{{"scenario_autosave",{r.translation},false,true,true}};
        if(std::string_view(r.level)=="pripyat")effects.push_back({"pri_b306_actor_to_lab",{},true,true,false});
        effects.push_back({"disable_ui",{},false,true,false});effects.push_back({"run_postprocess",{"fade_in"},false,true,true});
        if(!stock_task_shared_effect::exact_shape(vm,row,effects)||!orig::module(vm,"db")||!orig::raw_member(vm,lua_gettop(vm),"actor")||
           !stock_actor_wallet_condition::binding::exact_object(vm,lua_gettop(vm),g_actor->OXRMP_ExistingLuaGameObject())||
           !orig::module(vm,"xr_effects")||!orig::raw_member(vm,lua_gettop(vm),"scenario_autosave"))return 0;
        const int save=lua_gettop(vm);const auto actual=orig::code(vm,save,0);
        if(!actual||!(*actual==*out->save)||!orig::environment(vm,save,"xr_effects")||!orig::resolve(vm,save,"IsImportantSave")||
           !stock_route_autosave::binding::exact(vm,lua_gettop(vm)))return 0;
        out->current=1;
    }catch(...){}
    return 0;
}
int lift_current(CGameObject& button,const LiftRule& r){
    if(!g_pGameLevel||!g_actor||!g_actor->g_Alive()||g_actor->ID()!=0||Level().CurrentEntity()!=g_actor||Level().CurrentControlEntity()!=g_actor||
       !Level().Server||!g_ai_space||!ai().get_alife()||!Level().name().c_str()||r.level!=std::string_view(Level().name().c_str())||
       Level().Objects.net_Find(button.ID())!=&button||!button.getReady()||button.getDestroy()||button.H_Parent()||typeid(button)!=typeid(CPhysicObject)||
       !button.cNameSect().c_str()||!button.OXRMP_StockQuestPickupUseCallback()||!lift_pins(r))return 0;
    const auto* local=Level().Server->GetServerClient();const auto* entity=dynamic_cast<const CSE_ALifeObjectPhysic*>(Level().Server->ID_to_entity(button.ID()));
    const auto cls=button.GetClassId();
    if(!local||!party_rollback::stock_party_route_sender(local->ID.value())||!entity||entity->ID!=button.ID()||!entity->name_replace()||
       std::strcmp(entity->name_replace(),r.name)||entity->s_name!=button.cNameSect()||entity->owner!=local||entity->m_tClassID!=cls||
       !entity->m_bOnline||!entity->m_bALifeControl||ai().alife().objects().object(button.ID(),true)!=entity||
       (cls!=CLSID_OBJECT_PHYSIC&&(cls!=xray::make_clsid("O_PHYS_S")||!managed_npc_fire_stock::script_pair(button,cls,"CPhysicObject","se_item.se_physic","script_phys"))))return 0;
    auto* vm=GEnv.ScriptEngine?GEnv.ScriptEngine->lua():nullptr;
    const auto use=lift_use_prototype();const auto expected=source(rules[0]);
    if(!vm||GEnv.ScriptEngine->current_thread()||lua_gethook(vm)||!use||!expected)return 0;
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);LiftRead read{&button,&r,&*use,&expected->save};
    const int rc=lua_cpcall(vm,inspect_lift,&read);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(rc||read.current!=1)return rc?0:read.current;
    // Respect the original generator/key access state even when its
    // scheduled ph_idle lock predicate has not yet run this frame.
    const auto* key=g_actor->inventory().Get("zat_a23_labx8_key",true);
    if(!key||key->m_pInventory!=&g_actor->inventory()||key->object().H_Parent()!=g_actor||key->object().getDestroy()||
       (std::string_view(r.level)=="pripyat"&&!g_actor->HasInfo("pri_b306_lift_generator_started")))return 0;
    return 1;
}
struct LiftPass{
    const PhysicalGuard* owner{};const CGameObject* button{};const CActor* actor{};const void* scene{};
    const CScriptGameObject *button_lua{},*actor_lua{};std::string slot;bootstrap::BaselineId base;
    std::uint64_t serial{},scene_serial{},load{};u32 button_birth{},actor_birth{},frame{};u16 id{};
    bool replayed{},feedback{},fault{};
};
thread_local std::optional<LiftPass> lift_pass;
bool lift_scene_current(const LiftPass& pass){
    if(!g_pGameLevel||g_pGameLevel!=pass.scene||g_actor!=pass.actor||!g_actor->g_Alive()||Device.dwFrame!=pass.frame||
       private_route_native::scene_serial(&Level())!=pass.scene_serial||managed_scripted_emission::native_load_serial()!=pass.load||
       g_actor->spawn_time()!=pass.actor_birth||g_actor->OXRMP_ExistingLuaGameObject()!=pass.actor_lua||Level().Objects.net_Find(pass.id)!=pass.button||
       pass.button->spawn_time()!=pass.button_birth||pass.button->OXRMP_ExistingLuaGameObject()!=pass.button_lua||pass.button->getDestroy())return false;
    return true;
}
bool lift_pass_current(const LiftPass& pass){
    const auto proof=party_rollback::host_live_package_proof();return lift_scene_current(pass)&&proof&&proof->package.base==pass.base;
}
}
#endif
PhysicalGuard::PhysicalGuard(CGameObject& button,IGameObject* user)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!shared_native_host()||user!=g_actor||!psActorFlags.test(AF_IMPORTANT_SAVE))return;
        const auto* rule=lift_rule(button);if(!rule)return;
        denied_=true;if(active||lift_pass||!Console||party_rollback::recovery_required())return;
        const int status=lift_current(button,*rule);if(status<0){denied_=false;return;}if(status!=1){refused();return;}
        const auto before=party_rollback::host_live_package_proof();if(!before){refused();return;}
        const auto text=StringTable().translate(rule->translation);
        if(!text.c_str()||!std::strcmp(text.c_str(),rule->translation))return;
        std::string slot=std::string(Core.UserName)+" - "+text.c_str();if(!stock_save_request::valid_slot(slot))return;
        LiftPass pass{this,&button,g_actor,g_pGameLevel,button.OXRMP_ExistingLuaGameObject(),g_actor->OXRMP_ExistingLuaGameObject(),slot,before->package.base,
            0,private_route_native::scene_serial(&Level()),managed_scripted_emission::native_load_serial(),button.spawn_time(),g_actor->spawn_time(),Device.dwFrame,button.ID()};
        if(!pass.scene_serial||!pass.load||!pass.button_lua||!pass.actor_lua||!lift_pass_current(pass))return;
        // Same named stock console save as the verified actual authored
        // scenario_autosave, with the original translation and user name.
        Attempt save(slot,true);struct Reset{~Reset(){active=nullptr;}} reset;active=&save;
        Console->Execute(("save "+slot).c_str());
        const auto serial=save.verified_serial();active=nullptr;
        const auto after=party_rollback::host_live_package_proof();
        if(!serial||!after||after->package.campaign!=before->package.campaign||after->package.base.level!=before->package.base.level||
           !bootstrap::newer(after->package.base,before->package.base)){refused();return;}
        pass.base=after->package.base;pass.serial=serial;
        if(!lift_pass_current(pass)||lift_current(button,*rule)!=1){refused();return;}
        lift_pass=std::move(pass);tracked_=true;denied_=false;
    }catch(...){denied_=true;refused();}
#else
    (void)button;(void)user;
#endif
}
PhysicalGuard::~PhysicalGuard(){
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(lift_pass&&lift_pass->owner==this){lift_pass.reset();try{native::fence_dropin_base();}catch(...){}}
#endif
}
bool PhysicalGuard::finish()noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(!tracked_)return !denied_;
    try{
        // Original disable_ui is allowed to change UI/control after the
        // duplicate has acknowledged the actual verified writer. No new
        // arbitrary save or scene transition may occur in this callback.
        const bool ok=lift_pass&&lift_pass->owner==this&&!lift_pass->fault&&lift_pass->replayed&&lift_pass->feedback&&lift_scene_current(*lift_pass);
        if(lift_pass&&lift_pass->owner==this)lift_pass.reset();
        if(!ok){native::fence_dropin_base();refused();}return ok;
    }catch(...){if(lift_pass&&lift_pass->owner==this)lift_pass.reset();native::fence_dropin_base();return false;}
#else
    return !denied_;
#endif
}
bool physical_replay_active()noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return bool(lift_pass);
#else
    return false;
#endif
}
std::optional<std::uint64_t> consume_physical_replay(std::string_view slot)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{if(lift_pass&&!lift_pass->fault&&!lift_pass->replayed&&lift_pass->slot==slot&&lift_pass->serial&&lift_pass_current(*lift_pass)){
        lift_pass->replayed=true;return lift_pass->serial;}}catch(...){}
    if(lift_pass)lift_pass->fault=true;
#else
    (void)slot;
#endif
    return {};
}
void physical_replay_feedback(const char* slot,std::uint64_t serial,bool ok)noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{if(lift_pass&&!lift_pass->fault&&lift_pass->replayed&&!lift_pass->feedback&&slot&&lift_pass->slot==slot&&lift_pass->serial==serial&&ok&&lift_pass_current(*lift_pass)){
        lift_pass->feedback=true;return;}}catch(...){}
    if(lift_pass)lift_pass->fault=true;
#else
    (void)slot;(void)serial;(void)ok;
#endif
}

}
