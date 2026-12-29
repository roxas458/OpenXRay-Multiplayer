// Included once from Level.cpp's adapter. Own-thread transport/stock ALife only.
#include "checkpoint_hooks.hpp"
#include "arrival_writer_hooks.hpp"
#include "stock_quest_witness.hpp"
#include "alife_registry_container.h"
#include "GameTask.h"
#include "GametaskManager.h"
#include "xrServerEntities/clsid_game.h"
#include "stock_story_actor_identity.hpp"
#include "original_surge_task_adapter_native.hpp"
#include "checkpoint_options.hpp"
#include "checkpoint_transport.hpp"
#include "oxrmp/checkpoint_state.hpp"
#include "oxrmp/cop_campaign_maps.hpp"
#include "alife_simulator.h"
#include "xrAICore/Navigation/game_graph.h"
#include "xrNetServer/NET_Messages.h"
#include <random>
#include "party_rollback_runtime.inc"
#include "private_route_native.inc"
namespace oxrmp::checkpoints {
namespace {
using Clock=std::chrono::steady_clock;
struct Exit {
    GameGraph::_GRAPH_ID graph=0;u32 node=0;Fvector pos{},angle{};
    std::uint64_t level=0,target=0,key=0;std::string target_name;
    Clock::time_point accepted{};
};
struct State {
    checkpoint::Host host; checkpoint::Guest guest; std::optional<Exit> exit;
    std::optional<SyncFrame> arrival_frame;
    Clock::time_point until{},queued_at{},last_guest_save{};
    std::string slot; bool permit=false,replaying=false,frozen=false,unaccompanied=false,native_started=false,private_carry=false,menu_carry=false;
    std::uint64_t epoch=0;
};
State s;
std::unique_ptr<native_arrival_writer::Pass> arrival_pass; // same native route owner stack only
checkpoint::Departure barrier;
std::uint64_t expected_arrival=0,departure_epoch=0;
std::string expected_name;
std::uint64_t issuer=0;
std::uint32_t sequence=0;
template<class T> const char* tr(const char* en,const T* ru){return journal_view::tr(dialogue_hud::russian(),en,ru);}
void notice(const std::string& msg){Msg("OXRMP: %s",msg.c_str());native::talk_local(msg);}
std::uint64_t nonce() {
    if(!issuer){std::random_device r;issuer=std::uint64_t(r())<<32;issuer^=r();if(!issuer)issuer=1;}
    return issuer;
}
bool local_ready() {return CallOfPripyatMode&&native::session_ready()&&g_pGameLevel&&g_pGameLevel->bReady&&g_actor&&g_actor->getReady()&&!g_actor->getDestroy()&&g_actor->g_Alive()&&ai().get_alife();}
std::string slot_for(const SyncFrame& f,bool travel) {
    return std::string(travel?"oxrmp_tr_":"oxrmp_cp_")+std::to_string(f.nonce)+"_"+std::to_string(f.tx)+"_"+std::to_string(native::sync_self());
}
std::string target_name(std::uint64_t id){
    if(auto* gg=ai().get_game_graph()) for(const auto& l:gg->header().levels()){
        auto n=l.second.name().c_str();if(n&&campaign_level_id(std::string("openxray16:")+n)==id)return n;
    }
    return {};
}
std::optional<Exit> local_exit(NET_Packet& p){
    if(!local_ready()||!ai().get_game_graph()||p.inistream||p.r_elapsed()!=sizeof(GameGraph::_GRAPH_ID)+sizeof(u32)+24)return {};
    Exit x;auto start=p.r_tell();p.r(&x.graph,sizeof(x.graph));p.r(&x.node,sizeof(x.node));p.r_vec3(x.pos);p.r_vec3(x.angle);p.r_seek(start);
    auto& gg=ai().game_graph();
    if(!gg.valid_vertex_id(x.graph)||x.node==u32(-1))return {};
    for(float a:{x.pos.x,x.pos.y,x.pos.z,x.angle.x,x.angle.y,x.angle.z})if(!std::isfinite(a)||std::abs(a)>1000000.f)return {};
    const auto& levels=gg.header().levels();auto it=levels.find(gg.vertex(x.graph)->level_id());
    if(it==levels.end()||!it->second.name().c_str())return {};
    x.target_name=it->second.name().c_str();x.target=campaign_level_id("openxray16:"+x.target_name);
    x.level=native::campaign_level();if(!x.level||!x.target||x.target==x.level)return {};
    // Same local spawn graph and level GUID, exact stock exit parameters from local UI/Lua.
    std::uint64_t h=14695981039346656037ull;
    auto mix=[&](const void* data,std::size_t n){auto* b=static_cast<const unsigned char*>(data);while(n--){h^=*b++;h*=1099511628211ull;}};
    mix(&gg.header().guid(),sizeof(xrGUID));mix(&it->second.guid(),sizeof(xrGUID));
    mix(p.B.data+start,p.r_elapsed());x.key=h?h:1;x.accepted=Clock::now();return x;
}
bool matches(const Exit& x,const SyncFrame& f){return x.key==f.changer&&x.level==f.level&&x.target==f.target&&Clock::now()-x.accepted<std::chrono::seconds(90);}
// The actual exclusive writer runs with the story CSE temporarily at its
// destination graph, while the stock CActor remains on the source scene.
// Do NOT call host_writer_scope()/canonical journal publication here: both
// intentionally require matching scene/actor graphs and a non-travel owner.
// The sole allowed observation reads the SAME native registry/literal owner 0
// roots/phases without allocating a fallback or invoking a script.
std::optional<native_arrival_writer::Live> arrival_live(){
    namespace aw=native_arrival_writer;
    // The exact same local provider that captured the private route must
    // authorize its native writer. Do not separately re-parse legacy item
    // modes: that excluded actual managed-first/managed-returning arrivals.
    if((!pending_inventory::route_enabled()&&!s.menu_carry)||
       !s.unaccompanied||!s.frozen||!s.replaying||!s.native_started||!s.exit||!s.arrival_frame||
       s.epoch!=native::connection_epoch()||!party_rollback::arrival_owner_frame()||!local_ready()||
       native::ordinary_host_pending()||!native::sync_members().empty()||native::campaign_level()!=s.exit->level||
       !Level().Server||!smart_cast<game_sv_Single*>(Level().Server->GetGameState())||g_actor->ID()!=0)return {};
    auto& host=*Level().Server;auto& sim=ai().alife();
    auto* story=sim.graph().actor();const auto* graph=ai().get_game_graph();const auto* local=host.GetServerClient();
    if(!story||!stock_story_actor_identity::exact(*g_actor,*story)||!graph||!local||!local->flags.bLocal||!local->flags.bConnected||
       host.ID_to_client(local->ID)!=local||!story->owner||story->owner!=local||story->owner->owner!=story||story->ID!=0||story->ID_Parent!=UINT16_MAX||story->ID_Phantom!=UINT16_MAX||
       story->m_holderID!=UINT16_MAX||!story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||story->s_flags.is(M_SPAWN_OBJECT_PHANTOM)||!story->can_save()||!story->g_Alive()||
       Level().Objects.net_Find(story->ID)!=g_actor||host.ID_to_entity(story->ID)!=story||sim.objects().object(story->ID,true)!=story||
       !graph->valid_vertex_id(story->m_tGraphID)||!graph->valid_vertex_id(s.exit->graph)||story->m_tNodeID==u32(-1)||!story->s_name.c_str()||!story->s_name.size())return {};
    const auto& levels=graph->header().levels();const auto point=levels.find(graph->vertex(story->m_tGraphID)->level_id());
    const auto target=levels.find(graph->vertex(s.exit->graph)->level_id());
    if(point==levels.end()||target==levels.end()||!point->second.name().c_str()||!target->second.name().c_str()||
       s.exit->target_name!=target->second.name().c_str()||campaign_level_id(std::string("openxray16:")+target->second.name().c_str())!=s.exit->target||
       !g_pGameLevel->name().c_str()||campaign_level_id(std::string("openxray16:")+g_pGameLevel->name().c_str())!=s.exit->level)return {};
    const auto at=campaign_level_id(std::string("openxray16:")+point->second.name().c_str());
    const auto world=campaign_world::capture();const auto manifest=native::campaign_manifest();const auto colon=manifest.rfind(':');
    if(!at||!world.valid()||colon==std::string::npos||party_profile::manifest(world,manifest.substr(colon+1))!=manifest)return {};
    const auto dir=party_rollback::host_package_directory();const auto campaign=dropin_local::marker(dir);const auto lineage=party_rollback::local_lineage_for_write(false);
    if(!campaign||!lineage||*lineage!=dropin_lineage::encode(*campaign))return {}; // never seed a route's lineage
    const auto& registry=sim.registry(static_cast<CGameTaskRegistry*>(nullptr));
    auto& manager=Level().GameTaskManager();const auto* canonical=stock_quest::owner_rows(registry);
    if(manager.OXRMP_TaskRows()!=canonical||(canonical&&canonical->size()>256))return {};
    std::vector<aw::Task> tasks;std::size_t total=0;
    if(canonical)for(const auto& row:*canonical){
        const auto* task=row.game_task;if(!task||row.task_id!=task->m_ID||!task->m_ID.size()||task->m_ID.size()>256)return {};
        const auto n=task->GetObjectivesCount(false);if(!n||n>512-total)return {};total+=n;
        aw::Task phase{task,task->m_ID.c_str(),task->ActiveObjectiveIdx(),{}};phase.objectives.reserve(n);
        for(TASK_OBJECTIVE_ID i=0;i<n;++i){const auto& ob=task->Objective(i);phase.objectives.push_back({&ob,static_cast<std::uint32_t>(ob.GetTaskState()),ob.m_ReceiveTime,ob.m_FinishTime});}
        tasks.push_back(std::move(phase));
    }
    const auto actor_state_kind=story->m_tClassID==stock_story_actor_identity::retail_clsid?aw::ActorStateKind::retail_script:aw::ActorStateKind::direct;
    if(actor_state_kind==aw::ActorStateKind::retail_script){
        // Original script-backed actor's native STATE holder is followed by
        // a real bool and original save-marker count, not another native field.
        // Verify exact mounted resources; the actual one-pass base boundary
        // additionally proves that no substituted/truncated wrapper was used.
        constexpr original_surge_task::cop::Pin actor_pin{5513,{{0x01,0x77,0x7d,0xd7,0x7a,0xe8,0x53,0xc6,0x37,0x4c,0x75,0xa0,0xe2,0xbf,0xb1,0x58,0x96,0x36,0xd6,0xca}},UINT64_C(0x2b900d464941cf20)};
        constexpr original_surge_task::cop::Pin marker_pin{23059,{{0x84,0x0c,0x15,0xba,0x7d,0x40,0xdc,0xaf,0xbf,0x67,0x5b,0x59,0xc4,0xa1,0x0f,0xc0,0x36,0x07,0x70,0xdb}},UINT64_C(0x161d673d2305c7bd)};
        if(!original_surge_task::cop_resource("$game_scripts$","se_actor.script",actor_pin)||
           !original_surge_task::cop_resource("$game_scripts$","_g.script",marker_pin))return {};
    }
    aw::Owner owner{{world,s.epoch,s.exit->level,story->ID,{1}},*campaign,native::ground_generation(),&Level(),&host,g_actor,story,&registry,&manager,canonical,std::move(tasks),actor_state_kind};
    const auto section=checkpoint_file::fingerprint(story->s_name.c_str(),story->s_name.size());
    const aw::Place place{story->ID,section,story->m_tGraphID,story->m_tNodeID,{story->o_Position.x,story->o_Position.y,story->o_Position.z},
        {story->o_Angle.x,story->o_Angle.y,story->o_Angle.z}};
    return aw::Live{std::move(owner),at,place};
}
void prepare_arrival_witness()noexcept{
    arrival_pass.reset();
    try{
        const auto before=arrival_live();if(!before||!s.exit||!s.arrival_frame)return;
        const auto& f=*s.arrival_frame;const auto& x=*s.exit;
        if(!matches(x,f)||slot_for(f,true)!=s.slot)return;
        const native_arrival_writer::Place target{before->place.actor,before->place.section,x.graph,x.node,{x.pos.x,x.pos.y,x.pos.z},{x.angle.x,x.angle.y,x.angle.z}};
        const native_arrival_writer::Route route{before->owner,x.target,x.key,f.nonce,f.tx,target};
        arrival_pass=std::make_unique<native_arrival_writer::Pass>(route,*before);
    }catch(...){arrival_pass.reset();}
}
void reply(SyncVerb v){
    if(s.guest.acknowledge(v)&&!native::sync_send(1,s.guest.last))notice("Could not deliver the checkpoint/travel acknowledgement.");
}
void send_all(const SyncFrame& f){
    for(auto& row:s.host.peers)if(!native::sync_send(row.first,f)&&f.verb!=SyncVerb::commit)row.second=SyncVerb::failed;
}
void release_fence() {
    arrival_pass.reset();s.arrival_frame.reset();private_route_native::cancel_before_writer(!s.native_started);s.private_carry=false;s.menu_carry=false;
    if(s.frozen && s.epoch==native::connection_epoch())native::sync_thaw_travel();
    s.frozen=false;s.unaccompanied=false;s.native_started=false;
}
bool freeze(const std::vector<std::uint64_t>& peers) {
    if(!native::sync_freeze_travel(peers)){notice(tr("A player is still joining or the party changed. Wait, then choose the exit again.",u8"Кто-то подключается или состав группы изменился. Подождите и выберите выход ещё раз."));return false;}
    s.epoch=native::connection_epoch();s.frozen=true;return true;
}
void cancel(const char* why) {
    if(s.host.phase!=checkpoint::Phase::idle){auto f=s.host.frame;f.verb=SyncVerb::cancel;send_all(f);}
    release_fence();s.host={};s.exit.reset();s.permit=false;s.replaying=false;s.slot.clear();notice(why);
}
bool begin(SyncVerb verb,const Exit* x=nullptr) {
    auto peers=native::sync_members();if(peers.empty())return false;
    if(s.host.phase!=checkpoint::Phase::idle||sequence==UINT32_MAX){notice("Another party operation is active; this action was not shared.");return false;}
    SyncFrame f{nonce(),++sequence,native::campaign_level(),x?x->target:0,x?x->key:0,verb};
    if(!s.host.begin(f,peers))return false;
    if(x && native::shared_campaign() && !freeze(peers)){s.host={};return false;}
    if(x && !party_rollback::begin_travel()){release_fence();s.host={};return false;}
    s.until=Clock::now()+std::chrono::seconds(x?90:35);send_all(f);return true;
}
void launch(const SyncFrame& f) {
    if(native::shared_campaign() && native::is_host() && (!s.frozen || !s.host.agreed_roster(native::sync_members()))){
        cancel(tr("Party changed before departure. Choose the exit together again.",u8"Состав группы изменился. Снова выберите один выход всей группой."));return;
    }
    if(!local_ready()||!s.exit||!matches(*s.exit,f)) {if(native::is_host())cancel("Departure cancelled; local exit expired.");else reply(SyncVerb::failed);return;}
    s.slot=slot_for(f,true);s.permit=true;s.queued_at=Clock::now();
    auto x=*s.exit;NET_Packet p;p.w_begin(M_CHANGE_LEVEL);
    p.w(&x.graph,sizeof(x.graph));p.w(&x.node,sizeof(x.node));p.w_vec3(x.pos);p.w_vec3(x.angle);
    Level().Send(p,net_flags(TRUE)); // only local, previously accepted stock data
}
}
bool travel_active() noexcept {
    return barrier.active||s.unaccompanied||s.permit||s.replaying||s.host.phase==checkpoint::Phase::preparing||
        s.host.phase==checkpoint::Phase::committing||(!s.guest.closed&&s.guest.last.target);
}
bool watch_save() noexcept {return native::is_host()&&CallOfPripyatMode;}
void host_saved(){if(native::shared_campaign()){party_rollback::host_save_completed();return;}if(local_ready()&&native::is_host()&&begin(SyncVerb::save))notice("Host save verified. Waiting for each guest's own checkpoint.");}
void disconnected(const void* scene,bool retiring){private_route_native::scene_teardown(scene,retiring);release_fence();party_rollback::reset();s=State{};barrier={};} // actual level teardown, not a transient network drop
const char* travel_slot(){return s.replaying&&!s.slot.empty()?s.slot.c_str():nullptr;}
bool requires_shared_world(){return CallOfPripyatMode && (menu_session::wants_campaign() || native::shared_campaign());}
bool gate_exit(NET_Packet& p) {
    if(party_rollback::blocks_travel()||party_rollback::native_travel_preflight_blocked())return true;
    if(!party_rollback::native_custody_clear()){
        notice(tr("Stock item ownership is not yet verified. Wait before travelling.",
                  u8"Владение предметами ещё не подтверждено. Подождите перед переходом."));return true;
    }
    if(barrier.active)return true; // one already staged local arrival; do not run the guide twice
    if(!CallOfPripyatMode)return false;
    if(!native::session_ready()){
        if(!menu_session::wants_campaign())return false;
        notice(tr("Shared Campaign is not connected. Reconnect before travelling, or select Solo to leave the party.",u8"Нет связи с общей кампанией. Подключитесь снова или выберите одиночную игру."));
        return true;
    }
    if(s.unaccompanied || s.replaying)return true;
    const auto peers=native::is_host()?native::sync_members():std::vector<std::uint64_t>{};
    auto x=local_exit(p);
    if(s.permit) {
        if(native::shared_campaign() && native::is_host() &&
           (!s.frozen || s.epoch!=native::connection_epoch() || !s.host.agreed_roster(peers))){
            cancel(tr("Party changed while departure was queued. No guest was sent onward.",u8"Состав группы изменился. Переход отменён, гости остались на месте."));return true;
        }
        if(x&&s.exit&&x->key==s.exit->key&&x->target==s.exit->target&&x->level==s.exit->level){
            s.permit=false;s.replaying=true;return false;
        }
        notice("Departure differs from the accepted route; not changing level.");return true;
    }
    const bool private_mode=pending_inventory::route_enabled();
    if(private_mode&&!peers.empty()){
        notice(tr("Private observer travel requires no Ready guests; no departure.",u8"Переход с личным инвентарём пока требует отсутствия готовых сетевых гостей; переход отменён."));return true;
    }
    if(native::is_host()&&peers.empty()&&s.host.phase==checkpoint::Phase::idle){
        if(!native::shared_campaign())return false;
        if(!x||sequence==UINT32_MAX){notice("Unsupported co-op route; leave the party to use this transition alone.");return true;}
        // The launcherless host must own the first actual common checkpoint
        // before any stock route can retire this source. An unmarked
        // exclusive arrival is not a shared-world snapshot and cannot
        // bootstrap the destination's original campaign or guest invites.
        if(party_rollback::menu_host_package_requested()&&!dropin_local::opt_in()&&!party_rollback::menu_host_marked()){
            notice(tr("Save the common campaign before travelling.",u8"Сначала сохраните общую кампанию, затем переходите на другую локацию."));
            return true;
        }
        // A marked launcherless host must preserve the exact campaign
        // namespace across a verified native arrival, even with no guests.
        const bool menu_carry=party_rollback::menu_host_marked();
        const SyncFrame route_frame{nonce(),sequence+1,x->level,x->target,x->key,SyncVerb::prepare};
        if(menu_carry&&!private_route_native::prepare_menu_host(x->target_name,route_frame.nonce,route_frame.changer,route_frame.tx)){
            if(!cop_campaign_maps::has_name(x->target_name)){
                notice(tr("This map is not supported by the co-op campaign. The party has not departed.",
                          u8"Эта карта не поддерживается кооперативной кампанией. Отряд не перешёл на другую локацию."));return true;
            }
            notice(tr("Marked host or private party cannot be carried. Load its verified common checkpoint before travel.",
                u8"Общая точка или личные рюкзаки не подтверждены. Загрузите проверенное общее сохранение перед переходом."));return true;
        }
        std::optional<SyncFrame> private_frame;
        if(private_mode){
            private_frame=route_frame;
            const auto prepared=private_route_native::prepare(x->target_name,x->graph,x->node,{x->pos.x,x->pos.y,x->pos.z},{x->angle.x,x->angle.y,x->angle.z},
                private_frame->nonce,private_frame->changer,private_frame->tx);
            if(prepared==private_route_native::Preparation::blocked){
                private_route_native::cancel_before_writer();
                notice(tr("Private checkpoint not verified. Pick up any private drops and save before travel.",
                    u8"Личный checkpoint не подтверждён. Подберите личные вещи и сохранитесь перед переходом."));return true;
            }
            s.private_carry=prepared==private_route_native::Preparation::captured;
        }
        if(!freeze(peers)){private_route_native::cancel_before_writer(true);s.private_carry=false;return true;}
        if(!party_rollback::begin_travel(private_route_native::remote_menu_carry())){release_fence();return true;}
        // An empty roster still uses the verified, immutable arrival-save path.
        // The source is frozen against late joins until the native teardown.
        const SyncFrame f=route_frame;
        ++sequence;
        s.exit=*x;s.slot=slot_for(f,true);s.queued_at=Clock::now();s.arrival_frame=f;
        s.unaccompanied=true;s.replaying=true;s.menu_carry=menu_carry;
        return false;
    }
    if(!x){notice("Unsupported co-op route; leave the party to use this transition alone.");return true;}
    if(native::is_host()) {
        if(s.host.phase==checkpoint::Phase::idle&&begin(SyncVerb::prepare,&*x)){
            s.exit=*x;notice("Party travel to "+x->target_name+": waiting for everyone to accept the same local route.");
        }
    } else {
        if(!s.guest.closed&&s.guest.last.verb==SyncVerb::prepare&&s.guest.last.tx){
            if(!matches(*x,s.guest.last)){notice("This is not the host's route. Remain here and select the same exit.");return true;}
            s.exit=*x;reply(SyncVerb::ready);notice("Route confirmed. Waiting for the host to depart.");
        }else if(!s.guest.closed&&s.guest.last.verb==SyncVerb::ready){notice("Route already confirmed.");}
        else {s.exit=*x;notice("Waiting for the host to approve this route.");}
    }
    return true;
}
bool confirmed_route(NET_Packet& p) {
    if(party_rollback::native_write_blocked()||!party_rollback::native_custody_clear())return false;
    if(requires_shared_world()){
        // Both normal and direct stock calls pass here, also after the native
        // pre-change script. No connected shared guest may stage an unagreed save.
        if(!checkpoint::may_stage(native::shared_campaign(),s.epoch==native::connection_epoch(),
            native::is_host(),s.frozen,s.unaccompanied,s.replaying&&!s.slot.empty(),s.host,s.guest,native::sync_members()))return false;
    }
    if(!s.replaying)return true;
    const auto x=local_exit(p);
    return x&&s.exit&&x->key==s.exit->key&&x->level==s.exit->level&&x->target==s.exit->target;
}
bool begin_native_route(NET_Packet& p) {
    if(!requires_shared_world())return true;
    if(s.native_started || !confirmed_route(p))return false;
    s.native_started=true;if(!s.menu_carry)prepare_arrival_witness();return true;
}
bool after_native_route_callback() noexcept{
    // The original guide/level transition callback may legitimately update
    // stock task phases. For a launcherless, no-private-member host, witness
    // that actual post-callback source before the stock actor moves graph.
    if(!s.menu_carry)return true;
    if(!s.native_started||arrival_pass)return false;
    prepare_arrival_witness();return bool(arrival_pass);
}
// All following hooks are diagnostic and side-effect free except allocation of
// ONE immutable verified byte image. The stock exclusive writer's actual bool
// remains authoritative; no private carry is activated without its provider.
void begin_arrival_witness(const char* slot) noexcept{
    try{if(arrival_pass){const auto live=arrival_live();if(!slot||!live||!arrival_pass->begin(slot,*live))arrival_pass.reset();}}
    catch(...){arrival_pass.reset();}
}
save_world_witness::Scope arrival_writer_scope(const char* slot) noexcept{
    try{if(arrival_pass){const auto live=arrival_live();if(slot&&live)return arrival_pass->enter(slot,*live);arrival_pass.reset();}}
    catch(...){arrival_pass.reset();}return {};
}
void arrival_writer_serialized(const char* slot,const void* bytes,std::size_t n,const host_save_baseline::SourceFacts& facts) noexcept{
    try{if(arrival_pass){const auto live=arrival_live();if(!slot||!live||!arrival_pass->serialized(slot,*live,bytes,n,facts))arrival_pass.reset();}}
    catch(...){arrival_pass.reset();}
}
void arrival_writer_saved(const char* slot,const std::uint32_t* header,const void* compressed,std::size_t count) noexcept{
    try{if(arrival_pass){const auto live=arrival_live();if(!slot||!live||!arrival_pass->written(slot,*live,party_rollback::impl::directory(),header,compressed,count))arrival_pass.reset();}}
    catch(...){arrival_pass.reset();}
}
bool finish_arrival_witness(bool native_success) noexcept{
    // Immediately after the actual exclusive writer, BEFORE restoring the
    // stock story CSE. Only an explicitly frozen complete private source may
    // cause a new veto; ordinary/default stock paths keep their old outcome.
    std::optional<native_arrival_writer::Proof> proof;
    try{if(arrival_pass){const auto live=arrival_live();if(live)proof=arrival_pass->finish(native_success,*live);}}
    catch(...){}
    arrival_pass.reset();
    const bool custody=party_rollback::native_custody_clear()&&!party_rollback::native_write_blocked();
    if(!custody)proof.reset();
    const bool group_accepted=!s.private_carry||private_route_native::seal(proof);
    const bool menu_accepted=!s.menu_carry||private_route_native::seal_menu_host(proof);
    const bool accepted=custody&&group_accepted&&menu_accepted;
    if((s.private_carry||s.menu_carry)&&!accepted)Msg("! OXRMP: private destination group not sealed; stock departure vetoed");
    else if(proof)Msg("OXRMP: verified stock exclusive arrival writer: target %llu, graph %u node %u, %llu bytes, receipt %llu, journal digest %llu (%s)",
        static_cast<unsigned long long>(proof->scope.level),unsigned(proof->target.graph),unsigned(proof->target.node),
        static_cast<unsigned long long>(proof->image->bytes.size()),static_cast<unsigned long long>(proof->image->receipt),
        static_cast<unsigned long long>(proof->world->journal.digest),s.private_carry||s.menu_carry?"verified private/marked host carry":"no private carry");
    return accepted;
}
void travel_outcome(bool ok) {
    if(s.private_carry||s.menu_carry)private_route_native::departed(ok);
    s.private_carry=false;s.menu_carry=false;arrival_pass.reset();s.arrival_frame.reset();
    if(s.unaccompanied){
        s.replaying=false;s.permit=false;s.slot.clear();s.exit.reset();
        if(!ok){release_fence();notice("Host arrival save failed; staying on the source level.");}
        return; // after a verified arrival, keep the source closed until level teardown
    }
    s.native_started=false;
    if(!s.replaying)return;
    const auto host=native::is_host();
    if(ok&&s.exit){
        expected_arrival=s.exit->target;expected_name=s.exit->target_name;departure_epoch=native::connection_epoch();
        if(host){
            // Only a verified native arrival on the host permits a guest to leave.
            // From here the destination is final; a missing reply is NOT a rollback.
            if(s.host.commit()){
                barrier.stage(true,s.host.frame,Clock::now());send_all(s.host.frame);
                notice("Host arrival save verified. Waiting for guest departure receipts.");
            }
        }else{
            native::sync_expect_arrival(expected_arrival);
            barrier.stage(false,s.guest.last,Clock::now());reply(SyncVerb::departing);
            notice("Local arrival save verified; waiting for the host's receipt.");
        }
    }else if(!host)reply(SyncVerb::failed);
    else cancel("Host arrival save failed; no guest was authorized to depart.");
    s.replaying=false;s.permit=false;s.slot.clear();s.exit.reset();
}
bool hold_reconnect(){return barrier.hold();}
bool take_reconnect(){
    if(!barrier.active||!barrier.held)return false;
    const bool live=native::session_ready()&&departure_epoch==native::connection_epoch();
    bool waiters=false;
    if(barrier.host&&live)for(auto id:native::sync_members()){
        auto it=s.host.peers.find(id);
        if(it!=s.host.peers.end()&&it->second!=SyncVerb::failed){waiters=true;break;}
    }
    if(!barrier.take(live,waiters,Clock::now()))return false;
    if(barrier.host){
        const auto verified=s.host.count(SyncVerb::departing),failed=s.host.count(SyncVerb::failed);
        const auto total=s.host.peers.size();
        notice("Departing for "+expected_name+". Guest arrival saves verified: "+std::to_string(verified)+"/"+std::to_string(total)
            +", failed: "+std::to_string(failed)+", unconfirmed: "+std::to_string(total-verified-failed)
            +". If separated, load your own matching party arrival save and rejoin.");
        s.host={};
    }else if(!barrier.receipt)notice("Host receipt not confirmed. Travelling with the verified local arrival save; rejoin the host on "+expected_name+".");
    return true;
}
void update() {
    party_rollback::tick(); // also on a dead actor; never wait for the legacy alive guard
    // Network failure must not discard a native arrival that is already on disk.
    if(!local_ready()){if(!native::session_ready()&&!barrier.active){arrival_pass.reset();private_route_native::cancel_before_writer();s=State{};}return;}
    if(s.epoch!=native::connection_epoch()){
        if(barrier.active)return; // ClientReceive fulfils the old durable departure.
        arrival_pass.reset();private_route_native::cancel_before_writer();s=State{};s.epoch=native::connection_epoch();
    }
    if(expected_arrival&&native::connection_epoch()!=departure_epoch){if(native::campaign_level()==expected_arrival)notice("Party destination reached: "+expected_name);else notice("Arrival level differs from the agreed route; check the host's level.");expected_arrival=0;expected_name.clear();}
    const auto now=Clock::now();
    for(const auto& incoming:native::sync_take()){
        auto peer=incoming.first;auto& f=incoming.second;if(f.level!=native::campaign_level())continue;
        if(native::shared_campaign() && !f.target) continue; // Shared Campaign uses v16 receipts, not an independent old save request.
        if(party_rollback::blocks_travel())continue;
        if(native::is_host()){
            if(s.host.receive(peer,f)&&f.verb==SyncVerb::departing&&barrier.active&&barrier.host){
                // Application receipt goes back while both ENet hosts still service retransmissions.
                auto ack=f;ack.verb=SyncVerb::recorded;native::sync_send(peer,ack);
            }
            continue;
        }
        switch(s.guest.receive(f)) {
        case checkpoint::Guest::Action::save:{
            bool ok=false;
            if(checkpoint_options::shared()&&!s.replaying&&!s.permit&& !g_actor->IsTalking()&&
               (s.last_guest_save==Clock::time_point{}||now-s.last_guest_save>=std::chrono::seconds(3))){
                s.last_guest_save=now;
                const auto slot=slot_for(f,false);
                ok=const_cast<CALifeSimulator*>(ai().get_alife())->oxrmp_checkpoint(slot.c_str(),true);
                if(ok)notice("Local party checkpoint saved: "+slot);
            }
            if(!ok)notice("Local checkpoint was declined or could not be written. Your other saves were not replaced.");
            reply(ok?SyncVerb::saved:SyncVerb::failed);break;
        }
        case checkpoint::Guest::Action::prepare: {
            auto n=target_name(f.target);
            if(n.empty()){reply(SyncVerb::failed);notice("The party destination is not installed.");break;}
            s.until=now+std::chrono::seconds(90);
            if(s.exit&&matches(*s.exit,f)){reply(SyncVerb::ready);notice("Local route matches. Waiting for departure.");}
            else {s.exit.reset();notice("Host proposes "+n+". Accept the same exit or guide in your game to travel together.");}
            break;
        }
        case checkpoint::Guest::Action::commit:launch(f);break;
        case checkpoint::Guest::Action::release:barrier.confirm(f);break;
        case checkpoint::Guest::Action::cancel:s.exit.reset();s.permit=false;s.slot.clear();notice("The party operation was cancelled.");break;
        default:break;
        }
    }
    if(barrier.active)return; // transport remains live until CLevel releases stock reconnect
    if(s.permit||s.replaying){
        if(now-s.queued_at>std::chrono::seconds(7)){if(native::is_host())cancel("Local transition timed out.");else {reply(SyncVerb::failed);s.permit=false;s.replaying=false;s.slot.clear();}}
        return;
    }
    if(!native::is_host()){
        if(!s.guest.closed&&s.guest.last.target&&now>s.until){reply(SyncVerb::failed);s.exit.reset();notice("Party travel request expired.");}
        return;
    }
    using P=checkpoint::Phase;
    if(s.host.phase==P::idle)return;
    auto ready=native::sync_members();
    for(auto& row:s.host.peers)if(row.second!=SyncVerb::saved&&row.second!=SyncVerb::departing&&
        std::find(ready.begin(),ready.end(),row.first)==ready.end())row.second=SyncVerb::failed;
    const unsigned failed=s.host.count(SyncVerb::failed);
    const auto n=s.host.peers.size();
    if(s.host.phase==P::saving){
        const unsigned saved=s.host.count(SyncVerb::saved);
        if(saved+failed==n||now>=s.until){notice("Guest checkpoints verified: "+std::to_string(saved)+"/"+std::to_string(n)+(saved==n?".":". Others failed, disconnected or timed out."));s.host={};}
    }else if(s.host.phase==P::preparing){
        if(failed||now>=s.until){cancel("Party travel cancelled: not everyone confirmed the same route.");return;}
        if(s.host.count(SyncVerb::ready)==n){
            notice("All routes confirmed. Verifying the host arrival save before authorizing departure.");
            launch(s.host.frame);
        }
    }
}
}
