// Included once after ground_loot_native.inc's stock host/custody helpers.
// No owned gameplay data, no synthetic inventory object and no network opcode.
#include "stock_plant_custody_native.hpp"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "PDA.h"
#include "private_route_hooks.hpp"
#include "managed_scripted_emission.hpp"
#include "script_game_object.h"
namespace oxrmp::stock_plant_custody {
namespace {
constexpr char section[]="jup_b206_plant";
constexpr char recipient[]="jup_b6_scientist_biochemist";
constexpr auto pda_class=xray::make_clsid("S_PDA   ");
bool equal(const char* x,const char* y){return x&&y&&!std::strcmp(x,y);}
bool config(){
    if(!pSettings||!pSettings->section_exist(section))return false;
    const auto text=[](const char* key,const char* value){
        return pSettings->line_exist(section,key)&&equal(pSettings->r_string(section,key),value);};
    return text("class","S_PDA")&&text("visual","dynamics\\equipments\\quest\\anomaly_plant.ogf")&&
        text("custom_data","models\\objects\\ignore_static.ltx")&&text("script_binding","bind_physic_object.init")&&
        pSettings->line_exist(section,"quest_item")&&pSettings->r_bool(section,"quest_item")&&
        pSettings->line_exist(section,"can_trade")&&!pSettings->r_bool(section,"can_trade")&&
        !pSettings->line_exist(section,"play_function");
}
bool collide_only(CInifile* cfg){
    return cfg&&cfg->sections().size()==1&&cfg->section_exist("collide")&&cfg->line_count("collide")==2&&
        cfg->line_exist("collide","ignore_static")&&cfg->line_exist("collide","ignore_small_objects");
}
// No script is invoked. Reborrow both native wrappers and read only their
// existing userdata, db.storage and class identity; a foreign binder,
// secret/story-tagged copy or active physics scheme is not a quest source.
bool Lua_objects(CPda& obj,const CSE_ALifeItemPDA& entity){
    namespace cs=ground_native::cop_supply;namespace box=ground_native::cop_box;
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
    auto* vm=GEnv.ScriptEngine->lua();auto* binder=obj.GetScriptBinderObject();
    if(!vm||lua_gethook(vm)||!binder||!binder->m_object||binder->m_object!=obj.OXRMP_ExistingLuaGameObject()||
       &binder->m_object->object()!=&obj)return false;
    struct Probe{CPda* obj;const CSE_ALifeItemPDA* entity;bool ok;};Probe p{&obj,&entity,false};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;lua_gc(vm,LUA_GCSTOP,0);
    const auto result=lua_cpcall(vm,[](lua_State* l)->int{
        auto* p=static_cast<Probe*>(lua_touserdata(l,1));if(!p||!lua_checkstack(l,64))return 0;
        const auto* cls=cs::klass(l,"se_item","se_pda");
        if(!cls||!luabind::get_back_reference(l,p->entity)||!cs::exact_instance(l,lua_gettop(l),cls,"se_pda")||!cs::no_secret(l,lua_gettop(l)))return 0;
        lua_settop(l,1);const auto* bcls=cs::klass(l,"bind_physic_object","generic_physics_binder");
        if(!bcls||!luabind::get_back_reference(l,p->obj->GetScriptBinderObject())||
           !cs::exact_instance(l,lua_gettop(l),bcls,"generic_physics_binder"))return 0;
        lua_getfenv(l,lua_gettop(l));const int fields=lua_gettop(l);
        if(!cs::raw_member(l,fields,"st")||!cs::plain(l,lua_gettop(l)))return 0;
        const int storage=lua_gettop(l);
        if(!cs::module(l,"db")||!cs::raw_member(l,lua_gettop(l),"storage")||!cs::plain(l,lua_gettop(l)))return 0;
        lua_pushinteger(l,p->obj->ID());lua_rawget(l,-2);
        if(!lua_rawequal(l,-1,storage)||!box::absent(l,storage,"active_section")||!box::absent(l,storage,"active_scheme"))return 0;
        p->ok=true;return 0;},&p);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);return !result&&p.ok;
}
}
struct State{
    const void *level{},*server{},*registry{},*actor{},*npc{},*item{},*actor_se{},*npc_se{},*item_se{};
    std::uint64_t scene{},load{},epoch{};u32 actor_spawn{},npc_spawn{},item_spawn{};u16 npc_id{},item_id{};
    bool issued{},sold{},bought{},fault{},delivered{};
};
namespace {
std::shared_ptr<State>& active(){static thread_local std::shared_ptr<State> current;return current;}
bool same_scene(const State& s){
    return g_pGameLevel&&s.level==g_pGameLevel&&s.server==Level().Server&&s.scene&&s.scene==private_route_native::scene_serial(&Level())&&
        s.epoch&&s.epoch==native::connection_epoch()&&s.load&&s.load==managed_scripted_emission::native_load_serial();
}
struct Live{CAI_Stalker* npc;CPda* pda;CSE_ALifeCreatureActor* actor_se;CSE_ALifeHumanStalker* npc_se;CSE_ALifeItemPDA* item_se;};
std::optional<Live> borrow(CActor& a,CGameObject& n,u16 id,const State* old=nullptr){
    if(old&&!same_scene(*old))return {};
    auto* actor_se=ground_native::host_ruck_anchor();
    if(!actor_se||&a!=g_actor||!psNET_direct_connect||!OnServer()||Device.Paused()||g_bRendering||Device.dwPrecacheFrame||
       !equal(Level().name().c_str(),"jupiter")||!n.ID()||n.ID()==UINT16_MAX||id==n.ID()||!id||id==UINT16_MAX||
       !equal(n.cNameSect().c_str(),recipient)||!n.Local()||!n.is_spawned()||!n.getReady()||n.getDestroy()||n.object_removed()||
       n.H_Parent()||Level().Objects.net_Find(n.ID())!=&n)return {};
    auto* npc=smart_cast<CAI_Stalker*>(&n);auto& server=*Level().Server;auto& sim=ai().alife();auto& registered=sim.objects();
    auto* npc_se=dynamic_cast<CSE_ALifeHumanStalker*>(server.ID_to_entity(n.ID()));
    auto* se=dynamic_cast<CSE_ALifeItemPDA*>(server.ID_to_entity(id));auto* obj=smart_cast<CPda*>(Level().Objects.net_Find(id));
    if(!npc||!npc->g_Alive()||!npc_se||npc_se!=registered.object(n.ID(),true)||!npc_se->g_Alive()||!npc_se->m_bOnline||
       !npc_se->m_bALifeControl||npc_se->m_alife_simulator!=&sim||npc_se->owner!=actor_se->owner||npc_se->ID!=n.ID()||
       !equal(npc_se->s_name.c_str(),recipient)||sim.graph().level().object(n.ID(),true)!=npc_se||
       !se||se!=registered.object(id,true)||!se->m_bALifeControl||!se->m_bOnline||se->m_alife_simulator!=&sim||se->ID!=id||
       se->owner!=actor_se->owner||se->m_tClassID!=pda_class||!equal(se->s_name.c_str(),section)||!se->children.empty()||
       se->m_story_id!=INVALID_STORY_ID||se->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||se->m_tSpawnID!=ALife::_SPAWN_ID(-1)||
       se->m_original_owner!=UINT16_MAX||!obj||typeid(*obj)!=typeid(CPda)||obj->ID()!=id||!obj->Local()||
       !obj->is_spawned()||!obj->getReady()||obj->getDestroy()||obj->object_removed()||obj->GetClassId()!=pda_class||
       !equal(obj->cNameSect().c_str(),section)||!obj->IsQuestItem()||obj->is_helper_item()||obj->GetDropManual()||
       obj->story_id()!=INVALID_STORY_ID||obj->GetOriginalOwnerID()!=se->m_original_owner||!obj->IsOff()||
       obj->CanPlayScriptFunction()||!collide_only(obj->spawn_ini())||(se->m_ini_file&&!collide_only(se->m_ini_file))||
       se->m_ini_string.size()!=46||!se->m_ini_string.c_str())return {};
    std::uint64_t ini=UINT64_C(14695981039346656037);
    for(size_t i=0;i<46;++i){ini^=static_cast<unsigned char>(se->m_ini_string.c_str()[i]);ini*=UINT64_C(1099511628211);}
    if(ini!=UINT64_C(0x0fbbd4523792db2f))return {};
    if(old&&(old->actor!=static_cast<CGameObject*>(&a)||old->npc!=&n||old->item!=static_cast<CGameObject*>(obj)||old->actor_se!=actor_se||old->npc_se!=npc_se||old->item_se!=se||
       old->registry!=&registered||old->npc_id!=n.ID()||old->actor_spawn!=a.spawn_time()||old->npc_spawn!=n.spawn_time()||
       old->item_spawn!=obj->spawn_time()))return {};
    return Live{npc,obj,actor_se,npc_se,se};
}
bool custody(const Live& x,CActor& a,bool taken){
    auto& host_inv=a.inventory();auto& ni=x.npc->inventory();auto* item=static_cast<CInventoryItem*>(x.pda);
    auto& source=taken?ni:host_inv;auto& other=taken?host_inv:ni;const auto parent=taken?x.npc->ID():a.ID();
    if(!x.pda->H_Parent()||x.pda->H_Parent()->ID()!=parent||x.pda->H_Parent()!=(taken?static_cast<CGameObject*>(x.npc):static_cast<CGameObject*>(&a))||
       item->m_pInventory!=&source||x.item_se->ID_Parent!=parent||!x.item_se->attached()||!x.pda->IsOff())return false;
    // The original actor:object(section) walks m_all by section. Refuse an
    // ambiguous match, stale item slot, second PDA instance or unrelated debit.
    bool selected=false;
    for(const auto& current:{&source,&other}){
        unsigned hits=0;
        for(auto* candidate:current->m_all){
            if(!candidate)return false;const auto& obj=candidate->object();
            if(equal(obj.cNameSect().c_str(),section)||obj.ID()==x.pda->ID()){
                if(candidate!=item||current!=&source||++hits!=1)return false;selected=true;
            }
        }
        if(current==&source&&hits!=1)return false;
    }
    if(!selected||source.GetItemFromInventory(section)!=item)return false;
    if(std::count(source.m_belt.begin(),source.m_belt.end(),item)||std::count(other.m_ruck.begin(),other.m_ruck.end(),item)||
       std::count(other.m_belt.begin(),other.m_belt.end(),item))return false;
    const auto place=item->CurrPlace();const bool slotted=place==eItemPlaceSlot;
    if((!slotted&&place!=eItemPlaceRuck)||std::count(source.m_ruck.begin(),source.m_ruck.end(),item)!=(slotted?0:1))return false;
    for(auto* current:{&source,&other}){
        if(current->LastSlot()>128)return false;
        for(u16 slot=current->FirstSlot();slot<=current->LastSlot();++slot)
            if((current->ItemFromSlot(slot)==item)!=(current==&source&&slotted&&slot==item->CurrSlot()))return false;
    }
    auto& registered=ai().alife().objects();
    if(registered.objects().size()>UINT16_MAX)return false;
    unsigned parents=0;
    for(const auto& row:registered.objects()){
        auto* e=row.second;if(!e||e->ID!=row.first)return false;
        if(equal(e->s_name.c_str(),section)&&e!=x.item_se)return false;
        if(equal(e->s_name.c_str(),recipient)&&e!=x.npc_se)return false;
        auto count=std::count(e->children.begin(),e->children.end(),x.pda->ID());
        if(count){if(count!=1||e->ID!=parent||++parents!=1)return false;}
    }
    return parents==1;
}
bool source_ready(const Live& x,CActor& a){
    auto& npc_inventory=x.npc->inventory();
    return custody(x,a,false)&&config()&&Lua_objects(*x.pda,*x.item_se)&&ground_native::cop_box::no_story_or_treasure(x.pda->ID())&&
        a.OXRMP_EmptyItemDropCallback()&&!a.IsTrading()&&!x.npc->IsTalking()&&!x.npc->IsTrading()&&
        x.npc->OXRMP_NoBoundCallback(GameObject::eOnItemTake)&&x.npc->OXRMP_NoBoundCallback(GameObject::eItemToRuck)&&
        x.npc->OXRMP_NoBoundCallback(GameObject::eItemToSlot)&&x.npc->OXRMP_NoBoundCallback(GameObject::eItemToBelt)&&
        std::isfinite(npc_inventory.TotalWeight())&&std::isfinite(x.pda->Weight())&&std::isfinite(x.npc->MaxCarryWeight())&&
        npc_inventory.CanTakeItem(x.pda)&&a.OXRMP_ExistingLuaGameObject()&&x.npc->OXRMP_ExistingLuaGameObject()&&x.pda->OXRMP_ExistingLuaGameObject();
}
bool destination_ready(const Live& x,CActor& a){return custody(x,a,true)&&config()&&Lua_objects(*x.pda,*x.item_se);}
}
std::optional<Ticket> inspect(CActor& a,CGameObject& n)noexcept{
    try{
        if(checkpoint_blocked()||!ground_native::host_ruck_anchor()||&a!=g_actor||!config())return {};
        u16 id=UINT16_MAX;
        for(auto* it:a.inventory().m_all){
            if(!it)return {};
            if(equal(it->object().cNameSect().c_str(),section)){if(id!=UINT16_MAX)return {};id=it->object().ID();}
        }
        auto x=borrow(a,n,id);if(!x||!source_ready(*x,a))return {};
        auto s=std::make_shared<State>();s->level=g_pGameLevel;s->server=Level().Server;s->registry=&ai().alife().objects();
        s->scene=private_route_native::scene_serial(&Level());s->load=managed_scripted_emission::native_load_serial();s->epoch=native::connection_epoch();
        s->actor=static_cast<CGameObject*>(&a);s->npc=&n;s->item=static_cast<CGameObject*>(x->pda);s->actor_se=x->actor_se;s->npc_se=x->npc_se;s->item_se=x->item_se;
        s->actor_spawn=a.spawn_time();s->npc_spawn=n.spawn_time();s->item_spawn=x->pda->spawn_time();s->npc_id=n.ID();s->item_id=id;
        if(!same_scene(*s))return {};return Ticket{std::move(s)};
    }catch(...){return {};}
}
bool begin(Ticket& t,CActor& a,CGameObject& n)noexcept{
    if(!t.state||t.state->issued||checkpoint_blocked())return false;
    try{
        auto x=borrow(a,n,t.state->item_id,t.state.get());if(!x||!source_ready(*x,a))return false;
        // These wrappers already exist and the original source no longer
        // does a second section lookup. Set the latch before stock sends.
        auto* from=a.lua_game_object();auto* item=x->pda->lua_game_object();auto* npc=n.lua_game_object();
        active()=t.state;t.state->issued=true;from->TransferItem(item,npc);return true;
    }catch(...){if(t.state->issued){t.state->fault=true;return true;}return false;}
}
void sold(CGameObject& owner,CGameObject& item)noexcept{
    auto& p=active();if(!p||p->delivered||p->item!=&item)return;
    if(!same_scene(*p)||!p->issued||p->sold||p->bought||p->actor!=&owner||item.ID()!=p->item_id||item.H_Parent())p->fault=true;
    else p->sold=true;
}
void bought(CGameObject& owner,CGameObject& item)noexcept{
    auto& p=active();if(!p||p->delivered||p->item!=&item)return;
    if(!same_scene(*p)||!p->issued||!p->sold||p->bought||p->npc!=&owner||item.ID()!=p->item_id||item.H_Parent()!=&owner)p->fault=true;
    else p->bought=true;
}
void destroying(CGameObject& o)noexcept{
    auto& p=active();if(p&&!p->delivered&&(p->actor==&o||p->npc==&o||p->item==&o))p->fault=true;
}
Result observe(const Ticket& t,CActor& a,CGameObject& n)noexcept{
    const auto& receipt=t.state;
    if(!receipt||!receipt->issued||active()!=receipt||receipt->fault||!same_scene(*receipt))return Result::fault;
    try{
        if(!receipt->sold||!receipt->bought)return Result::pending;
        const auto x=borrow(a,n,receipt->item_id,receipt.get());
        if(!x||!destination_ready(*x,a)){receipt->fault=true;return Result::fault;}
        receipt->delivered=true;return Result::delivered;
    }catch(...){receipt->fault=true;return Result::fault;}
}
bool checkpoint_blocked()noexcept{
    auto& p=active();if(!p)return false;
    // Same-load reconnect, disappearing level and a caller dropping its
    // ticket must never clear a half-paid trade. A new stock load may.
    const auto load=managed_scripted_emission::native_load_serial();
    if(load&&load>p->load){p.reset();return false;}
    return p->issued&&(!p->delivered||p->fault);
}
}
#else
namespace oxrmp::stock_plant_custody {
std::optional<Ticket> inspect(CActor&,CGameObject&)noexcept{return {};}
bool begin(Ticket&,CActor&,CGameObject&)noexcept{return false;}
Result observe(const Ticket&,CActor&,CGameObject&)noexcept{return Result::fault;}
void sold(CGameObject&,CGameObject&)noexcept{}
void bought(CGameObject&,CGameObject&)noexcept{}
void destroying(CGameObject&)noexcept{}
bool checkpoint_blocked()noexcept{return false;}
}
#endif
