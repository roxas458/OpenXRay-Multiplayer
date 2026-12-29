#pragma once
#include "stock_shared_turnin_rules.hpp"
#include "stock_task_party_script.hpp"
#include "stock_quest_witness.hpp"
#include "stock_story_zone_native.hpp"
#include "stock_quest_pickup_native.hpp"
#include "private_route_hooks.hpp"
#include "managed_scripted_emission.hpp"
#include "PDA.h"
#include "PhraseDialog.h"
#include "PhraseScript.h"
#include <iterator> // std::size on the exact native leaf array
namespace oxrmp::stock_shared_turnin {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
// Exact original source identities. The active second definition of the
// original relocation helper (lines 518-559) is independently verified.
inline constexpr original_surge_task::cop::Pin quest_items{29903,{{0xdb,0x17,0x47,0x33,0xe7,0x28,0x24,0xc3,0x13,0x56,0xa0,0x2f,0xc1,0xb7,0xab,0x36,0xac,0xd0,0x4d,0x48}},UINT64_C(0xbce1fd27ec8fca7d)};
inline constexpr original_surge_task::cop::Pin items{19529,{{0xce,0x27,0x13,0xf0,0xbe,0xa1,0x44,0xc0,0xa0,0xc8,0xc9,0x8d,0xd1,0x0c,0x9f,0xf8,0x40,0xa2,0xfd,0x9a}},UINT64_C(0x9528362da0fd8854)};
inline constexpr original_surge_task::cop::Pin news{9814,{{0xb0,0xc6,0xac,0x22,0xa5,0xc3,0x41,0x96,0x49,0x7e,0xc2,0x9b,0x7b,0x69,0x38,0x65,0x8e,0x03,0xda,0x38}},UINT64_C(0xb7b9a9f145471a35)};
inline constexpr auto cls=xray::make_clsid("S_PDA   ");
struct Unit{
    const Rule* rule{};const char* section{};const void *scene{},*server{},*registry{},*story{},*npc{},*item{},*actor_se{},*npc_se{},*item_se{};
    const SPhraseDialogData* graph{};std::uint64_t load{},epoch{},serial{};u16 npc_id{},item_id{};u32 npc_spawn{},item_spawn{};float condition{};
};
inline bool text(const char* x,const char* y){return x&&y&&!std::strcmp(x,y);}
// Compare the complete bounded LuaJIT prototype tree, including the
// stock relocation's one nested closure. Drop only chunk/debug metadata;
// all opcodes, constants, child prototypes and upvalue descriptors remain.
namespace original=ground_native::cop_supply;
inline std::optional<original::Bytes> prototype(lua_State* vm,int at){
    if(!lua_isfunction(vm,at)||lua_iscfunction(vm,at))return {};
    original::Bytes raw,out;lua_pushvalue(vm,at);const auto rc=lua_dump(vm,original::write_dump,&raw);lua_pop(vm,1);
    if(rc||raw.n<9||raw.data[0]!=0x1b||raw.data[1]!='L'||raw.data[2]!='J'||raw.data[3]!=2)return {};
    std::size_t p=4;std::uint32_t flags{},length{};
    if(!original::number(raw,p,flags,raw.n)||(flags&~11u))return {};
    if(!(flags&2u)){if(!original::number(raw,p,length,raw.n)||length>raw.n-p)return {};p+=length;}
    const auto effective=static_cast<unsigned char>(flags&~2u);if(!out.append(&effective,1))return {};
    unsigned count=0;
    for(;;){
        if(!original::number(raw,p,length,raw.n))return {};
        if(!length)return p==raw.n&&count?std::optional<original::Bytes>(out):std::nullopt;
        if(++count>2||length<7||length>=raw.n-p)return {};
        const auto start=p,end=p+length;
        if(raw.data[p]&~3u)return {};p+=4;
        std::uint32_t gc{},num{},bc{};
        if(!original::number(raw,p,gc,end)||!original::number(raw,p,num,end)||!original::number(raw,p,bc,end)||!bc||bc>512||gc>128||num>128)return {};
        const auto prefix=p;std::uint32_t debug{},first{},lines{};
        if(!(flags&2u)&&(!original::number(raw,p,debug,end)||(debug&&(!original::number(raw,p,first,end)||!original::number(raw,p,lines,end)))))return {};
        if(debug>end-p||std::size_t(bc)*4>end-p-debug)return {};
        const auto size=static_cast<std::uint32_t>(prefix-start+end-debug-p);
        if(!out.append(&size,sizeof(size))||!out.append(raw.data.data()+start,prefix-start)||!out.append(raw.data.data()+p,end-debug-p))return {};
        p=end;
    }
}
struct Slice{const char* module;const char* function;unsigned file,begin,end,first,last;};
inline bool same_prototype(const Slice& r){
    namespace installed=stock_alife_condition::detail;
    const original::Pin news_source{"news_manager.script",news.size,news.stamp,news.sha};
    const auto& pin=r.file==4?news_source:installed::inputs[r.file];
    if(!managed_shelter_native::cop_cover_callback(r.module,r.function,pin.name,int(r.first),int(r.last)))return false;
    string_path file{};if(!FS.update_path(file,"$game_scripts$",pin.name,false))return false;
    struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
    if(!in.p||in.p->length()!=pin.length||r.end>pin.length||r.begin>=r.end||r.end-r.begin>2048)return false;
    const auto* bytes=static_cast<const u8*>(in.p->pointer());if(!bytes)return false;
    // The full mounted resource was already pinned, and each selected body
    // is independently bounded. Recheck the digest on this exact handle.
    if(crypto::xr_sha1::calculate(bytes,static_cast<u32>(pin.length))!=pin.sha)return false;
    std::string source(reinterpret_cast<const char*>(bytes+r.begin),r.end-r.begin);
    const auto args=source.find('(');if(args==std::string::npos||source.compare(0,9,"function ")!=0)return false;
    source="return function"+source.substr(args);
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm||luaL_loadbuffer(scratch.vm,source.data(),source.size(),"=oxrmp_shared_turnin")||lua_pcall(scratch.vm,0,1,0))return false;
    const auto expected=prototype(scratch.vm,1);if(!expected)return false;
    auto* vm=GEnv.ScriptEngine->lua();struct Probe{const Slice* r;const original::Bytes* expected;bool ok{};};Probe value{&r,&*expected};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;lua_gc(vm,LUA_GCSTOP,0);
    const auto rc=lua_cpcall(vm,[](lua_State* l)->int{
        auto* p=static_cast<Probe*>(lua_touserdata(l,1));if(!p||!lua_checkstack(l,48)||!original::module(l,p->r->module)||
            !original::raw_member(l,lua_gettop(l),p->r->function))return 0;
        const auto actual=prototype(l,lua_gettop(l));p->ok=actual&&*actual==*p->expected;return 0;
    },&value);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);return !rc&&value.ok;
}
// Stock callback source pins plus its actual loaded native function
// origins. No callback from an unverified script will be invoked.
inline bool sources(const Rule& r){
    using original_surge_task::cop_resource;using managed_shelter_native::cop_cover_callback;
    const bool zaton=text(r.level,"zaton");const char* module=zaton?"dialogs_zaton":"dialogs_jupiter";const char* path=zaton?"dialogs_zaton.script":"dialogs_jupiter.script";
    const auto& input=stock_alife_condition::detail::inputs[zaton?2:1];
    const auto make=original_surge_task::cop::Pin{input.length,input.sha,input.stamp};
    if(!cop_resource("$game_scripts$",path,make)||!cop_resource("$game_config$","misc\\quest_items.ltx",quest_items)||
       !cop_resource("$game_config$","misc\\items.ltx",items)||!cop_resource("$game_scripts$","news_manager.script",news))return false;
    for(const auto& dep:stock_task_party::dependencies)if(!cop_resource(dep.alias,dep.path,dep.pin))return false;
    if(r.blackbox()){
        // Preserve the actual stock three-hour game-time state machine
        // and the technician's later original records conversation.
        const original_surge_task::cop::Pin logic{2230,{{0x23,0xc2,0x39,0x96,0xb0,0x8b,0x4a,0xba,0x7b,0xb6,0xb0,0x9d,0x48,0x60,0x95,0xe5,0xc7,0x07,0x8c,0x09}},UINT64_C(0x6ef1f1af289271bd)};
        const original_surge_task::cop::Pin technician{2840,{{0x38,0xf6,0xeb,0xfd,0x57,0x0e,0xee,0x55,0x05,0xb6,0x00,0x3c,0x86,0x62,0x9d,0xfd,0x4d,0xd0,0x00,0xc8}},UINT64_C(0xae8d1d50df7358cb)};
        if(!cop_resource("$game_config$","scripts\\jupiter\\jup_b9_logic.ltx",logic)||
           !cop_resource("$game_config$","scripts\\jupiter\\jup_b217_stalker_tech.ltx",technician))return false;
    }
    if(r.split_flags()){
        // Preserve the actual two-hour research and subsequent stock
        // repair availability. The first flag has no consumer other
        // than this exact mounted dialogue's duplicate-prevention guard.
        const original_surge_task::cop::Pin cardan_logic{906,{{0xc9,0x0a,0x12,0x9a,0x22,0x6a,0x02,0xf0,0xb0,0x8e,0xc7,0x51,0xb8,0xd3,0x7b,0x13,0xf7,0xcd,0x76,0xab}},UINT64_C(0x3adab6d3d6d7a99b)};
        if(!cop_resource("$game_config$","scripts\\zaton\\zat_b3_quests.ltx",cardan_logic)||
           !same_prototype({"dialogs_zaton","if_actor_has_zat_a23_gauss_rifle_docs",2,44465,44614,r.condition_first,r.condition_last})||
           !same_prototype({"dialogs_zaton","give_zat_a23_gauss_rifle_docs",2,44103,44282,r.action_first,r.action_last}))return false;
    }
    const Slice leafs[]{
        {module,zaton?"zat_b22_actor_has_proof":r.bundle()?"jupiter_a9_actor_has_all_mail_items":r.blackbox()?"if_actor_has_jup_b9_blackbox":"actor_has_plant",
         zaton?2u:1u,zaton?55704u:r.bundle()?587u:r.blackbox()?34393u:10163u,zaton?55858u:r.bundle()?831u:r.blackbox()?34519u:10275u,r.condition_first,r.condition_last},
        {module,zaton?"zat_b22_transfer_proof":r.bundle()?"actor_relocate_conservation_info":r.blackbox()?"give_jup_b9_blackbox":"actor_relocate_plant",
         zaton?2u:1u,zaton?55860u:r.bundle()?6932u:r.blackbox()?33746u:10277u,zaton?56024u:r.bundle()?7113u:r.blackbox()?33908u:10436u,r.action_first,r.action_last},
        {"dialogs","who_is_actor",0,15342,15508,509,515},
        {"dialogs","who_is_npc",0,17173,17337,570,576},
        {"dialogs","relocate_item_section_from_actor",0,15598,16896,518,559},
        {"news_manager","get_inv_name",4,7446,7534,233,235},
        {"news_manager","relocate_item",4,7536,8884,237,272}
    };
    // Cardan has its own two leafs above; all the unchanged common stock
    // relocation and notification dependencies still have to match.
    for(std::size_t n=r.split_flags()?2u:0u;n<std::size(leafs);++n)if(!same_prototype(leafs[n]))return false;
    if(r.bundle()&&(!same_prototype({"dialogs_jupiter","actor_relocate_power_info",1,7396,7563,170,172})||
       !same_prototype({"dialogs_jupiter","actor_relocate_way_info",1,7838,8001,183,185})))return false;
    return !zaton||same_prototype({"dialogs","actor_has_item",0,16898,17009,561,563});
}
inline bool actor_binding(CActor& a){
    namespace original=ground_native::cop_supply;
    namespace binding=stock_actor_wallet_condition::binding;
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
    auto* vm=GEnv.ScriptEngine->lua();auto* actor=a.OXRMP_ExistingLuaGameObject();
    if(!vm||!actor||lua_gethook(vm))return false;
    struct Probe{const CScriptGameObject* actor;bool ok{};};Probe p{actor};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;lua_gc(vm,LUA_GCSTOP,0);
    const auto rc=lua_cpcall(vm,[](lua_State* l)->int{
        auto* p=static_cast<Probe*>(lua_touserdata(l,1));if(!p||!lua_checkstack(l,96)||!original::module(l,"db")||
            !original::raw_member(l,lua_gettop(l),"actor"))return 0;
        p->ok=binding::exact_object(l,lua_gettop(l),p->actor);return 0;
    },&p);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);return !rc&&p.ok;
}
inline bool current(const Unit& t){
    return t.rule&&g_pGameLevel&&g_actor&&Level().Server&&g_ai_space&&ai().get_alife()&&t.scene==g_pGameLevel&&t.server==Level().Server&&
        t.story==static_cast<CGameObject*>(g_actor)&&t.registry==&ai().alife().objects()&&t.epoch&&t.epoch==native::connection_epoch()&&
        t.load&&t.load==managed_scripted_emission::native_load_serial()&&t.serial&&t.serial==private_route_native::scene_serial(&Level())&&
        text(Level().name().c_str(),t.rule->level);
}
struct Live{CActor* actor{};CAI_Stalker* npc{};CPda* item{};CSE_ALifeCreatureActor* actor_se{};CSE_ALifeHumanStalker* npc_se{};CSE_ALifeItemPDA* item_se{};};
inline std::optional<Live> borrow(const Unit& t){
    if(!current(t)||!g_actor->g_Alive()||g_actor->getDestroy())return {};
    auto* actor_se=ground_native::host_ruck_anchor();auto* npc=dynamic_cast<CAI_Stalker*>(Level().Objects.net_Find(t.npc_id));auto* item=smart_cast<CPda*>(Level().Objects.net_Find(t.item_id));
    auto* npc_se=dynamic_cast<CSE_ALifeHumanStalker*>(Level().Server->ID_to_entity(t.npc_id));auto* item_se=dynamic_cast<CSE_ALifeItemPDA*>(Level().Server->ID_to_entity(t.item_id));
    if(!actor_se||actor_se!=t.actor_se||!npc||static_cast<CGameObject*>(npc)!=t.npc||npc->spawn_time()!=t.npc_spawn||!npc->g_Alive()||!npc->Local()||!npc->getReady()||!npc->is_spawned()||npc->getDestroy()||npc->object_removed()||
       !item||static_cast<CGameObject*>(item)!=t.item||typeid(*item)!=typeid(CPda)||item->spawn_time()!=t.item_spawn||item->getDestroy()||item->object_removed()||!item->getReady()||!item->is_spawned()||!item->Local()||
       !item->IsQuestItem()||item->CanTrade()||item->is_helper_item()||item->GetDropManual()||item->GetClassId()!=cls||item->GetCondition()!=t.condition||!text(item->cNameSect().c_str(),t.section)||!item->IsOff()||item->CanPlayScriptFunction()||
       !npc_se||npc_se!=t.npc_se||npc_se->ID!=t.npc_id||npc_se->owner!=actor_se->owner||!npc_se->g_Alive()||!npc_se->m_bOnline||!npc_se->m_bALifeControl||!text(npc_se->s_name.c_str(),t.rule->profile)||
       !item_se||item_se!=t.item_se||item_se->ID!=t.item_id||item_se->owner!=actor_se->owner||item_se->m_tClassID!=cls||!item_se->m_bOnline||!item_se->m_bALifeControl||
       !text(item_se->s_name.c_str(),t.section)||item_se->m_story_id!=item->story_id()||
       item_se->m_original_owner!=item->GetOriginalOwnerID()||!item_se->children.empty()||npc_se->m_alife_simulator!=&ai().alife()||item_se->m_alife_simulator!=&ai().alife()||
       ai().alife().objects().object(t.npc_id,true)!=npc_se||ai().alife().objects().object(t.item_id,true)!=item_se||
       ai().alife().graph().level().object(t.npc_id,true)!=npc_se||!text(npc->cNameSect().c_str(),t.rule->profile))return {};
    const auto& owner=static_cast<const CInventoryOwner&>(*npc);const auto profile=owner.CharacterInfo().OXRMP_SpecificCharacterId();const auto faction=owner.CharacterInfo().Community().id();
    if(!text(profile.c_str(),t.rule->profile)||!text(faction.c_str(),t.rule->faction))return {};
    if(t.rule->needs_story_registration()){
        namespace trace=stock_story_life_condition::contact_trace;
        if(!GEnv.ScriptEngine||!pSettings||!pSettings->line_exist(t.section,"story_id")||
           !text(pSettings->r_string(t.section,"story_id"),t.section)||
           trace::observe_registered_pair(GEnv.ScriptEngine->lua(),t.section,t.item_id,true)!=trace::Pair::matched)return {};
    }
    return Live{g_actor,npc,item,actor_se,npc_se,item_se};
}
inline bool parent(const Live& x,bool delivered){
    auto& from=x.actor->inventory();auto& to=x.npc->inventory();auto* item=static_cast<CInventoryItem*>(x.item);
    const auto parent=delivered?x.npc->ID():x.actor->ID();auto& owns=delivered?to:from;auto& other=delivered?from:to;
    if(x.item->H_Parent()!=(delivered?static_cast<CGameObject*>(x.npc):static_cast<CGameObject*>(x.actor))||item->m_pInventory!=&owns||
       x.item_se->ID_Parent!=parent||!x.item_se->attached()||std::count(owns.m_all.begin(),owns.m_all.end(),item)!=1||
       item->CurrPlace()!=eItemPlaceRuck||std::count(owns.m_ruck.begin(),owns.m_ruck.end(),item)!=1||
       std::any_of(other.m_all.begin(),other.m_all.end(),[&](const auto* i){return !i||i->object().ID()==x.item->ID();})||owns.GetItemFromInventory(x.item->cNameSect().c_str())!=item||other.GetItemFromInventory(x.item->cNameSect().c_str())||
       !ground_native::exact_stock_ruck_places(from)||!ground_native::exact_stock_ruck_places(to))return false;
    unsigned copies=0,parents=0;const auto& rows=ai().alife().objects().objects();if(rows.size()>UINT16_MAX)return false;
    const auto* expected=delivered?static_cast<const CSE_Abstract*>(x.npc_se):static_cast<const CSE_Abstract*>(x.actor_se);
    for(const auto& [id,e]:rows){
        if(!e||e->ID!=id)return false;
        if(text(e->s_name.c_str(),x.item->cNameSect().c_str())&&(e!=x.item_se||++copies!=1))return false;
        const auto count=std::count(e->children.begin(),e->children.end(),x.item->ID());if(count&&(count!=1||e!=expected||++parents!=1))return false;
    }
    return copies==1&&parents==1;
}
inline std::optional<Unit> inspect_one(const Rule& r,const char* section,CActor& actor,CAI_Stalker& npc,CSE_ALifeCreatureActor& actor_se){
    auto* item=dynamic_cast<CPda*>(actor.inventory().GetItemFromInventory(section));if(!item)return {};
    auto* item_se=dynamic_cast<CSE_ALifeItemPDA*>(Level().Server->ID_to_entity(item->ID()));auto* npc_se=dynamic_cast<CSE_ALifeHumanStalker*>(Level().Server->ID_to_entity(npc.ID()));
    if(!item_se||!npc_se||!pSettings||!pSettings->section_exist(section)||!pSettings->line_exist(section,"quest_item")||!pSettings->r_bool(section,"quest_item")||
       !pSettings->line_exist(section,"can_trade")||pSettings->r_bool(section,"can_trade")||!pSettings->line_exist(section,"script_binding")||!text(pSettings->r_string(section,"script_binding"),"bind_physic_object.init")||
       !stock_quest_pickup::passive_ini(item->spawn_ini())||!stock_quest_pickup::passive_ini(item_se->m_ini_file)||!stock_quest_pickup::original_passive_pda(*item,*item_se))return {};
    Unit unit{&r,section,g_pGameLevel,Level().Server,&ai().alife().objects(),static_cast<CGameObject*>(&actor),static_cast<CGameObject*>(&npc),static_cast<CGameObject*>(item),&actor_se,npc_se,item_se,
        CPhraseDialog::OXRMP_ExistingShared(r.topic),managed_scripted_emission::native_load_serial(),native::connection_epoch(),private_route_native::scene_serial(&Level()),npc.ID(),item->ID(),npc.spawn_time(),item->spawn_time(),item->GetCondition()};
    const auto x=borrow(unit);
    if(!unit.graph||!x||!parent(*x,false)||!std::isfinite(item->Weight())||!npc.inventory().CanTakeItem(item)||!item->OXRMP_ExistingLuaGameObject())return {};
    return unit;
}
struct Ticket{
    const Rule* rule{};const SPhraseDialogData* graph{};std::vector<Unit> units;bool entered{};
};
inline std::optional<Ticket> inspect(const Rule& r,CActor& actor,CGameObject& target){
    if(!g_pGameLevel||&actor!=g_actor||!g_ai_space||!ai().get_alife()||!native::is_host()||!native::shared_campaign()||!Level().Server||!psNET_direct_connect||!OnServer()||
       Device.Paused()||g_bRendering||Device.dwPrecacheFrame||actor.IsTalking()||actor.IsTrading()||!text(Level().name().c_str(),r.level)||!sources(r)||!actor_binding(actor))return {};
    auto* npc=dynamic_cast<CAI_Stalker*>(&target);auto* actor_se=ground_native::host_ruck_anchor();
    if(!npc||typeid(*npc)!=typeid(CAI_Stalker)||!actor_se||npc->IsTalking()||npc->IsTrading()||!actor.OXRMP_EmptyItemDropCallback()||
       !npc->OXRMP_NoBoundCallback(GameObject::eOnItemTake)||!npc->OXRMP_NoBoundCallback(GameObject::eItemToRuck)||
       !npc->OXRMP_NoBoundCallback(GameObject::eItemToSlot)||!npc->OXRMP_NoBoundCallback(GameObject::eItemToBelt)||
       !actor.OXRMP_ExistingLuaGameObject()||!npc->OXRMP_ExistingLuaGameObject())return {};
    const auto* task=stock_quest_pickup::exact_active_root(r.task);if(!task)return {};
    Ticket out{&r,CPhraseDialog::OXRMP_ExistingShared(r.topic),{},false};
    if(!out.graph)return {};
    float weight=npc->inventory().TotalWeight();
    const auto limit=npc->MaxCarryWeight();
    if(!std::isfinite(weight)||!std::isfinite(limit))return {};
    std::set<u16> ids;
    for(const auto* section:{r.item,r.extra_items[0],r.extra_items[1]}){
        if(!section)continue;
        const auto picked=inspect_one(r,section,actor,*npc,*actor_se);
        if(!picked||!ids.insert(picked->item_id).second||picked->graph!=out.graph)return {};
        const auto x=borrow(*picked);if(!x)return {};
        weight+=x->item->Weight();if(!std::isfinite(weight)||weight>limit)return {};
        out.units.push_back(*picked);
    }
    return out.units.size()==r.item_count()?std::optional<Ticket>(std::move(out)):std::nullopt;
}
// Invoke the actual original root helper once. Its complete ordered three
// actions for the main-story bundle transfer distinct (canonical) objects.
inline bool begin(Ticket& t,const CDialogScriptHelper& root,const std::string& terminal){
    if(!t.rule||!t.rule->accepts_terminal(terminal)||t.units.size()!=t.rule->item_count()||t.entered||!sources(*t.rule)||CPhraseDialog::OXRMP_ExistingShared(t.rule->topic)!=t.graph)return false;
    const auto* v=t.graph->m_PhraseGraph.vertex(t.rule->blackbox()?terminal.c_str():"0");if(!v||!v->data()||v->data()->GetScriptHelper()!=&root)return false;
    CActor* actor=nullptr;CAI_Stalker* npc=nullptr;
    for(const auto& unit:t.units){
        const auto x=borrow(unit);if(!x||!parent(*x,false)||(actor&&actor!=x->actor)||(npc&&npc!=x->npc))return false;
        actor=x->actor;npc=x->npc;
    }
    if(!actor||!npc||!actor_binding(*actor))return false;
    if(t.rule->blackbox()){
        // Actual original NPC terminal helper normally writes its gives
        // before dispatching its Lua action. Copy ONLY its independently
        // reviewed single stock action into a temporary native helper so
        // physical transfer is proved first, then seal the real authored
        // decrypting flag once through Gate. Never write it at this stage.
        if(root.Actions().size()!=1||!text(root.Actions().front().c_str(),t.rule->action)||
           root.OXRMP_GiveInfos().size()!=1||!text(root.OXRMP_GiveInfos().front().c_str(),t.rule->gives[0])||
           !root.OXRMP_DisableInfos().empty())return false;
        CDialogScriptHelper physical;physical.AddAction(root.Actions().front().c_str());
        t.entered=true;physical.Action(npc,actor,t.rule->topic,terminal.c_str());return true;
    }
    if(t.rule->split_flags()){
        // Stock writes the first member flag (its own one-use topic latch)
        // before the asynchronous engine transfer. It is not safe to
        // leave that flag behind if ownership fails. Verify the exact real
        // helper and run only its original action; once NPC possession is
        // proved, the Gate commits both real authored flags in their order.
        if(root.Actions().size()!=1||!text(root.Actions().front().c_str(),t.rule->action)||
           root.OXRMP_GiveInfos().size()!=1||!text(root.OXRMP_GiveInfos().front().c_str(),t.rule->gives[0])||
           !root.OXRMP_DisableInfos().empty())return false;
        CDialogScriptHelper physical;physical.AddAction(root.Actions().front().c_str());
        t.entered=true;physical.Action(actor,npc,t.rule->topic,"0");return true;
    }
    t.entered=true;root.Action(actor,npc,t.rule->topic,"0");return true;
}
enum class Result{pending,delivered,fault};
inline Result observe(const Ticket& t){
    if(!t.rule||!t.entered||t.units.size()!=t.rule->item_count())return Result::fault;
    bool complete=true;
    for(const auto& unit:t.units){
        const auto x=borrow(unit);if(!x)return Result::fault;
        const auto parent_id=x->item_se->ID_Parent;if(parent_id!=x->actor->ID()&&parent_id!=UINT16_MAX&&parent_id!=x->npc->ID())return Result::fault;
        if(parent_id!=x->npc->ID()||x->item->H_Parent()!=x->npc){complete=false;continue;}
        if(!parent(*x,true))return Result::fault;
    }
    return complete?Result::delivered:Result::pending;
}
#endif
}
