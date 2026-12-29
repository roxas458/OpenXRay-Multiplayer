// Included exactly once from Level.cpp's native adapter; no game object escapes its frame.
#include "party_rollback_hooks.hpp"
#include "stock_save_request.hpp"
#include "stock_route_autosave.hpp"
#include "stock_story_actor_identity.hpp"
#include "remote_host_campaign.hpp"
#include "host_epoch_owner.hpp"
#include "menu_host_route.hpp"
#include "menu_host_loaded_group.hpp"
#include "remote_live_group_save.hpp"
#include "remote_manual_load.hpp"
#include "remote_host_transport.hpp"
#include "managed_scripted_emission.hpp"
#include "managed_scripted_first_wave.hpp"
#include "managed_scripted_final_wave.hpp"
#include "managed_clock_change_native.hpp"
#include "managed_sleep_state.hpp"
#include "personal_checkpoint_native.hpp"
#include "pending_inventory_hooks.hpp"
#include "managed_supply_hooks.hpp"
#include "private_route_hooks.hpp"
#include "dropin_authority_transport.hpp"
#include "registry_origin_hooks.hpp"
#include "ordinary_load.hpp"
#include "ground_save_gate.hpp"
#include "ground_loot_hooks.hpp"
#include "alife_graph_registry.h"
#include "alife_object_registry.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "party_life.hpp"
#include "host_only_recovery.hpp"
#include "manual_shared_rejoin.hpp"
#include "cross_shared_rejoin.hpp"
#include "cold_shared_rejoin.hpp"
#include "managed_rejoin_timing.hpp"
#include "game_sv_single.h"
#include "MainMenu.h"
#include "party_rollback_travel.hpp"
#include "rescue_transport.hpp"
#include "saved_game_wrapper.h"
#include "xrEngine/Engine.h"
#include "xrNetServer/NET_Shared.h"
#include "xrAICore/Navigation/level_graph.h"
#include "dialogue_hud.hpp"
#include "journal_view.hpp"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
#include "typed_stock_native.hpp"
#include "personal_currency_native.hpp"
#include "managed_sleep_story_native.hpp"
#endif
// Implemented later in this same Level.cpp owner translation unit.
namespace oxrmp::native_guest_host_runtime {
inline bool checkpoint_clear() noexcept;
inline bool retire_for_recovery() noexcept;
inline bool remote_manual_load_required()noexcept;
inline bool supplemental_remote_pending()noexcept;
inline std::optional<remote_live_group_save::LateCapture> capture_remote_late(const remote_live_group_save::Source&,std::uint32_t)noexcept;
inline std::optional<remote_live_group_save::Images> capture_remote_checkpoint(const remote_live_group_save::Source&)noexcept;
inline std::optional<remote_live_group_save::Images> detached_remote_checkpoint(const remote_live_group_save::Source&)noexcept;
inline bool finish_remote_checkpoint(const remote_live_group_save::Capture&)noexcept;
}
namespace oxrmp::party_rollback {
namespace impl {
bool typed_story_unsafe()noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    return menu_session::wants_campaign()&&(typed_stock_quest::native::poisoned()||personal_currency::native::checkpoint_blocked()||typed_stock_quest::native::dynamic_reward_faulted());
#else
    return false;
#endif
}
using V=RescueVerb;
struct Runtime {
    rescue::Host host; rescue::Guest guest;
    std::uint64_t epoch=0,level=0,issuer=0;
    std::uint32_t generation=0;
    party_life::Window life;
    host_only_rollback::Gate observer_checkpoint;
    // The actual stock writer may precede the very first real joined group.
    // Keep its immutable verified bytes only until an actual admitted positive
    // life sample can bind that same generation's complete private roster.
    std::optional<host_only_rollback::Candidate> remote_death_source;
    bool remote_arm_attempted{};
    bool busy=false,committed=false,unmanaged_load=false;
    bool managed_frozen=false,managed_schedule=false,managed_revoke=false;
    std::optional<host_only_rollback::Resume> rejoin;
    std::optional<manual_shared_rejoin::Run> manual_rejoin;
    std::uint64_t rejoin_until=0;
    bool rejoin_writing=false;
    bool authorized=false,observed_load=false,event_returned=false;
    std::uint64_t ticket=0,retry_at=0,actor_until=0;
    std::optional<RescueFrame> retry;
    party_disk::Pinned incoming,held; // incoming is only a verified native write, held is the immutable receipt
    party_disk::Previous previous;
    host_save_baseline::Stage baseline;
    std::optional<dropin_local::Manifest> package;
    std::optional<save_world_witness::Proof> proof;
    std::unique_ptr<menu_host_loaded_group::Capture> menu_loaded_group;
    std::optional<remote_live_group_save::Capture> remote_save;
    bool remote_packet_owner{},remote_packet_marked{}; // actual native local stock packet save stack only
    struct LateWriter{std::string slot;std::uint32_t generation{};std::uint64_t prior{};bool entered{},marked{};};
    std::optional<LateWriter> late_writer;
    struct FirstWriter{std::string slot;save_world_witness::Scope owner;pending_inventory::ReaderWorld history;
        const void* actor{};const void* story{};const void* server{};std::uint32_t generation{};bool entered{};};
    std::optional<FirstWriter> first_writer;
    struct ContinueWriter{std::string slot;menu_host_loaded_group::Scope scope;
        const void* actor{};const void* story{};const void* server{};std::uint32_t generation{};bool closed_group{},entered{};};
    std::optional<ContinueWriter> continue_writer;

    party_profile::Guid recorded_lineage{};
    std::string slot,writing;
} r;
// Native host-only recovery survives the expected same-Level ALife recreation,
// never a connection/level reset. It is not a legacy rescue Guest or receipt.
host_only_rollback::Recovery observer_recovery;
std::uint64_t observer_actor_until=0;
std::optional<remote_manual_load::Run> remote_manual;
// A direct local stock server may have broadcast an M_LOAD_GAME even if
// its acceptance later failed or the vote lost its owner. Retire that exact
// unread response instead of letting it become an ordinary unvoted load.
struct CancelledCrossReply {pending_inventory::ReaderWorld history;std::string slot;};
std::optional<CancelledCrossReply> cancelled_cross_reply;
std::uint64_t remote_vote_serial=0;
// Distinct local native event namespace; never a legacy rescue/death ticket.
constexpr std::uint64_t remote_vote_tag=UINT64_C(0x4f58564c00000000);
bool remote_vote_event(std::uint64_t id)noexcept{return (id&tag_mask)==remote_vote_tag;}
void restore_remote_cross_options()noexcept;
void cancel_remote_manual()noexcept{
    restore_remote_cross_options();
    if(remote_manual&&!remote_manual->sole_host())native::cancel_remote_load_vote(remote_manual->ticket());
    remote_manual.reset();
}

struct Manual {
    bool verified=false;std::uint64_t epoch=0,announced=0;
    std::string slot;party_disk::Pinned held;
} manual;
// Native ALife lineage follows a verified stock load/new-game, not a TCP/ENet session.
dropin_lineage::State loaded_lineage{};
// Actual marked native input failed exact loaded-registry readback. This
// is a stock-world fault, not a transport flag; only a new stock reader or
// actual new game may clear it.
bool loaded_registry_bad=false;
// Exact actual launcherless native owner only. Survives transient bridge
// retries, not the real Level/runtime shutdown or a different campaign.
std::unique_ptr<host_epoch::Owner> host_epoch_owner;
std::uint64_t host_epoch_retry_at{};
bool host_epoch_current(const std::filesystem::path& transfer,const party_profile::World& world)noexcept{
    try{return host_epoch_owner&&native::connection_present()&&
        host_epoch_owner->current({transfer,loaded_lineage.id,world,native::campaign_manifest()},native::connection_epoch());}
    catch(...){return false;}
}
pending_inventory::LoadedWitness private_loaded; // survives transport reset during the actual stock load
pending_inventory::ReaderWorld native_reader_world() noexcept{
    const auto* scene=g_pGameLevel?static_cast<const void*>(&Level()):nullptr;
    return {private_route_native::scene_serial(scene),managed_scripted_emission::native_load_serial()};
}
void restore_remote_cross_options()noexcept{
    try{
        if(remote_manual&&remote_manual->crosses()&&g_pGameLevel&&Level().Server){
            const auto history=native_reader_world();
            if(remote_manual->pending_reply(history))cancelled_cross_reply=CancelledCrossReply{history,remote_manual->target().slot()};
            if(const auto* previous=remote_manual->restore_options(history,Level().m_caServerOptions.c_str()))
                Level().m_caServerOptions=previous;
        }
    }catch(...){}
}
// This survives the initial endpoint bind (Runtime is replaced then), but
// never another actual stock reader or a different native scene/load birth.
struct MenuNewGame {
    pending_inventory::ReaderWorld before,complete;
    std::optional<save_world_witness::Scope> stable;
    const void* actor{};const void* story{};const void* server{};
    std::uint64_t since{},deadline{};
};
std::optional<MenuNewGame> menu_new_game;
// One explicit cold Continue reader, not a restored transport or guest
// profile. Only actual stock read completion and load-return can authorize
// the existing verified dormant native group writer on a fresh host frame.
struct MenuContinue{
    std::string slot;
    pending_inventory::ReaderWorld before;
    std::uint64_t deadline{};
    std::optional<pending_inventory::LoadedCheckpoint> selected;
    bool returned{};
    std::optional<menu_host_loaded_group::Scope> stable;
    const void* actor{};const void* story{};const void* server{};std::uint64_t since{};
};
std::optional<MenuContinue> menu_continue;
bool menu_continue_reading=false; // also fence failed native input before a completed marked receipt exists
bool same_loaded_checkpoint(const pending_inventory::LoadedCheckpoint& a,const pending_inventory::LoadedCheckpoint& b)noexcept{
    return a.campaign==b.campaign&&a.world==b.world&&a.actor==b.actor&&a.reader==b.reader&&a.stock_image==b.stock_image&&resident_inventory::same_checkpoint(a.key,b.key);
}
// A failed local common writer must not erase the only real custody source.
// This value-only previous verified stock writer + audited detached bags is
// NOT an offered package, role or Ready receipt. Only the next real local
// stock writer can consume it in the same actual native reader/world.
struct RemoteSaveRetry {
    dropin_local::Manifest package;
    save_world_witness::Proof proof;
    remote_live_group_save::Source source;
    remote_live_group_save::Images audited;
};
std::optional<RemoteSaveRetry> remote_save_retry;
// Only a real pre-writer route cancellation can retain this audited source.
// This is neither a destination receipt nor an active guest role.
struct CancelledRemoteRoute {
    dropin_local::Manifest package;
    std::unique_ptr<remote_live_group_save::Travel> exact;
};
std::optional<CancelledRemoteRoute> cancelled_remote_route;

// These are local original stock requests, never remote action commands.
struct DeferredStockSave {
    stock_save_request::Value value;
    pending_inventory::ReaderWorld history;
    party_profile::World world;
    personal::Guid campaign{};
    std::uint64_t level{},serial{},until{},next{};
};
struct LocalStockSave {
    const NET_Packet* packet{};
    DeferredStockSave request;
};
std::vector<DeferredStockSave> deferred_stock_saves; // small bounded local queue
std::optional<LocalStockSave> local_stock_save;
struct StockSaveFeedback{std::string slot;pending_inventory::ReaderWorld history;bool verified{};std::uint64_t serial{};};
std::optional<StockSaveFeedback> stock_save_result;
std::uint64_t stock_save_serial{},stock_save_replay{};



// Unlike Runtime (which dies with the old transport), this receipt carries
// only scalar native scene/session identities, selected slot, verified loaded
// key and independent group. Its local console dispatch tag cannot be sent.
std::optional<manual_shared_rejoin::CrossLoad> cross_load;
std::optional<manual_shared_rejoin::ColdLoad> cold_load; // before the first actual host Endpoint exists
std::uint64_t cross_load_sequence=0;
thread_local std::uint64_t cross_dispatch_tag=0;

save_world_witness::Ledger world_ledger;
thread_local std::uint64_t owner_epoch=0; // set only by CLevel::OnFrame, never by a save callback
void fence_local(bool loading=false)noexcept{
    cancelled_remote_route.reset(); // a genuine writer/reader or authority fence supersedes any cancelled route
    r.observer_checkpoint.fence();r.remote_death_source.reset();r.remote_arm_attempted=false;r.package.reset();r.proof.reset();r.menu_loaded_group.reset();r.recorded_lineage={};
    native::fence_dropin_base();if(loading)origin::native_load_fence();else origin::invalidate();
}
std::uint32_t baseline_sequence=0; // process-local monotonic generation; never reuse on a native reset
std::uint32_t ticket_id=0;
std::uint64_t now(){return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
    std::chrono::steady_clock::now().time_since_epoch()).count());}
// A genuine first host save may fail before it ever receives a native
// completion callback. Retain the exact local gate in xray_*.log without
// exposing paths, profile credentials, packet content, or faking success.
void report_save_gate(const char* stage)noexcept{
    if(!stage||!menu_host_package_requested()||dropin_local::opt_in())return;
    static thread_local const char* previous=nullptr;static thread_local std::uint64_t at=0;
    const auto t=now();if(previous&&std::strcmp(previous,stage)==0&&t>=at&&t-at<2000)return;
    previous=stage;at=t;Msg("! OXRMP shared checkpoint gate: %s",stage);
}
bool save_refused(const char* stage)noexcept{report_save_gate(stage);return false;}
std::filesystem::path directory(){
    string_path local;FS.update_path(local,"$game_saves$","oxrmp.local");convert_path_separators(local);
    return std::filesystem::path(local).parent_path().lexically_normal();
}
template<class T> void notify(const char* en,const T* ru){
    const char* text=journal_view::tr(dialogue_hud::russian(),en,ru);Msg("OXRMP: %s",text);native::talk_local(text);
}
void lock(){
    if(!manual.held&&r.held){
        manual.held=r.held;manual.slot=r.slot;manual.epoch=r.epoch;manual.verified=false;
        Msg("OXRMP: interrupted party rollback; manual recovery slot: %s",manual.slot.c_str());
    }
}
bool session(){return CallOfPripyatMode&&native::shared_campaign()&&native::campaign_level()&&
    native::connection_epoch()==r.epoch&&native::campaign_level()==r.level;}
bool engine(){
    return g_pGameLevel&&g_pGameLevel->bReady&&g_actor&&g_actor->getReady()&&!g_actor->getDestroy()&&ai().get_alife();
}
bool uncertain_departure(){
    // The host may have issued commit to other participants before the
    // connection failed. Our earlier READY is not proof nobody loaded.
    return r.committed||r.guest.current().verb==V::ready||r.guest.current().verb==V::commit||r.guest.current().verb==V::loaded;
}
bool bind(){
    if(!native::shared_campaign()||!native::campaign_level()||!CallOfPripyatMode)return false;
    const auto epoch=native::connection_epoch(),level=native::campaign_level();
    if(r.epoch!=epoch||r.level!=level){if(uncertain_departure())lock();fence_local();if(observer_recovery.fenced())private_loaded.clear();observer_recovery.clear();observer_actor_until=0;r=Runtime{};r.epoch=epoch;r.level=level;}
    if(manual.held&&manual.verified&&manual.epoch!=epoch)manual={};
    if(manual.held&&!manual.verified&&manual.announced!=epoch&&g_pGameLevel&&g_pGameLevel->bReady){
        manual.announced=epoch;
        notify("Previous rollback uncertain. Load your listed party slot and rejoin.",
               u8"Прошлый откат прерван. Загрузите указанный слот и подключитесь заново.");
        native::talk_local(manual.slot);Msg("OXRMP: required party recovery slot: %s",manual.slot.c_str());
    }
    return true;
}
bool file_ready(const RescueFrame& f){
    return session()&&r.held&&f.fingerprint==r.held->receipt&&
        r.slot==party_disk::slot_name(f.session,rescue::slot_generation(f),native::sync_self())&&
        party_disk::matches_disk(directory(),r.slot,*r.held);
}
bool send(const RescueFrame& f){
    if(native::is_host())return r.host.receive(1,f,now());
    return native::rescue_send(1,f);
}
void reply(V v,std::uint64_t receipt){
    if(auto f=r.guest.reply(v,receipt)){if(!send(*f)&&!native::is_host()){r.retry=*f;r.retry_at=now();}}
}
void missing(){
    if(r.committed)lock();
    reply(V::missing,0);r.busy=false;r.ticket=0;r.authorized=false;r.observed_load=false;r.event_returned=false;
}
bool safe_save(){return !checkpoints::travel_active()&&engine()&&g_actor->g_Alive()&&g_actor->GetfHealth()>0.f&&!g_actor->IsTalking();}
bool matching_host_actor(){
    if(!session()||!native::is_host()||!engine())return false;
    const auto* graph=ai().get_game_graph();
    const auto* native_actor=ai().get_alife()->graph().actor();
    if(!graph||!native_actor||native_actor->ID!=g_actor->ID()||!graph->valid_vertex_id(native_actor->m_tGraphID))return false;
    const auto& levels=graph->header().levels();
    const auto it=levels.find(graph->vertex(native_actor->m_tGraphID)->level_id());
    if(it==levels.end())return false;
    const auto* graph_name=it->second.name().c_str();
    const auto* live_name=g_pGameLevel->name().c_str();
    if(!graph_name||!live_name||std::strcmp(graph_name,live_name)||
       campaign_level_id(std::string("openxray16:")+graph_name)!=r.level)return false;
    return true;
}
bool private_owner_retired()noexcept{
    return g_pGameLevel&&Level().Server&&Level().Server->GetClientsCount()==1
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
        &&!Level().Objects.OXRMP_HasHostParticipantRow()
#endif
        ;
}
// Only the explicitly selected host-side pending observer experiment. Never
// expand the actual Ready roster or use a synthetic companion CSE as actor.
std::optional<host_only_rollback::Owner> observer_owner(bool closed=false,bool authenticated_remote=false){
    const auto* flag=std::getenv("OXRMP_HOST_OBSERVER_WALK");
    const bool authorized=authenticated_remote?(menu_host_package_requested()&&!dropin_local::opt_in()):
        (flag&&!std::strcmp(flag,"1")&&dropin_local::opt_in());
    if(!authorized||!native::is_host()||!native::shared_campaign()||
       native::ordinary_host_pending()!=closed||!native::sync_members().empty()||!matching_host_actor()||
       !owner_epoch||owner_epoch!=r.epoch||r.busy||r.committed||manual.held||r.ticket||r.unmanaged_load||
       checkpoints::travel_active()||!Level().Server||!smart_cast<game_sv_Single*>(Level().Server->GetGameState()))return {};
    const auto a=native::companion_authority();
    const auto world=campaign_world::capture();
    auto& host=*Level().Server;auto& sim=ai().alife();auto* story=sim.graph().actor();auto* local=host.GetServerClient();
    // During the handoff the actual transport barrier must remain closed;
    // pre-load validation instead requires the original open generation.
    if(!a.endpoint||a.session!=r.epoch||(closed?a.world!=0:!a.open())||!world.valid()||!story||!local||!local->flags.bLocal||!local->flags.bConnected||
       host.ID_to_client(local->ID)!=local||!story->owner||story->owner!=local||story->owner->owner!=story||
       !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||story->ID!=g_actor->ID()||
       Level().Objects.net_Find(story->ID)!=g_actor||host.ID_to_entity(story->ID)!=story||sim.objects().object(story->ID,true)!=story||
       (closed&&Level().CurrentControlEntity()!=g_actor))return {};
    return host_only_rollback::Owner{&host,&Level(),story,g_actor,world,a.session,r.level,a.world,story->ID,0};
}
std::optional<host_only_rollback::Context> observer_context(bool closed=false,bool authenticated_remote=false){
    const auto owner=observer_owner(closed,authenticated_remote);if(!owner)return {};
    const auto transfer=authenticated_remote?host_package_directory():dropin_local::configured();
    if(transfer.empty())return {};
    return host_only_rollback::Context{*owner,{Game::call_of_pripyat,std::string("openxray16:")+g_pGameLevel->name().c_str(),
        native::campaign_manifest(),wire_version},transfer,authenticated_remote||pending_inventory::managed_requested(),
        authenticated_remote?std::optional<personal::StarterKit>{}:pending_inventory::managed_first_kit(),authenticated_remote};
}
std::optional<host_only_rollback::Context> recovery_context(bool closed=false){
    return observer_context(closed,observer_recovery.authenticated_remote());
}
bool remote_death_mode()noexcept{return menu_host_package_requested()&&!dropin_local::opt_in();}
bool arm_remote_death()noexcept{
    try{
    if(!remote_death_mode()||r.remote_arm_attempted||!r.remote_death_source||!r.package||
       !dropin_local::same(*r.package,r.remote_death_source->package))return false;
    const auto owner=observer_owner(false,true);
    if(!owner||!g_actor->g_Alive()||!std::isfinite(g_actor->GetfHealth())||g_actor->GetfHealth()<=0.f)return false;
    // This attempt can occur only after a real writer and, for the first
    // member, actual local positive managed-lifetime evidence. Never retry
    // an invalid/corrupt previously attempted common generation.
    r.remote_arm_attempted=true;
    return r.observer_checkpoint.arm(*owner,host_only_rollback::Life::alive,*r.remote_death_source);
    }catch(...){return false;}
}
// Match the exact pinned storage basename bounds before deferring the stock
// event. Stock CALifeStorageManager truncates names based on its VFS path.
bool safe_recovery_slot(const std::string& slot){
    if(!checkpoint_file::valid_slot(slot)||slot.compare(0,13,"oxrmp_cp_152_")||!FS.path_exist("$game_saves$"))return false;
    const auto* path=FS.get_path("$game_saves$")->m_Path;
    return path&&std::strlen(path)+slot.size()+5+std::strlen(SAVE_EXTENSION)<sizeof(string_path)&&slot.size()+16<sizeof(string256);
}
host_only_rollback::Life observer_life(float hp)noexcept{
    if(!g_actor||!std::isfinite(hp))return host_only_rollback::Life::unknown;
    if(g_actor->g_Alive()&&hp>0.f)return host_only_rollback::Life::alive;
    if(!g_actor->g_Alive()&&hp<=0.f)return host_only_rollback::Life::dead;
    return host_only_rollback::Life::unknown;
}
host_save_baseline::Context host_context(bool live_read=false){
    // Talking to an original stock NPC does not invalidate the already
    // immutable host source. Only dedicated read/route continuity callers
    // may inspect it; ordinary stock writers still require !IsTalking().
    const bool actual_packet=r.remote_packet_owner&&remote_death_mode();
    const bool alive=(live_read||actual_packet)?(!checkpoints::travel_active()&&engine()&&g_actor->g_Alive()&&g_actor->GetfHealth()>0.f):safe_save();
    if(r.managed_frozen||managed_clock_change::checkpoint_blocked()||managed_scripted_emission::checkpoint_faulted()||pending_inventory::managed_checkpoint_faulted()||native::ordinary_host_pending()||!alive||manual.held||r.busy||r.committed||r.ticket||r.unmanaged_load||!matching_host_actor())return {};
    return {campaign_world::capture(),r.epoch,r.level};
}
void command(const RescueFrame& f){
    if(!session()||r.level!=f.level)return;
    const auto prior=r.guest.current();
    if(!r.guest.receive(f))return;
    if(f.verb!=V::abort&&manual.held){missing();return;}
    r.retry.reset();
    switch(f.verb){
    case V::seal:{
        // Keep only the previously armed generation until the replacement gets
        // all receipts; never treat an unfinished candidate as recoverable.
        r.life.start();
        // Seed the actual alive sample when saving, not an assumed positive
        // value when the eventual armed packet arrives on a laggy link.
        if(engine()&&std::isfinite(g_actor->GetfHealth())){
            const auto alive=g_actor->g_Alive()!=FALSE;
            r.life.sample(alive);
            const auto hp=(std::min)(1.f,g_actor->GetfHealth());
            native::rescue_health(alive?static_cast<std::uint16_t>((std::max)(1l,std::lround(hp*1000.f))):0);
        }
        if(prior.verb==V::armed||prior.verb==V::finish)r.previous={r.slot,r.held};else r.previous={};
        r.slot=party_disk::slot_name(f.session,f.generation,native::sync_self());
        r.held.reset();r.busy=true;r.committed=false;
        bool ok=false;
        if(!r.slot.empty()&&safe_save()&&checkpoint_options::shared()){
            if(native::is_host()){
                r.held=std::move(r.incoming);
                ok=r.held&&party_disk::publish(directory(),r.slot,*r.held);
                if(ok)FS.rescan_path(FS.get_path("$game_saves$")->m_Path,false);
            }else{
                r.incoming.reset();r.writing=r.slot;
                ok=const_cast<CALifeSimulator*>(ai().get_alife())->oxrmp_checkpoint(r.slot.c_str(),true);
                r.writing.clear();r.held=std::move(r.incoming);
            }
        }
        if(ok&&r.held&&party_disk::matches_disk(directory(),r.slot,*r.held)){reply(V::sealed,r.held->receipt);}
        else{missing();notify("Party checkpoint not sealed.",u8"Не удалось подтвердить общее сохранение.");}
        r.incoming.reset();break;
    }
    case V::rebind:{
        if(prior.session!=f.session||prior.level!=f.level||prior.roster!=f.roster||prior.generation!=f.generation)r.life.start();
        const auto expected=party_disk::slot_name(f.session,rescue::slot_generation(f),native::sync_self());
        auto restored=r.previous.challenge(directory(),expected,f.fingerprint);
        if(!restored)restored=party_disk::Previous{r.slot,r.held}.challenge(directory(),expected,f.fingerprint);
        if(!restored){missing();break;}
        r.slot=expected;r.held=std::move(restored);r.incoming.reset();r.previous={};r.busy=true;
        reply(V::sealed,r.held->receipt);
        notify("New save incomplete. Rechecking the previous common checkpoint.",
               u8"Новое сохранение не общее. Проверяем предыдущую точку у всех игроков.");break;
    }
    case V::armed:
        r.previous={};r.busy=false;
        notify("Common checkpoint confirmed by everyone.",u8"Общее сохранение подтверждено всеми игроками.");break;
    case V::countdown:
        fence_local();r.baseline.clear();
        r.life.stop();r.busy=true;notify("A player died. Checking the party checkpoint in 3 seconds.",u8"Игрок погиб. Через 3 секунды проверим общее сохранение.");break;
    case V::prepare:
        if(!engine()||!file_ready(f))missing();else reply(V::ready,r.held->receipt);
        break;
    case V::commit:{
        r.committed=true;r.actor_until=now()+60000;
        if(!engine()||!file_ready(f)||ticket_id==UINT32_MAX){missing();break;}
        r.ticket=tag|++ticket_id;r.authorized=false;r.observed_load=false;r.event_returned=false;
        // Never construct a console command. Only our own strictly generated slot can be loaded.
        Engine.Event.Defer("Game:QuickLoad",size_t(xr_strdup(r.slot.c_str())),r.ticket);break;
    }
    case V::finish:
        r.life.start();r.busy=false;r.committed=false;r.ticket=0;
        notify("Everyone loaded their confirmed checkpoint.",u8"Все игроки загрузили подтверждённое сохранение.");break;
    case V::abort:
        r.life.stop();
        if(r.committed||f.recovery){lock();
            notify("Recovery required: load your listed party slot and rejoin.",u8"Нужно восстановление: загрузите свой слот отряда и подключитесь заново.");
            native::talk_local(r.slot);Msg("OXRMP: manual recovery slot: %s",r.slot.c_str());
        }else notify("Checkpoint invalidated. The host must save again.",u8"Общее сохранение недействительно. Хосту нужно сохраниться заново.");
        r.previous={};r.busy=false;r.committed=false;r.ticket=0;r.authorized=false;r.event_returned=false;break;
    default:break;
    }
}
}
static bool native_checkpoint_inputs_blocked(bool sleep_preflight,bool remote_capture=false) noexcept {
    // An actual script clock discontinuity with unsettled private native
    // condition state remains fenced even across transient transport loss.
    if(menu_session::wants_campaign()&&managed_clock_change::checkpoint_blocked())return true;
    if(menu_session::wants_campaign()&&managed_sleep::busy())return true;
    // A native pulse already entered the actual condition commit. Its
    // uncertain postcondition survives even if managed_emission_fault could
    // not borrow/fence the old endpoint and bind() replaced Runtime.
    if(managed_scripted_emission::cop_party_busy())return true;
    if(managed_scripted_emission::ledger().busy()||managed_scripted_emission::psychic_ledger().busy()||managed_scripted_emission::first_wave_ledger().busy())return true;
    if(menu_session::wants_campaign()&&managed_scripted_emission::checkpoint_faulted())return true;
    if(menu_session::wants_campaign()&&(managed_scripted_emission::first_wave_book().checkpoint_blocked()||managed_scripted_emission::final_wave_book().checkpoint_blocked()))return true;
    if(native::is_host()&&native::shared_campaign()&&managed_guest_attribution::ledger().blocked())return true;
    // A native inverse may have retired every physical row but refused its
    // exact private bag. Do not proceed to overwrite a stock save merely
    // because the old Registry is now empty; real load recovery remains.
    if(menu_session::wants_campaign()&&pending_inventory::managed_checkpoint_faulted())return true;
    if(pending_inventory::managed_world_drop_blocked())return true;
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    if(typed_stock_quest::native::transaction_active())return true;
    if(typed_stock_quest::native::shared_turnin_pending())return true; // canonical PDA custody and original turn-in are not yet one receipt
    if(typed_stock_quest::native::dynamic_reward_pending())return true; // do not checkpoint the half-settled stock entitlement
    // Original xr_effects.sleep sets sleep_active BEFORE the initial vote,
    // and a declined/expired vote can leave that stock dialog open. Never
    // serialize/route a shared native campaign with either transient story
    // flag (including an actual orphan after a failed original UI callback).
    // A missing canonical owner/registry is not proof of idle. The dedicated
    // read-only sleep admission preflight alone may inspect this active UI.
    if(!sleep_preflight&&native::is_host()&&native::shared_campaign()&&pending_inventory::managed_requested()){
        const auto flags=managed_sleep_story::flags();
        if(!flags||!flags->idle())return true;
    }
#else
    (void)sleep_preflight;
#endif
    if(!native::is_host()||!native::shared_campaign())return false;
    if(impl::r.managed_frozen||impl::loaded_registry_bad)return true;
    // gate_exit calls this BEFORE private capture, transport freeze and
    // begin_travel; stock save calls it BEFORE Gate::before erases the body.
    // A committed private route already completed this check while its old
    // authority was open. It must not try to sample revoked leases again.
    if(checkpoints::travel_active()||native::ordinary_host_pending())return false;
    // The local packet-specific caller immediately performs the independent
    // exact remote owner/Handoff preflight instead of the legacy registry.
    return !remote_capture&&!native_guest_host_runtime::checkpoint_clear();
}
bool native_write_blocked() noexcept{return native_checkpoint_inputs_blocked(false);}
bool native_travel_preflight_blocked() noexcept{
    // This is only preliminary acceptance of the actual local stock exit.
    // prepare_menu_host must still capture every live/retired Handoff and
    // retire its real native owner before the route can execute.
    const bool remote=menu_host_package_requested()&&!dropin_local::opt_in()&&native::is_host()&&native::shared_campaign()&&
        impl::r.package&&native::sync_members().empty();
    return native_checkpoint_inputs_blocked(false,remote);
}
bool native_sleep_preflight_blocked() noexcept{return native_checkpoint_inputs_blocked(true);}
bool native_remote_sleep_preflight_blocked() noexcept{
    // Only the distinct actual attached owner may defer the legacy private
    // capture gate to its own complete Handoff/condition proof. All other
    // clock, sleep, journal, story and custody fault checks remain mandatory.
    if(!native_guest_host_runtime::remote_manual_load_required())return true;
    return native_checkpoint_inputs_blocked(true,true);
}
bool native_custody_clear() noexcept {
    return !native::is_host()||!native::shared_campaign()||ground_native::checkpoint_clear();
}
bool menu_host_package_requested() noexcept{return menu_session::native_menu_host_requested();}
bool host_package_requested() noexcept{return dropin_local::opt_in()||menu_host_package_requested();}
bool menu_host_marked() noexcept{return menu_host_package_requested()&&impl::loaded_lineage.kind==dropin_lineage::Kind::marked;}
bool requires_loaded_roster(const void* bytes,std::size_t n)noexcept{
    return host_package_requested()||(CallOfPripyatMode&&dropin_lineage::inspect(bytes,n).kind==dropin_lineage::Kind::marked);
}
bool preserve_marked_lineage()noexcept{
    return CallOfPripyatMode&&menu_session::wants_campaign()&&menu_host_package_requested()&&
        (impl::loaded_lineage.kind==dropin_lineage::Kind::marked||impl::loaded_lineage.kind==dropin_lineage::Kind::broken);
}
std::filesystem::path host_package_directory() noexcept{
    using namespace impl;
    try{
        if(dropin_local::opt_in())return dropin_local::configured();
        if(!menu_host_package_requested()||loaded_registry_bad||loaded_lineage.kind!=dropin_lineage::Kind::marked)return {};
        const auto world=campaign_world::capture();const auto* label=menu_session::launch_value("OXRMP_MANIFEST");
        if(!label||!party_profile::label_ok(label))return {};
        const auto resolved=remote_host_campaign::resolve(directory(),loaded_lineage.id,world,label);
        return resolved?resolved->transfer:std::filesystem::path{};
    }catch(...){return {};}
}
void release_menu_host_epoch()noexcept{
    if(impl::host_epoch_owner&&native::connection_present())return; // exact native stop must precede release
    impl::host_epoch_owner.reset();impl::host_epoch_retry_at=0;native::require_host_connection_epoch(false);
}
bool prepare_menu_host_epoch(const party_profile::World& world,const char* level)noexcept{
    using namespace impl;
    try{
        if(!menu_host_package_requested()||dropin_local::opt_in()||loaded_lineage.kind==dropin_lineage::Kind::unmarked){
            if(host_epoch_owner&&native::connection_present())return false; // retire prior marked owner first
            release_menu_host_epoch();return true; // unique first writer claims actual existing bridge epoch
        }
        native::require_host_connection_epoch(true);
        if(loaded_registry_bad||loaded_lineage.kind!=dropin_lineage::Kind::marked||!world.valid()||!level||!*level)return false;
        const auto* label=menu_session::launch_value("OXRMP_MANIFEST");
        const auto manifest=label?party_profile::manifest(world,label):std::string{};
        if(manifest.empty()||!engine()||!Level().Server||g_actor->ID()!=0||!Level().IsServer()||!IsGameTypeSingle()||!psNET_direct_connect)return false;
        if(host_epoch_owner){
            const host_epoch::Scope same_scope{host_epoch_owner->scope().transfer,loaded_lineage.id,world,manifest};
            if(!host_epoch_owner->current_scope(same_scope))return false; // old native owner must retire before changing campaign
            const auto epoch=native::connection_epoch();
            if(native::connection_present())return host_epoch_owner->current(same_scope,epoch);
            if(epoch<host_epoch::last_epoch&&host_epoch_owner->issued()==epoch+1)return true; // prepared endpoint has not consumed it yet
        }else{
            if(native::connection_present())return false; // never retag an existing native session from disk
            const auto history=native_reader_world();const auto live=campaign_level_id(std::string("openxray16:")+level);
            const auto loaded=private_loaded.current(loaded_lineage,world,live,0,history);
            if(!loaded||!private_owner_retired()||!g_actor->g_Alive())return false;
            // Actual actor0, local client, canonical ALife graph and scene
            // have completed the original marked load; not a guessed save
            // name or a received candidate. No credential lookup occurs.
            auto& host=*Level().Server;auto& sim=ai().alife();const auto* story=sim.graph().actor();const auto* local=host.GetServerClient();
            if(!story||!stock_story_actor_identity::exact(*g_actor,*story)||story->ID!=0||
               !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||!local||!local->flags.bLocal||!local->flags.bConnected||
               host.ID_to_client(local->ID)!=local||story->owner!=local||story->owner->owner!=story||
               Level().Objects.net_Find(0)!=g_actor||host.ID_to_entity(0)!=story||sim.objects().object(0,true)!=story||Level().CurrentControlEntity()!=g_actor)return false;
            const auto* graph=ai().get_game_graph();if(!graph||!graph->valid_vertex_id(story->m_tGraphID))return false;
            const auto& levels=graph->header().levels();const auto found=levels.find(graph->vertex(story->m_tGraphID)->level_id());
            if(found==levels.end()||std::strcmp(found->second.name().c_str(),level)||std::strcmp(g_pGameLevel->name().c_str(),level))return false;
            const auto t=now();if(t<host_epoch_retry_at)return false;host_epoch_retry_at=t+1000;
            const auto transfer=host_package_directory();if(transfer.empty())return false;
            host_epoch_owner=host_epoch::Owner::acquire({transfer,loaded->campaign,loaded->world,manifest});
            if(!host_epoch_owner||!host_epoch_owner->has_history()){
                host_epoch_owner.reset();Msg("! OXRMP: exact durable campaign epoch owner unavailable; another host or incomplete history may exist");return false;
            }
            host_epoch_retry_at=0;
        }
        const auto t=now();if(t<host_epoch_retry_at)return false;host_epoch_retry_at=t+1000;
        const auto next=host_epoch_owner->reserve(native::connection_epoch());
        if(!next||!native::prepare_host_connection_epoch(*next)){
            Msg("! OXRMP: durable native host epoch not reserved; reconnect source withheld");return false;
        }
        host_epoch_retry_at=0;return true;
    }catch(...){return false;}
}
namespace impl {
std::optional<menu_host_loaded_group::Scope> menu_loaded_group_scope(bool travelling=false)noexcept{
    try{
        // No actual live or retiring player may be represented by an older
        // private group. The real loaded receipt is cleared on any newer
        // package and every stock-world replacement. Launcherless pending
        // native owner setup itself requires a published package, absent here.
        if(!menu_host_marked()||dropin_local::opt_in()||r.package||!native::is_host()||!native::shared_campaign()||
           !native::session_ready()||!native::sync_members().empty()||!private_owner_retired()||
           pending_inventory::managed_requested()||pending_inventory::route_enabled()||
           !native::companion_authority().open()||!matching_host_actor()||native::ordinary_host_pending()||
           (travelling?(checkpoints::travel_active()||!engine()||!g_actor->g_Alive()||g_actor->GetfHealth()<=0.f||
                r.managed_frozen||manual.held||r.busy||r.committed||r.ticket||r.unmanaged_load):!host_context().valid()))return {};
        const auto world=campaign_world::capture();
        // The native route may begin inside an original guide dialogue.
        // Do not invoke a host save or its no-dialogue context: only exact
        // live stock owner and actual marked completed reader are observed.
        const auto owner=travelling?save_world_witness::Scope{world,r.epoch,r.level,g_actor->ID(),{1}}:host_writer_scope();
        if(travelling&&(!owner_epoch||owner_epoch!=r.epoch||r.epoch!=native::connection_epoch()||loaded_registry_bad))return {};
        const auto loaded=travelling?private_loaded.current(loaded_lineage,world,r.level,g_actor->ID(),native_reader_world()):host_loaded_checkpoint();
        const auto transfer=host_package_directory();
        if(!owner.valid()||!loaded||!g_pGameLevel||owner.actor!=0||owner.members.size()!=1||!dropin_local::io::separate(transfer,directory()))return {};
        auto& host=*Level().Server;auto& sim=ai().alife();const auto* story=sim.graph().actor();const auto* local=host.GetServerClient();
        if(!story||!stock_story_actor_identity::exact(*g_actor,*story)||!local||!local->flags.bLocal||
           !local->flags.bConnected||host.ID_to_client(local->ID)!=local||story->owner!=local||story->owner->owner!=story||
           !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||story->ID!=0||
           Level().Objects.net_Find(0)!=g_actor||host.ID_to_entity(0)!=story||sim.objects().object(0,true)!=story)return {};
        const Profile target{Game::call_of_pripyat,std::string("openxray16:")+g_pGameLevel->name().c_str(),native::campaign_manifest(),wire_version};
        menu_host_loaded_group::Scope out{target,*loaded,owner,transfer};
        return menu_host_loaded_group::valid(out)?std::optional<menu_host_loaded_group::Scope>(std::move(out)):std::nullopt;
    }catch(...){return {};}
}
}
// Reached only at the actual local stock NET_Packet save entry, BEFORE
// the existing lifecycle callback retires native private bodies. Ordinary
// exclusive recovery writers, travel and sleep cannot enter this lane.
namespace impl {
// Reconstitute only a retry writer's exact source from the actual old local
// verified export and complete detached native state. A mere socket/epoch
// change never invents or resets a private bag.
std::optional<remote_live_group_save::Capture> retry_remote_host_save(const save_world_witness::Scope& owner,
    const std::filesystem::path& transfer,pending_inventory::ReaderWorld history){
    if(!remote_save_retry)return {};
    const auto& prior=*remote_save_retry;
    const auto& old=prior.source;
    if(history.scene!=old.world.scene_birth||history.load!=old.world.stock_load){
        remote_save_retry.reset();return {}; // an actual different stock history supersedes retained values
    }
    const Profile profile{Game::call_of_pripyat,std::string("openxray16:")+g_pGameLevel->name().c_str(),native::campaign_manifest(),wire_version};
    if(!owner.valid()||owner.members!=std::vector<std::uint64_t>{1}||owner.actor!=0||owner.level!=old.key.level||
       !managed_supply::same_profile(profile,old.world.profile)||!(owner.world==old.world.world)||owner.epoch<old.world.epoch||
       transfer.parent_path()!=old.world.root||dropin_local::marker(transfer)!=old.world.campaign||
       !prior.proof.data||!(prior.proof.base==prior.package.base)||!(prior.proof.data->party==
           save_world_witness::Scope{old.world.world,old.world.epoch,old.key.level,old.world.actor,{1}}))return {};
    const auto latest=dropin_local::discover(transfer);
    if(!latest||!dropin_local::same(*latest,prior.package)||!dropin_local::detail::load_image(transfer,prior.package))return {};
    const auto approved=remote_member_auth::members(remote_member_auth::Role::host,profile,old.world.campaign,true);
    if(!approved)return {};
    const auto group=personal::Store(old.world.root).load_closed_checkpoint(profile,old.world.campaign,old.key,*approved);
    if(group.status!=personal::Status::restored||!pending_inventory::same_members(group.members,old.original))return {};
    auto current=old;current.world.epoch=owner.epoch;
    if(!managed_supply::same_stock_world(current.world,old.world))return {};
    auto audited=prior.audited;
    for(auto& image:audited){
        if(!managed_supply::same_stock_world(image.world,current.world)||image.world.epoch!=old.world.epoch)return {};
        image.world=current.world; // same actual reader, source values unchanged
    }
    auto detached=native_guest_host_runtime::detached_remote_checkpoint(current);
    if(!private_owner_retired()||!detached||!remote_live_group_save::same_images(current,audited,*detached))return {};
    return remote_live_group_save::Capture::begin(std::move(current),owner,transfer,*approved,std::move(*detached));
}
}
namespace impl {
bool current_stock_request(const DeferredStockSave& pending)noexcept{
    return menu_host_package_requested()&&!dropin_local::opt_in()&&native::is_host()&&native::shared_campaign()&&
        !loaded_registry_bad&&g_pGameLevel&&g_ai_space&&pending.history==native_reader_world()&&pending.level==native::campaign_level()&&
        pending.world==campaign_world::capture()&&pending.campaign==(loaded_lineage.kind==dropin_lineage::Kind::marked?loaded_lineage.id:personal::Guid{});
}
bool pristine_unbound_stock_save()noexcept{
    return menu_host_package_requested()&&!dropin_local::opt_in()&&!native::is_host()&&
        loaded_lineage.kind==dropin_lineage::Kind::unmarked&&!r.package&&!remote_save_retry&&
        !native_guest_host_runtime::remote_manual_load_required();
}
bool stock_local_actor_sender(std::uint32_t sender)noexcept{
    try{
        if(!owner_epoch||owner_epoch!=r.epoch||owner_epoch!=native::connection_epoch()||
           !engine()||!g_actor||g_actor->ID()!=0||!g_actor->g_Alive()||g_actor->GetfHealth()<=0.f||
           !Level().Server||!matching_host_actor())return false;
        auto& host=*Level().Server;auto& sim=ai().alife();const auto* story=sim.graph().actor();const auto* local=host.GetServerClient();
        return story&&stock_story_actor_identity::exact(*g_actor,*story)&&local&&
            local->ID.value()==sender&&local->flags.bLocal&&local->flags.bConnected&&host.ID_to_client(local->ID)==local&&
            story->owner==local&&story->owner->owner==story&&story->ID==0&&story->m_bALifeControl&&story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)&&
            Level().Objects.net_Find(0)==g_actor&&host.ID_to_entity(0)==story&&sim.objects().object(0,true)==story;
    }catch(...){return false;}
}
void queue_stock_save(DeferredStockSave value){
    // The original guide did not advance if its required save was not
    // synchronously verified. Do not retain that exact declined choice's
    // writer as an ordinary deferred save after its native visitor returns.
    if(stock_route_autosave::owns_slot(value.value.slot))return;
    if(!current_stock_request(value)||value.until<=now()||r.managed_frozen||recovery_required()||checkpoints::travel_active()||
       native::ordinary_host_pending())return;
    if(stock_save_replay==value.serial)return; // same bounded retry, never refresh its lifetime
    const auto same=[&](const auto& pending){return pending.history==value.history&&pending.campaign==value.campaign&&pending.value.slot==value.value.slot;};
    if(const auto old=std::find_if(deferred_stock_saves.begin(),deferred_stock_saves.end(),same);old!=deferred_stock_saves.end()){
        // Repeated same original stock basename coalesces, but does not
        // prolong the first request's bounded retry window.
        old->value.update=value.value.update;return;
    }
    if(deferred_stock_saves.size()>=4)return;
    deferred_stock_saves.push_back(std::move(value));
    notify("Shared save pending: waiting for safe native custody.",u8"Общее сохранение отложено до подтверждения состояния игроков.");
}
void consume_stock_save(const DeferredStockSave& value)noexcept{
    deferred_stock_saves.erase(std::remove_if(deferred_stock_saves.begin(),deferred_stock_saves.end(),[&](const auto& pending){
        return pending.history==value.history&&pending.campaign==value.campaign&&pending.value.slot==value.value.slot;
    }),deferred_stock_saves.end());
}
}
bool stock_party_route_sender(std::uint32_t sender) noexcept{
    // Do not change solo or local legacy routing. Only the canonical stock
    // actor drives the original level changer on a native menu host, also
    // before its initial common checkpoint. No unmarked sender bypass.
    // Test this before gate_exit can capture, retire or freeze the party.
    if(!menu_host_package_requested()||dropin_local::opt_in())return true;
    return native::is_host()&&native::shared_campaign()&&impl::stock_local_actor_sender(sender);
}
bool begin_remote_stock_save(NET_Packet& packet,std::uint32_t sender)noexcept{
    using namespace impl;
    if(!menu_host_package_requested()||dropin_local::opt_in()||pristine_unbound_stock_save())return true; // original untouched stock/legacy mode
    stock_save_result.reset(); // every actual local packet gets its own observed completion
    try{
        if(!native::is_host()||!native::shared_campaign())return save_refused("packet/host campaign not ready");
        if(!stock_local_actor_sender(sender)){report_save_gate("packet/local actor sender");return false;}
        if(packet.inistream)return save_refused("packet/not native binary save");
        const auto start=packet.r_tell(),n=packet.r_elapsed();
        if(start>packet.B.count||n>packet.B.count-start)return save_refused("packet/bounds");
        const auto value=stock_save_request::decode(packet.B.data+start,n);
        if(!value||!FS.path_exist("$game_saves$"))return save_refused("packet/slot or save directory");
        if(stock_route_autosave::remote_capture_required()&&!stock_route_autosave::owns_slot(value->slot))return save_refused("packet/route slot mismatch");
        const auto* path=FS.get_path("$game_saves$")->m_Path;
        if(!path||std::strlen(path)+value->slot.size()+5+std::strlen(SAVE_EXTENSION)>=sizeof(string_path))return save_refused("packet/local save path bounds");
        const auto history=native_reader_world();const auto world=campaign_world::capture();const auto t=now();
        if(!history.scene||!history.load||!world.valid()||stock_save_serial==UINT64_MAX)return save_refused("packet/scene, reader or world identity");
        if(stock_route_autosave::physical_replay_active()){
            // Exactly this original physical on_use's duplicate stock save
            // packet may acknowledge its already verified pre-use writer.
            // No second writer, capture/retirement, deferred save or serial.
            const auto prior=value->update?stock_route_autosave::consume_physical_replay(value->slot):std::nullopt;
            if(prior)stock_save_result=StockSaveFeedback{value->slot,history,true,*prior};
            return false;
        }
        DeferredStockSave request{*value,history,world,
            loaded_lineage.kind==dropin_lineage::Kind::marked?loaded_lineage.id:personal::Guid{},native::campaign_level(),++stock_save_serial,t+20000,t};
        if(stock_save_replay){
            const auto prior=std::find_if(deferred_stock_saves.begin(),deferred_stock_saves.end(),[&](const auto& row){return row.serial==stock_save_replay;});
            if(prior==deferred_stock_saves.end()||!current_stock_request(*prior)||prior->value.slot!=value->slot||prior->value.update!=value->update)return false;
            request=*prior;
        }
        if(local_stock_save){
            // A reentrant original script cannot enter the writer or retire
            // another role from inside the currently borrowed stock save.
            if(local_stock_save->request.value.slot!=value->slot)queue_stock_save(std::move(request));
            return false;
        }
        if(r.managed_frozen||recovery_required()||checkpoints::travel_active()||native::ordinary_host_pending())return save_refused("packet/recovery or route busy");
        local_stock_save.emplace(LocalStockSave{&packet,std::move(request)});
        stock_route_autosave::observe_packet(local_stock_save->request.value.slot,local_stock_save->request.serial);
        return true;
    }catch(...){return false;}
}
void end_remote_stock_save(NET_Packet& packet)noexcept{
    using namespace impl;
    if(local_stock_save&&local_stock_save->packet==&packet)local_stock_save.reset();
}
bool stock_save_feedback(const char* exact_slot)noexcept{
    using namespace impl;
    if(!menu_host_package_requested()||dropin_local::opt_in()||pristine_unbound_stock_save())return true;
    try{
    const bool recorded=stock_save_result&&exact_slot&&stock_save_result->slot==exact_slot&&
        stock_save_result->history==native_reader_world();
    const bool ok=recorded&&stock_save_result->verified;
    if(!ok&&!recorded&&!stock_save_replay&&exact_slot&&std::none_of(deferred_stock_saves.begin(),deferred_stock_saves.end(),[&](const auto& pending){
        return pending.value.slot==exact_slot&&current_stock_request(pending);
    }))notify("Common save was not verified; try again when the team is ready.",u8"Общее сохранение не подтверждено. Повторите, когда группа будет готова.");
    stock_route_autosave::observe_feedback(exact_slot,recorded?stock_save_result->serial:0,ok);
    stock_route_autosave::physical_replay_feedback(exact_slot,recorded?stock_save_result->serial:0,ok);
    stock_save_result.reset();return ok;
    }catch(...){stock_route_autosave::observe_feedback(exact_slot,0,false);stock_save_result.reset();return false;}
}
bool prepare_remote_host_save_now() noexcept{
    using namespace impl;
    if(r.remote_packet_owner||(remote_manual&&(remote_manual->phase()==remote_manual_load::Run::Phase::voting||
       remote_manual->phase()==remote_manual_load::Run::Phase::queued)))return false;
    r.remote_save.reset();r.remote_packet_marked=false;
    if(!menu_host_package_requested()||dropin_local::opt_in())return true;
    try{
        // Actual local stock packet only. The original CoP scenario autosave
        // can run while host is in a normal NPC dialogue. Its stock writer is
        // not an admission/readiness grant; actual typed effects remain gated.
        r.remote_packet_owner=true;
        struct EndPreparation{bool keep{};~EndPreparation(){if(!keep)finish_remote_host_save();}} end;
        if(native_checkpoint_inputs_blocked(false,true))return save_refused("prepare/native action interlock");
        if(!native_custody_clear()){report_save_gate("prepare/native custody");return false;}
        if(pending_inventory::managed_requested()||pending_inventory::route_enabled()||!native::session_ready()||!native::sync_members().empty())return save_refused("prepare/wrong host ownership lane");
        const auto transfer=host_package_directory();
        const auto owner=host_writer_scope();const auto history=native_reader_world();
        if(!owner.valid()||owner.members.size()!=1||owner.actor!=0||!history.scene||!history.load)return save_refused("prepare/owner or reader scope");
        if(stock_route_autosave::remote_capture_required()&&(!r.package||remote_save_retry))return false;
        if(!r.package){
            if(remote_save_retry){
                auto capture=retry_remote_host_save(owner,transfer,history);
                if(capture){r.remote_save.emplace(std::move(*capture));end.keep=true;return true;}
                if(remote_save_retry)return false; // uncertain previous live state cannot fall back to an old loaded bag
            }
            // New unmarked host or actual completed dormant reader. Let the
            // existing exclusive loaded-group provider verify at stock write.
            if(!private_owner_retired()||native_guest_host_runtime::remote_manual_load_required())return save_refused("prepare/empty host native owner not retired");
            end.keep=true;return true;
        }
        if(transfer.empty())return false;
        if(menu_host_route::no_private_members(transfer)){
            if(!private_owner_retired()||native_guest_host_runtime::remote_manual_load_required())return save_refused("prepare/empty host native owner not retired");
            end.keep=true;return true; // new pristine host only
        }
        const auto both=host_live_package_proof();if(!both)return false;
        const auto& package=both->package;const auto& proof=both->proof;
        if(!proof.data||!(proof.data->party==owner)||package.base.epoch!=owner.epoch||package.base.level!=owner.level||
           !dropin_local::io::separate(transfer,directory()))return false;
        const auto approved=remote_member_auth::members(remote_member_auth::Role::host,package.target,package.campaign,true);
        if(!approved)return false;
        const personal::CheckpointKey key{package.base.level,package.base.receipt,package.base.byte_count};
        const auto group=personal::Store(transfer.parent_path()).load_closed_checkpoint(package.target,package.campaign,key,*approved);
        if(group.status!=personal::Status::restored||group.members.empty())return false;
        remote_live_group_save::Source source{{package.target,package.world,package.campaign,transfer.parent_path(),history.scene,owner.epoch,owner.actor,history.load},key,group.members};
        auto images=native_guest_host_runtime::capture_remote_checkpoint(source);if(!images)return false;
        // A selected remote departure cannot use an old dormant-only row.
        // Only the actual captured participant's current personal Handoff
        // image may survive this synchronous common save retirement.
        if(stock_route_autosave::remote_capture_required()){
            for(const auto& image:*images){
                stock_route_autosave::observe_remote_capture(image.durable.member.key);
                const auto* member=pending_inventory::select_member(image.capture.members,image.durable.member.key);
                if(member)stock_route_autosave::observe_remote_wallet(image.durable.member.key,member->state.money);
            }
            if(!stock_route_autosave::remote_capture_ready())return false;
        }
        auto capture=remote_live_group_save::Capture::begin(source,owner,transfer,*approved,std::move(*images));if(!capture)return false;
        if(!(host_writer_scope()==owner)||native_checkpoint_inputs_blocked(false,true)||!native_custody_clear())return false;
        native::fence_dropin_base();
        const auto retired=native_guest_host_runtime::detached_remote_checkpoint(source);
        if(!private_owner_retired()||!(native_reader_world()==history)||!retired||!capture->current(host_writer_scope(),transfer,*retired))return false;
        stock_route_autosave::confirm_remote_retirement();
        remote_save_retry=RemoteSaveRetry{package,proof,source,*retired};
        r.remote_save.emplace(std::move(*capture));end.keep=true;return true;
    }catch(...){return false;}
}
bool prepare_remote_host_save(NET_Packet& packet)noexcept{
    using namespace impl;
    if(!menu_host_package_requested()||dropin_local::opt_in())return prepare_remote_host_save_now();
    if(pristine_unbound_stock_save())return true;
    try{
        if(!local_stock_save||local_stock_save->packet!=&packet||!current_stock_request(local_stock_save->request))return false;
        if(prepare_remote_host_save_now()){consume_stock_save(local_stock_save->request);return true;}
        queue_stock_save(local_stock_save->request);return false;
    }catch(...){return false;}
}
// Actual per-frame owner, AFTER the native Registry/bridge visitor returned.
// No Lua callback or foreign socket may force this local replay.
void try_deferred_stock_save()noexcept{
    using namespace impl;
    try{
        if(deferred_stock_saves.empty()||local_stock_save||r.remote_packet_owner||r.first_writer||r.late_writer||remote_manual)return;
        const auto t=now();
        const bool expired=std::any_of(deferred_stock_saves.begin(),deferred_stock_saves.end(),[&](const auto& row){
            return t>=row.until&&current_stock_request(row);
        });
        deferred_stock_saves.erase(std::remove_if(deferred_stock_saves.begin(),deferred_stock_saves.end(),[&](const auto& row){
            return t>=row.until||!current_stock_request(row);
        }),deferred_stock_saves.end());
        if(expired)notify("Deferred common save expired without verification. Save again when the team is ready.",
            u8"Отложенное общее сохранение не подтверждено. Повторите сохранение, когда группа будет готова.");
        if(deferred_stock_saves.empty())return;
        if(r.managed_frozen||recovery_required()||checkpoints::travel_active()||native::ordinary_host_pending()){
            deferred_stock_saves.clear();return;
        }
        auto& row=deferred_stock_saves.front();
        if(t<row.next||!native::session_ready()||!engine()||Device.Paused()||native_checkpoint_inputs_blocked(false,true)||!native_custody_clear())return;
        const auto value=row.value;stock_save_replay=row.serial;row.next=t+500;
        struct EndReplay{~EndReplay(){stock_save_replay=0;}} end;
        NET_Packet packet;packet.w_begin(M_SAVE_GAME);packet.w_stringZ(value.slot.c_str());packet.w_u8(value.update?1:0);
        Level().Send(packet,net_flags(TRUE)); // only the previously verified actual local stock request, same basename
        if(stock_save_feedback(value.slot.c_str())){
            // The console's original game_saved UI was suppressed while
            // pending. Only this real verified deferred writer may produce
            // its actual same-scene save thumbnail and successful notice.
            if(MainMenu()&&FS.path_exist("$game_saves$")){
                string_path file{};const auto thumbnail=value.slot+".dds";
                FS.update_path(file,"$game_saves$",thumbnail.c_str());
                MainMenu()->Screenshot(IRender::SM_FOR_GAMESAVE,file);
            }
            notify("Deferred common save verified.",u8"Отложенное общее сохранение подтверждено.");
        }
    }catch(...){stock_save_replay=0;}
}
void finish_remote_host_save() noexcept{
    // Failed/early stock writer exit discards only this one-use candidate.
    // Audited detached bags and the previous immutable group remain intact.
    impl::r.remote_save.reset();impl::r.remote_packet_owner=false;impl::r.remote_packet_marked=false;
}
std::optional<std::array<std::uint8_t,32>> packet_writer_marker() noexcept{
    using namespace impl;
    try{
        if(!r.remote_packet_owner||r.remote_packet_marked||!r.remote_save||r.remote_save->late()||baseline_sequence==UINT32_MAX)return {};
        const auto& source=r.remote_save->source();const auto history=native_reader_world();const auto owner=host_writer_scope();
        if(history.scene!=source.world.scene_birth||history.load!=source.world.stock_load||!owner.valid()||
           owner.epoch!=source.world.epoch||owner.level!=source.key.level||!private_owner_retired())return {};
        // A private bag can legitimately change while every original ALife
        // byte (including time) is identical. Bind its new immutable group
        // to an independently distinct actual local stock writer edition,
        // never overwrite the existing key or force a different bag into it.
        std::array<std::uint8_t,32> bytes{'O','X','P','S',1,0,0,0};std::size_t p=8;
        for(auto v:{owner.epoch,std::uint64_t(baseline_sequence+1),source.key.receipt})
            for(unsigned n=0;n<8;++n)bytes[p++]=std::uint8_t(v>>(n*8));
        r.remote_packet_marked=true;return bytes;
    }catch(...){return {};}
}
// Only reached after the actual remote Registry owner frame unwound.
// A real new signed role request, independently verified absent profile,
// prepared stock kit and signed retry ACK are mandatory before selecting a
// fresh exclusive native writer. No old group/profile overwrite.
void try_remote_late_enrollment() noexcept{
    using namespace impl;
    static std::uint64_t next{};
    if(!native_guest_host_runtime::supplemental_remote_pending())return;
    try{
        const auto t=now();if(t<next)return;next=t+250;
        if(!menu_host_package_requested()||dropin_local::opt_in()||r.remote_packet_owner||r.late_writer||r.remote_save||remote_manual||
           pending_inventory::managed_requested()||pending_inventory::route_enabled()||native_checkpoint_inputs_blocked(false,true)||
           !native_custody_clear()||baseline_sequence==UINT32_MAX||!FS.path_exist("$game_saves$"))return;
        const auto both=host_package_proof();const auto owner=host_writer_scope();const auto history=native_reader_world();
        const auto transfer=host_package_directory();
        if(!both||!owner.valid()||owner.members.size()!=1||owner.actor!=0||!history.scene||!history.load||transfer.empty())return;
        const auto& package=both->package;
        const auto approved=remote_member_auth::members(remote_member_auth::Role::host,package.target,package.campaign,true);
        if(!approved)return;
        const personal::CheckpointKey key{package.base.level,package.base.receipt,package.base.byte_count};
        const auto group=personal::Store(transfer.parent_path()).load_closed_checkpoint(package.target,package.campaign,key,*approved);
        if(group.status!=personal::Status::restored||group.members.empty()||group.members.size()>=bootstrap::max_managed_guests)return;
        const auto generation=baseline_sequence+1;
        const remote_live_group_save::Source source{{package.target,package.world,package.campaign,transfer.parent_path(),history.scene,owner.epoch,owner.actor,history.load},key,group.members};
        auto trial=native_guest_host_runtime::capture_remote_late(source,generation);if(!trial)return;
        auto capture=remote_live_group_save::Capture::begin_late(source,owner,transfer,*approved,std::move(*trial));if(!capture)return;
        if(!(host_writer_scope()==owner)||!(native_reader_world()==history)||native_checkpoint_inputs_blocked(false,true)||!native_custody_clear())return;
        const std::string slot="oxrmp_cp_154_"+std::to_string(owner.epoch)+"_"+std::to_string(generation)+"_"+std::to_string(key.receipt);
        const auto* path=FS.get_path("$game_saves$")->m_Path;
        if(!checkpoint_file::valid_slot(slot)||!path||std::strlen(path)+slot.size()+5+std::strlen(SAVE_EXTENSION)>=sizeof(string_path))return;
        // Synchronous real inverse: detach the trial kit without enrolling
        // its stock actor; retain every existing audited private Handoff.
        native::fence_dropin_base();
        const auto retired=native_guest_host_runtime::detached_remote_checkpoint(source);
        if(!private_owner_retired()||!(native_reader_world()==history)||!retired||!capture->current(host_writer_scope(),transfer,*retired))return;
        remote_save_retry=RemoteSaveRetry{package,both->proof,source,*retired}; // exact already detached old enrolled group only
        r.remote_save.emplace(std::move(*capture));r.late_writer.emplace(Runtime::LateWriter{slot,generation,key.receipt});r.rejoin_writing=true;
        host_save_started();
        const bool wrote=const_cast<CALifeSimulator*>(ai().get_alife())->oxrmp_checkpoint(slot.c_str(),true);
        const bool entered=r.late_writer&&r.late_writer->entered&&r.late_writer->marked;
        if(wrote&&entered)host_save_completed();else personal_checkpoint_native::finish(false);
        const bool published=r.package&&r.package->base.generation==generation;
        r.rejoin_writing=false;r.late_writer.reset();r.remote_save.reset();
        if(published)notify("New guest enrolled in a verified common checkpoint. Reconnecting the party.",u8"Новый участник добавлен в проверенное общее сохранение. Переподключение команды.");
        else notify("Late join was not sealed. Previous shared checkpoint preserved.",u8"Позднее подключение не подтверждено. Предыдущее общее сохранение сохранено.");
    }catch(...){personal_checkpoint_native::finish(false);r.rejoin_writing=false;r.late_writer.reset();r.remote_save.reset();}
}
std::optional<std::array<std::uint8_t,24>> late_writer_marker() noexcept{
    using namespace impl;
    // Distinct immutable stock bytes even if no game-time changed between
    // two saves. This optional non-executable root chunk is emitted only by
    // the already entered actual local supplemental writer, never from wire.
    if(!r.late_writer||!r.late_writer->entered||r.late_writer->marked||!r.remote_save||!r.remote_save->late())return {};
    r.late_writer->marked=true;std::array<std::uint8_t,24> b{'O','X','L','N',1,0,0,0};
    std::size_t p=8;for(auto v:{std::uint64_t(r.late_writer->generation),r.late_writer->prior})for(unsigned n=0;n<8;++n)b[p++]=std::uint8_t(v>>(8*n));
    return b;
}
void host_save_started() noexcept {
    using namespace impl;
    menu_continue.reset(); // actual manual/common writer wins over pending cold export
    r.menu_loaded_group.reset(); // a previous failed writer cannot lend its one-use capture
    cold_load.reset(); // the actual manual writer wins; no duplicate cold export
    if((r.managed_frozen||typed_story_unsafe())&&native::is_host())return; // preserve the previously verified recovery group
    if(host_package_requested()&&native::is_host()){
        if(!observer_recovery.fenced())observer_recovery.clear();
        // Capture the complete private custody set before invalidating the old
        // pending observer links. The stock save still runs; no new local join
        // package may publish unless that exact group can be sealed afterward.
        const bool provider=pending_inventory::prepare_save_provider();
        personal_checkpoint_native::begin(!provider||native_write_blocked()||!native_custody_clear());
        fence_local();r.baseline.clear();
        // Exact dormant recovery only after the actual source reader and
        // owner have been established. A normal live provider retains its
        // own capture and can never be replaced by this saved-group lane.
        if(menu_host_package_requested()&&!r.remote_save&&personal_checkpoint_native::unused_for_closed_group()){
            try{if(const auto scope=menu_loaded_group_scope())
                if(!menu_host_route::no_private_members(scope->transfer)){
                    auto capture=menu_host_loaded_group::Capture::begin(*scope);
                    if(capture)r.menu_loaded_group=std::make_unique<menu_host_loaded_group::Capture>(std::move(*capture));
                }}catch(...){}
        }
    }
}
void host_save_failed() noexcept {
    using namespace impl;
    if(!native::is_host()||!native::shared_campaign())return;
    personal_checkpoint_native::finish(false);
    r.incoming.reset();r.baseline.clear();fence_local();
    if(remote_death_mode()&&local_stock_save){
        const auto& request=local_stock_save->request;stock_save_result=StockSaveFeedback{request.value.slot,request.history,false,request.serial};
        notify("Common save failed; previous verified checkpoint retained.",u8"Не удалось сохранить общую точку. Предыдущее подтверждённое сохранение сохранено.");
    }
}
void reject_native_create_fallback() noexcept{impl::menu_new_game.reset();(void)menu_session::take_native_create_entry();}
bool reject_native_continue_fallback() noexcept{
    const bool explicit_intent=menu_session::take_native_continue_entry();
    const bool requested=explicit_intent||impl::menu_continue_reading||impl::menu_continue.has_value();
    impl::menu_continue_reading=false;impl::menu_continue.reset();return requested;
}
void local_lineage_new_game() noexcept {
    impl::cancelled_cross_reply.reset();
    impl::remote_save_retry.reset();impl::deferred_stock_saves.clear();impl::stock_save_result.reset(); // actual stock new-game replaces the local custody namespace
    impl::menu_continue_reading=false;impl::menu_continue.reset();(void)menu_session::take_native_continue_entry();
    impl::menu_new_game.reset();
    if(menu_session::take_native_create_entry()&&!dropin_local::opt_in()&&CallOfPripyatMode){
        const auto before=impl::native_reader_world();
        if(before.scene)impl::menu_new_game=impl::MenuNewGame{before,{}};
    }
    impl::cancel_remote_manual();
    managed_guest_attribution::new_native_game(); // actual stock new-game entry, never a transport reset
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    typed_stock_quest::native::dynamic_reward_new_game();
#endif
    ground_native::reset_stock_world();
    private_route_native::abandon_arrival_input(); // actual new game cancels the value-only departure intent
    pending_inventory::native_shutdown();
    if(impl::observer_recovery.requires_pinned())impl::observer_recovery.invalidate();
    else{impl::observer_recovery.clear();impl::observer_actor_until=0;}
    impl::r.rejoin.reset();impl::r.manual_rejoin.reset();impl::r.rejoin_writing=false;impl::r.rejoin_until=0;
    manual_cross_load_cancel();impl::cold_load.reset();
    impl::private_loaded.clear();impl::loaded_registry_bad=false;impl::loaded_lineage={dropin_lineage::Kind::unmarked,{}};
}
void local_lineage_new_game_completed() noexcept{
    using namespace impl;
    if(!menu_new_game)return;
    const auto history=native_reader_world();
    if(!menu_host_package_requested()||loaded_lineage.kind!=dropin_lineage::Kind::unmarked||
       !history.load||history.scene!=menu_new_game->before.scene||history.load<=menu_new_game->before.load){menu_new_game.reset();return;}
    menu_new_game->complete=history;menu_new_game->deadline=now()+managed_rejoin_timing::native_load_ms+managed_rejoin_timing::host_export_ms;
}
void local_lineage_loaded(const void* bytes,std::size_t n,bool exact_registry) noexcept {
    // No disk or network call while stock ALife restores objects. This is a label,
    // NOT evidence that a guest has loaded/applied the correct world or gear.
    // A normal title/solo stock load may precede the explicit Host menu.
    // Retain its inert local marker and actual registry result now; no
    // private directory claim, network publication or solo save write.
    impl::loaded_lineage=CallOfPripyatMode?dropin_lineage::inspect(bytes,n):dropin_lineage::State{};
    impl::loaded_registry_bad=impl::loaded_lineage.kind==dropin_lineage::Kind::marked&&!exact_registry;
    if(impl::loaded_registry_bad)Msg("! OXRMP: actual native ALife registry does not match marked save; shared rejoin and new shared writes fenced");
    managed_guest_attribution::stage_loaded(bytes,n); // parse the very same decompressed native reader, inert until loaded graph
}
bool managed_attribution_load_completed() noexcept {
    using namespace impl;
    try{
        std::optional<managed_guest_attribution::Context> actual;
        if(!loaded_registry_bad&&loaded_lineage.kind==dropin_lineage::Kind::marked){
            const auto world=campaign_world::capture();
            // Actual stock reader history can be retained inert while Solo;
            // later Host still requires its independently resolved private
            // namespace. Existing selected host modes require it now.
            if(world.valid()){
                if(!host_package_requested())actual=managed_guest_attribution::Context{world,loaded_lineage.id};
                else if(const auto marked=dropin_local::marker(host_package_directory());marked&&*marked==loaded_lineage.id)
                    actual=managed_guest_attribution::Context{world,loaded_lineage.id};
            }
        }
        const bool ok=managed_guest_attribution::complete_native_load(actual);
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        if(ok&&actual)typed_stock_quest::native::dynamic_reward_verified_load(actual->campaign,actual->world,managed_scripted_emission::native_load_serial());
#endif
        return ok;
    }catch(...){return managed_guest_attribution::complete_native_load({});}
}
std::optional<managed_guest_attribution::Bytes> managed_attribution_for_write(const std::optional<dropin_lineage::Payload>& lineage) noexcept {
    using namespace impl;
    try{
        if(!native::is_host()||!native::shared_campaign())return managed_guest_attribution::Bytes{};
        std::optional<managed_guest_attribution::Context> actual;
        if(lineage&&loaded_lineage.kind==dropin_lineage::Kind::marked&&*lineage==dropin_lineage::encode(loaded_lineage.id)){
            const auto world=campaign_world::capture();if(world.valid())actual=managed_guest_attribution::Context{world,loaded_lineage.id};
        }
        return managed_guest_attribution::ledger().writer(actual);
    }catch(...){return {};}
}
std::optional<dropin_lineage::Payload> local_lineage_for_write(bool may_enroll) noexcept{
    using namespace impl;
    try{
        if(loaded_registry_bad||!native::shared_campaign()||!native::is_host()||!host_package_requested())return {};
        const bool first=may_enroll&&bind()&&host_context().valid();
        if(menu_host_package_requested()&&!dropin_local::opt_in()){
            // A standalone menu host claims only the canonical stock writer
            // of a new or explicitly loaded campaign. No ordinary Ready
            // guest, imported candidate, filename, or remote claim may pick
            // or seed its private identity.
            if(!native::sync_members().empty())return {};
            if(loaded_lineage.kind==dropin_lineage::Kind::marked){
                const auto exact=host_package_directory();
                if(exact.empty()||dropin_local::marker(exact)!=loaded_lineage.id||!host_epoch_current(exact,campaign_world::capture()))return {};
                return dropin_lineage::encode(loaded_lineage.id);
            }
            if(!first||loaded_lineage.kind!=dropin_lineage::Kind::unmarked)return {};
            const auto world=campaign_world::capture();const auto* label=menu_session::launch_value("OXRMP_MANIFEST");
            if(!label||!party_profile::label_ok(label)||native::campaign_manifest()!=party_profile::manifest(world,label))return {};
            const char* allocation_failure=nullptr;
            const auto allocated=remote_host_campaign::create(directory(),world,label,&allocation_failure);
            if(!allocated){report_save_gate(allocation_failure?allocation_failure:"lineage/private Windows campaign directory");return {};}
            // The marker becomes the current native lineage only when
            // BOTH the actual fresh private namespace claim AND its exact
            // running first host epoch have committed. A failed provisional
            // reservation must not strand the playable unmarked world.
            std::unique_ptr<host_epoch::Owner> provisional;
            const auto id=dropin_lineage::bind(loaded_lineage,allocated->campaign,true,[&]{
                if(!dropin_local::claim(allocated->transfer,allocated->campaign))return false;
                provisional=host_epoch::Owner::acquire({allocated->transfer,allocated->campaign,world,native::campaign_manifest()});
                if(!provisional||!provisional->issue_initial(native::connection_epoch())||
                   !native::witness_initial_host_connection_epoch(native::connection_epoch()))return false;
                return true;
            });
            if(!id){report_save_gate("lineage/private claim or durable epoch");return {};} // no active lineage was changed; provisional unpublished namespace may remain inert
            // Keep the issued exclusive owner immediately after successful
            // binding; any subsequent stock write failure can retry the same
            // actual marked world instead of requiring a nonexistent reader.
            host_epoch_owner=std::move(provisional);
            if(host_package_directory()!=allocated->transfer)return {};
            return dropin_lineage::encode(*id);
        }
        const auto dir=dropin_local::configured();
        if(dir.empty()||!dropin_local::io::separate_candidate(dir,directory()))return {};
        auto campaign=first?dropin_local::initialize(dir):dropin_local::marker(dir);
        if(!campaign)return {};
        if(loaded_lineage.kind==dropin_lineage::Kind::marked&&!dropin_local::seeded(dir))return {};
        const auto id=dropin_lineage::bind(loaded_lineage,*campaign,first,[&]{return dropin_local::claim(dir,*campaign);});
        if(!id)return {};
        return dropin_lineage::encode(*id);
    }catch(...){return {};}
}
namespace impl {
std::optional<dropin_local::Manifest> package_current(bool live_read=false,const std::filesystem::path* expected_directory=nullptr) noexcept{
    try{
        if(!r.package||!host_package_requested())return {};
        // This is the actual current protected directory resolution, not
        // a caller's cached path. Check its equality before accepting the
        // exact immutable manifest and native writer proof below.
        const auto directory=host_package_directory();
        if(directory.empty()||(expected_directory&&directory!=*expected_directory)||
           loaded_lineage.kind!=dropin_lineage::Kind::marked||loaded_lineage.id!=r.package->campaign||
           !dropin_local::seeded_exact(directory,r.package->campaign))return {};
        if(menu_host_package_requested()&&!dropin_local::opt_in()&&(!native::session_ready()||!native::sync_members().empty()))return {};
        const auto ctx=host_context(live_read);
        if(menu_host_package_requested()&&!dropin_local::opt_in()&&!host_epoch_current(directory,ctx.world))return {};
        if(!ctx.valid()||r.package->base.epoch!=ctx.epoch||r.package->base.level!=ctx.level||!(r.package->world==ctx.world))return {};
        return r.package; // only the network-ready candidate; not an acknowledgment of guest state
    }catch(...){return {};}
}
save_world_witness::Scope read_writer_scope(bool live_read=false) noexcept{
    try{
        if(!owner_epoch||!host_package_requested()||owner_epoch!=native::connection_epoch())return {};
        const auto ctx=host_context(live_read);if(!ctx.valid()||owner_epoch!=ctx.epoch)return {};
        auto peers=native::sync_members(); // ready guests only, sorted; host excluded by this API
        if(peers.size()>7||(menu_host_package_requested()&&!dropin_local::opt_in()&&!peers.empty()))return {};
        peers.insert(peers.begin(),1);
        return {ctx.world,ctx.epoch,ctx.level,g_actor->ID(),std::move(peers)};
    }catch(...){return {};}
}
}
std::optional<dropin_local::Manifest> host_local_package() noexcept{return impl::package_current();}
save_world_witness::Scope host_writer_scope() noexcept{return impl::read_writer_scope();}
bool arrival_owner_frame() noexcept{
    using namespace impl;
    return owner_epoch&&owner_epoch==native::connection_epoch()&&owner_epoch==r.epoch&&native::is_host()&&native::shared_campaign()&&
        (dropin_local::opt_in()||menu_host_marked());
}
std::optional<HostPackageProof> host_package_proof() noexcept{
    using namespace impl;
    try{
        const auto m=host_local_package();
        if(!m|| !r.proof||!r.proof->data||!(m->base==r.proof->base)||m->campaign!=r.proof->campaign||
            !(r.proof->data->party==host_writer_scope()))return {};
        return HostPackageProof{*m,*r.proof}; // one actual marker read; not an install receipt
    }catch(...){return {};}
}
bool host_source_admission_idle() noexcept{return impl::safe_save();}
std::optional<HostPackageProof> host_live_package_proof(const std::filesystem::path* expected_directory) noexcept{
    using namespace impl;
    try{
        if(!menu_host_package_requested()||dropin_local::opt_in())return {};
        const auto p=package_current(true,expected_directory);const auto owner=read_writer_scope(true);
        if(!p||!owner.valid()||owner.members!=std::vector<std::uint64_t>{1}||owner.actor!=0||!r.proof||!r.proof->data||
           !(p->base==r.proof->base)||p->campaign!=r.proof->campaign||!(r.proof->data->party==owner))return {};
        return HostPackageProof{*p,*r.proof};
    }catch(...){return {};}
}
// Only the already verified idle listener may avoid rereading its
// protected directories between periodic exact checks. This is not a
// storage/credential or admission proof. A changed native writer, scene,
// lineage or scope immediately withdraws the cached idle observation.
bool host_live_package_memory_current(const dropin_local::Manifest& exact,const std::filesystem::path& directory) noexcept{
    using namespace impl;
    try{
        if(directory.empty()||!menu_host_package_requested()||dropin_local::opt_in()||loaded_registry_bad||
           loaded_lineage.kind!=dropin_lineage::Kind::marked||loaded_lineage.id!=exact.campaign||
           !r.package||!dropin_local::same(*r.package,exact)||!native::session_ready()||
           !native::sync_members().empty())return false;
        const auto owner=read_writer_scope(true);
        return owner.valid()&&owner.members==std::vector<std::uint64_t>{1}&&owner.actor==0&&
            exact.base.epoch==owner.epoch&&exact.base.level==owner.level&&exact.world==owner.world&&
            host_epoch_current(directory,owner.world)&&r.proof&&r.proof->data&&
            exact.base==r.proof->base&&exact.campaign==r.proof->campaign&&r.proof->data->party==owner;
    }catch(...){return false;}
}
// Only an actual host listener failure on the same live marked stock
// reader may reopen that immutable writer. Any ordinary native checkpoint
// or route boundary requires a NEW writer. No candidate supplied by a peer
// and no unverified save path can create this process-local reader witness.
std::optional<pending_inventory::ReaderWorld> host_listener_outage_reader(const dropin_local::Manifest& exact) noexcept{
    using namespace impl;
    try{
        if(!menu_host_package_requested()||dropin_local::opt_in()||r.remote_packet_owner||r.remote_save||r.late_writer||r.first_writer||
           r.continue_writer||r.menu_loaded_group||remote_manual||remote_save_retry||r.rejoin||r.manual_rejoin||r.rejoin_writing||
           local_stock_save||!deferred_stock_saves.empty()||native_checkpoint_inputs_blocked(false,true)||!native_custody_clear())return {};
        const auto* sim=g_ai_space?ai().get_alife():nullptr;
        if(!sim||sim->OXRMP_ChangingLevel())return {}; // original stock departure, not an outage
        const auto both=host_live_package_proof();const auto history=native_reader_world();
        if(!both||!both->proof.data||!remote_live_group_save::same_listener_reader(exact,history,both->package,history))return {};
        return history;
    }catch(...){return {};}
}
bool host_listener_reopen_current(const dropin_local::Manifest& exact,pending_inventory::ReaderWorld before,
        const std::vector<personal::Guid>& approved) noexcept{
    using namespace impl;
    try{
        const auto current=host_listener_outage_reader(exact);
        if(!current||!(before==*current)||!safe_save()||native_write_blocked()||!private_owner_retired()||
           native_guest_host_runtime::remote_manual_load_required()||!native::remote_load_no_guests())return false;
        const auto transfer=host_package_directory();const auto owner=read_writer_scope(true);
        if(!owner.valid()||owner.members!=std::vector<std::uint64_t>{1}||owner.actor!=0||owner.epoch!=exact.base.epoch||
           owner.level!=exact.base.level||!(owner.world==exact.world)||!dropin_local::io::separate(transfer,directory()))return false;
        // Retry only already exported durable identities. A protected
        // roster readback must match the complete local vault (unused fresh
        // invitations were revoked by the old listener's exact inverse).
        const auto roster=remote_member_auth::members(remote_member_auth::Role::host,exact.target,exact.campaign,true);
        if(!roster||approved.empty()||*roster!=approved||approved.size()>bootstrap::max_managed_guests)return false;
        const personal::CheckpointKey key{exact.base.level,exact.base.receipt,exact.base.byte_count};
        const auto group=personal::Store(transfer.parent_path()).load_closed_checkpoint(exact.target,exact.campaign,key,approved);
        if(group.status!=personal::Status::restored||group.members.empty())return false; // no inferred starter/unenrolled namespace
        const remote_live_group_save::Source source{{exact.target,exact.world,exact.campaign,transfer.parent_path(),before.scene,
            owner.epoch,owner.actor,before.load},key,group.members};
        // The actual native Registry inverse retained each live member's
        // final complete independent physical state, and faulted on any
        // uncertain partial capture. A missing socket alone cannot recreate
        // an old bag. Existing absent rows remain original; no profile is
        // written or consumed here. The real next actor admission repeats
        // exact durable/profile and detached Handoff verification.
        const auto detached=native_guest_host_runtime::detached_remote_checkpoint(source);
        if(!detached||!remote_live_group_save::merge(source,*detached))return false;
        auto& first=remote_live_group_save::first_bank();std::size_t preserved=0;
        for(const auto& row:group.members)if(first.contains(row.key)){
            const managed_supply::Source durable{exact.target,exact.campaign,key,row,
                group.members.size()>1?group.members:pending_inventory::Members{}};
            if(!first.ready(durable,before.load))return false;
            ++preserved;
        }
        if(preserved!=first.size())return false; // never regenerate or drop an existing one-shot first receipt
        const auto fresh=host_listener_outage_reader(exact);
        return fresh&&before==*fresh&&read_writer_scope(true)==owner&&private_owner_retired()&&native::remote_load_no_guests()&&
            !native_write_blocked()&&native_custody_clear();
    }catch(...){return false;}
}
bool host_cancelled_route_pending(const dropin_local::Manifest& actual) noexcept{
    try{return impl::cancelled_remote_route&&impl::cancelled_remote_route->exact&&
        dropin_local::same(impl::cancelled_remote_route->package,actual);}catch(...){return false;}
}
bool host_cancelled_route_reopen_current(const dropin_local::Manifest& actual,
        const std::vector<personal::Guid>& approved) noexcept{
    using namespace impl;
    try{
        if(!cancelled_remote_route||!cancelled_remote_route->exact||
           !dropin_local::same(cancelled_remote_route->package,actual))return false;
        const auto& route=*cancelled_remote_route->exact;
        const pending_inventory::ReaderWorld before{route.source().world.scene_birth,route.source().world.stock_load};
        // Reuse every actual host/no-roles/first receipt/archive and local
        // source guard of the same-reader listener path, then additionally
        // verify the route's *pre-retirement* image for every enrolled row.
        if(!host_listener_reopen_current(actual,before,approved))return false;
        const auto transfer=host_package_directory();
        const auto owner=read_writer_scope(true);
        const auto group=personal::Store(transfer.parent_path()).load_closed_checkpoint(actual.target,actual.campaign,route.source().key,approved);
        const auto detached=native_guest_host_runtime::detached_remote_checkpoint(route.source());
        return group.status==personal::Status::restored&&detached&&
            route.cancelled_source_current(cancelled_remote_route->package,actual,native_reader_world(),owner,transfer,approved,group.members,*detached);
    }catch(...){return false;}
}
// A successful new attachment (or explicit stop) retires only this volatile
// retry witness. Its already audited Handoffs are consumed solely by the
// normal independent native actor admission, not by opening a socket.
void forget_cancelled_remote_route() noexcept{impl::cancelled_remote_route.reset();}
std::optional<save_world_witness::Proof> host_world_proof() noexcept{
    try{
        const auto both=host_package_proof();
        return both?std::optional<save_world_witness::Proof>(both->proof):std::nullopt;
    }catch(...){return {};}
}
std::optional<pending_inventory::LoadedCheckpoint> host_loaded_checkpoint() noexcept{
    using namespace impl;
    try{
        const auto live=host_writer_scope();if(loaded_registry_bad||!live.valid()||live.members.size()!=1)return {};
        const auto* sim=ai().get_alife();const auto* actor=sim?sim->graph().actor():nullptr;
        if(!actor||!actor->m_bALifeControl||actor->ID!=live.actor||sim->objects().object(actor->ID,true)!=actor)return {};
        return private_loaded.current(loaded_lineage,live.world,live.level,live.actor,native_reader_world());
    }catch(...){return {};}
}
namespace impl {
void remember_cancelled_remote_route(std::unique_ptr<remote_live_group_save::Travel> exact)noexcept{
    try{
        cancelled_remote_route.reset();
        const auto* sim=g_ai_space?ai().get_alife():nullptr;
        if(!sim||sim->OXRMP_ChangingLevel()||!exact||!r.package||!r.proof||!r.proof->data||!(r.proof->base==r.package->base)||
           !exact->source_reader_current(native_reader_world())||!private_owner_retired())return;
        // The actual freeze may still be set while cancel_before_writer()
        // runs, and the guide may still be talking. Neither invalidates an
        // already proven detached value capture. No socket admission here:
        // the fresh listener rechecks remote_load_no_guests after thaw.

        const auto& source=exact->source();
        if(r.package->campaign!=source.world.campaign||!(r.package->world==source.world.world)||
           r.package->base.epoch!=source.world.epoch||r.package->base.level!=source.key.level||
           r.package->base.receipt!=source.key.receipt||r.package->base.byte_count!=source.key.byte_count)return;
        // The caller has observed no entry into native change_level. Keep
        // only its real old immutable source and already checked inverse;
        // actual idle reader, disk, roster and Handoffs are rechecked later.
        cancelled_remote_route.emplace(CancelledRemoteRoute{*r.package,std::move(exact)});
    }catch(...){cancelled_remote_route.reset();}
}
std::unique_ptr<remote_live_group_save::Travel> capture_remote_travel(const std::string& target,std::uint64_t nonce,
    std::uint64_t changer,std::uint32_t transaction)noexcept{
    try{
        if(!nonce||!changer||!transaction||remote_manual||r.remote_packet_owner||r.remote_save||r.late_writer||
           pending_inventory::managed_requested()||pending_inventory::route_enabled()||native_travel_preflight_blocked()||
           !native_custody_clear()||checkpoints::travel_active()||!native::companion_authority().open()||
           !Level().Server||!g_actor||g_actor->ID()!=0)return {};
        const auto* sim=g_ai_space?ai().get_alife():nullptr;
        if(!sim||sim->OXRMP_ChangingLevel())return {}; // do not retire a second group during a real native departure
        const auto both=host_live_package_proof();const auto history=native_reader_world();const auto owner=read_writer_scope(true);
        const auto transfer=host_package_directory();
        if(!both||!owner.valid()||!history.scene||!history.load||!dropin_local::io::separate(transfer,directory()))return {};
        const auto& package=both->package;
        auto destination=package.target;destination.adapter="openxray16:"+target;
        if(!bootstrap::compatible_world(destination,package.target)||campaign_level_id(destination.adapter)==owner.level)return {};
        const auto* story=ai().alife().graph().actor();auto& host=*Level().Server;const auto* local=host.GetServerClient();
        if(!story||!stock_story_actor_identity::exact(*g_actor,*story)||!local||
           !local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||story->owner!=local||story->owner->owner!=story||
           !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||story->ID!=0||
           Level().Objects.net_Find(0)!=g_actor||host.ID_to_entity(0)!=story||ai().alife().objects().object(0,true)!=story)return {};
        // An absent newly enrolled player may keep the already issued
        // unused first trial through travel, but only Capture's exact
        // immutable unchanged row and the real destination reader can
        // forward it. Never synthesize one from a restored starter row.
        remote_live_group_save::first_bank().discard_older(history.load);
        const auto approved=remote_member_auth::members(remote_member_auth::Role::host,package.target,package.campaign,true);
        const personal::CheckpointKey key{package.base.level,package.base.receipt,package.base.byte_count};
        if(!approved)return {};
        const auto group=personal::Store(transfer.parent_path()).load_closed_checkpoint(package.target,package.campaign,key,*approved);
        if(group.status!=personal::Status::restored||group.members.empty())return {};
        const remote_live_group_save::Source source{{package.target,package.world,package.campaign,transfer.parent_path(),history.scene,owner.epoch,owner.actor,history.load},key,group.members};
        auto images=native_guest_host_runtime::capture_remote_checkpoint(source);if(!images)return {};
        auto capture=remote_live_group_save::Capture::begin(source,owner,transfer,*approved,std::move(*images));if(!capture)return {};
        if(!(read_writer_scope(true)==owner)||!(native_reader_world()==history)||native_travel_preflight_blocked()||!native_custody_clear())return {};
        // Real inverse while the original roles and exact bags still exist.
        // Leave the prior immutable package available for source recovery if
        // stock departure is rejected. No new destination until its writer.
        native::fence_dropin_base();
        const auto retired=native_guest_host_runtime::detached_remote_checkpoint(source);
        if(!private_owner_retired()||!(native_reader_world()==history)||!retired||!capture->current(read_writer_scope(true),transfer,*retired))return {};
        cancelled_remote_route.reset();
        return std::make_unique<remote_live_group_save::Travel>(std::move(*capture),std::move(destination),nonce,changer,transaction);
    }catch(...){return {};}
}
}
namespace {
// No active OR voter, *and* no pending/retiring native owner, local stock
// participant/client or incomplete physical transport socket. Existing
// private member profiles may be dormant; absence alone is not consent
// from a guest and must never manufacture a zero-member network ballot.
bool sole_remote_manual_current()noexcept{
    return menu_host_marked()&&!dropin_local::opt_in()&&!native_guest_host_runtime::remote_manual_load_required()&&
        impl::private_owner_retired()&&native::remote_load_no_guests();
}
}
bool manual_remote_load_server_blocked() noexcept{
    if(impl::remote_manual)return true;
    if(!menu_host_package_requested()||!native::is_host()||!native::shared_campaign())return false;
    if(native_guest_host_runtime::remote_manual_load_required())return true;
    if(!menu_host_marked()||dropin_local::opt_in())return false;
    // Existing enrolled personal namespace cannot vanish simply because
    // all its owners are disconnected. Unknown/inaccessible namespace is
    // also not pristine. Initial unbound/host-only stock play is unchanged.
    const auto transfer=host_package_directory();
    return transfer.empty()||!menu_host_route::no_private_members(transfer);
}
bool manual_remote_load_requested(const char* local_slot) noexcept{
    using namespace impl;
    if(!manual_remote_load_server_blocked())return false; // original solo/pristine host remains
    try{
        if(cancelled_cross_reply&&!(cancelled_cross_reply->history==native_reader_world()))cancelled_cross_reply.reset();
        if(cancelled_cross_reply){notify("Wait for the cancelled stock load response.",u8"Дождитесь ответа отменённой загрузки.");return true;}
        if(remote_manual){notify("A common-load request is already pending.",u8"Запрос общей загрузки уже выполняется.");return true;}
        const bool sole_host=!native_guest_host_runtime::remote_manual_load_required();
        if(sole_host&&!sole_remote_manual_current()){
            notify("Wait for pending or departing players before loading.",u8"Дождитесь завершения подключения или выхода участников перед загрузкой.");return true;
        }
        if(!local_slot||!remote_manual_load::local_slot_ok(local_slot)||!FS.path_exist("$game_saves$")||
           !FS.get_path("$game_saves$")->m_Path||std::strlen(FS.get_path("$game_saves$")->m_Path)+std::strlen(local_slot)+5+std::strlen(SAVE_EXTENSION)>=sizeof(string_path)||
           native_checkpoint_inputs_blocked(false,true)||!native_custody_clear()||
           remote_vote_serial>=UINT32_MAX)return true;
        const auto source=host_local_package();const auto proof=host_world_proof();const auto owner=host_writer_scope();
        const auto history=native_reader_world();const auto transfer=host_package_directory();
        if(!source||!proof||!owner.valid()||!history.scene||!history.load||transfer.empty())return true;
        string_path stock_file;CSavedGameWrapper::saved_game_full_name(local_slot,stock_file,SAVE_EXTENSION);
        convert_path_separators(stock_file);
        auto target=remote_manual_load::Target::select(*source,transfer,directory(),std::filesystem::path(stock_file),local_slot);
        if(!target){notify("Select a verified common campaign save.",u8"Выберите подтверждённое общее сохранение кампании.");return true;}
        if(!target->current(true))return true;
        CSavedGameWrapper wrapper(local_slot);const auto* target_map=remote_native_load_vote::stock_map(target->key().level);
        if(!target_map||!wrapper.level_name()||std::strcmp(wrapper.level_name(),target_map))return true;
        if(!(host_writer_scope()==owner)||!(native_reader_world()==history)||native_checkpoint_inputs_blocked(false,true))return true;
        const auto ticket=remote_vote_tag|++remote_vote_serial;
        const auto target_base=target->package().base;
        remote_manual.emplace(std::move(*target),*source,owner,history,ticket,now(),sole_host);
        if(sole_host){
            // Actual local selection is the only present player's consent.
            // Queue immediately like ordinary stock Load, even if the
            // no-guest Main Menu is still paused. Every later native boundary
            // independently rechecks absence before touching the world.
            if(!sole_remote_manual_current()||!remote_manual->queue(now())){cancel_remote_manual();return true;}
            Engine.Event.Defer("Game:QuickLoad",size_t(xr_strdup(remote_manual->target().slot().c_str())),remote_manual->ticket());
            notify("Loading verified common save; absent profiles are retained.",u8"Загрузка проверенного общего сохранения. Профили отсутствующих участников сохранены.");return true;
        }
        if(!native::begin_remote_load_vote(target_base,ticket,remote_manual->pin())){
            cancel_remote_manual();notify("Common-load vote unavailable: wait until every active guest is ready.",u8"Голосование недоступно: дождитесь готовности всех участников.");return true;
        }
        notify("Common-load vote started. All active players must agree.",u8"Начато голосование за загрузку. Требуется согласие всех активных игроков.");
    }catch(...){cancel_remote_manual();}
    return true; // never send an ordinary stock M_LOAD_GAME while vote pending/refused
}
namespace {
bool authorize_remote_manual_event(const char* local_slot,std::uint64_t event,bool cross) noexcept{
    using namespace impl;
    if(tagged(event))return !remote_vote_event(event); // separate existing automatic death/rescue validation below
    if(!remote_vote_event(event))return !manual_remote_load_server_blocked();
    try{
        const auto source=host_local_package();const auto owner=host_writer_scope();
        const auto history=native_reader_world();
        if(!remote_manual||remote_manual->crosses()!=cross||!source||!remote_manual->same_source(*source,owner,history)||
           native_checkpoint_inputs_blocked(false,true)||!native_custody_clear()){
            cancel_remote_manual();return false;
        }
        // Preflight the actual current native bodies/condition/effect queues
        // for safe inverse, not to write their discarded unsaved state over
        // the explicitly chosen historical common save.
        const auto transfer=host_package_directory();
        const auto approved=remote_member_auth::members(remote_member_auth::Role::host,source->target,source->campaign,true);
        const personal::CheckpointKey current{source->base.level,source->base.receipt,source->base.byte_count};
        if(!approved||transfer.empty()){cancel_remote_manual();return false;}
        const auto group=personal::Store(transfer.parent_path()).load_closed_checkpoint(source->target,source->campaign,current,*approved);
        if(group.status!=personal::Status::restored){cancel_remote_manual();return false;}
        const remote_live_group_save::Source live{{source->target,source->world,source->campaign,transfer.parent_path(),history.scene,owner.epoch,owner.actor,history.load},current,group.members};
        if(!native_guest_host_runtime::capture_remote_checkpoint(live)||native_checkpoint_inputs_blocked(false,true)||!native_custody_clear()||
           !remote_manual->authorize(local_slot,event,now())||
           (remote_manual->sole_host()? !sole_remote_manual_current():!native::consume_remote_load_vote(remote_manual->target().package().base,event))){
            cancel_remote_manual();return false;
        }
        return true; // existing exact native inverse and stock QuickLoad or cross-map dispatch follow
    }catch(...){cancel_remote_manual();return false;}
}
}
// One exact deferred local stock owner event. Cross-map selection never
// enters the same-map QuickLoad body in GamePersistent.
bool manual_remote_cross_event(const char* slot,std::uint64_t event)noexcept{
    using namespace impl;
    if(!remote_vote_event(event)||!remote_manual||!remote_manual->crosses())return false;
    try{
        if(!psNET_direct_connect||!slot||!authorize_remote_manual_event(slot,event,true)||
           !remote_manual->dispatch_options(Level().m_caServerOptions.c_str())){
            cancel_remote_manual();return true;
        }
        NET_Packet packet;packet.w_begin(M_LOAD_GAME);packet.w_stringZ(slot);
        remote_manual->sending();
        Level().Send(packet,net_flags(TRUE));
        if(!remote_manual||!remote_manual->dispatched(now()))cancel_remote_manual();
    }catch(...){cancel_remote_manual();}
    return true; // consume the deferred event, never fall through to stock QuickLoad
}
bool manual_remote_load_event(const char* local_slot,std::uint64_t event)noexcept{
    return authorize_remote_manual_event(local_slot,event,false);
}
bool manual_remote_load_native_allowed() noexcept{
    // Existing already pinned automatic death/recovery authority remains
    // separate and is never made to wait for a manual vote.
    return impl::observer_recovery.requires_pinned()||(impl::r.authorized&&impl::r.ticket)||
        !manual_remote_load_server_blocked()||(impl::remote_manual&&impl::remote_manual->pinned());
}
bool host_pinned_load_input_ok() noexcept{
    return (!impl::observer_recovery.requires_pinned()||impl::observer_recovery.input_consumed())&&
        (!impl::remote_manual||impl::remote_manual->input_ok());
}
// Only the actual untagged Local QuickLoad handler initiates this request.
// A configured managed host may intentionally rewind an older shared save;
// don't inspect or carry the guest's unsaved ruck from the discarded world.
void manual_load_requested(const char* local_slot) noexcept {
    using namespace impl;
    r.manual_rejoin.reset();cross_load.reset();cross_dispatch_tag=0;cold_load.reset();
    try{
        if(!pending_inventory::managed_requested()||!dropin_local::opt_in()||loaded_lineage.kind!=dropin_lineage::Kind::marked||
           observer_recovery.requires_pinned()||!native::is_host()||!native::shared_campaign())return;
        const auto ctx=observer_context();
        if(ctx&&private_owner_retired()&&dropin_local::io::separate(ctx->transfer,directory()))
            r.manual_rejoin=manual_shared_rejoin::Run::request(*ctx,loaded_lineage.id,local_slot,now());
    }catch(...){r.manual_rejoin.reset();}
}
void manual_load_event_ended() noexcept {
    using namespace impl;
    if(remote_manual&&remote_manual->pinned()){
        remote_manual->fail();private_loaded.clear();r.managed_frozen=true;
    }
    if(r.manual_rejoin&&!r.manual_rejoin->event_ended())r.manual_rejoin.reset();
}
// Only the checked local console's actual stock direct-single Send can
// establish this non-network dispatch tag. The receiving stock server must
// accept the same basename during that synchronous native call.
std::uint64_t manual_cross_load_requested(const char* slot) noexcept {
    using namespace impl;
    cross_load.reset();cross_dispatch_tag=0;
    try{
        if(!psNET_direct_connect||!pending_inventory::managed_requested()||!dropin_local::opt_in()||
           loaded_lineage.kind!=dropin_lineage::Kind::marked||observer_recovery.requires_pinned()||cross_load_sequence==UINT64_MAX)return 0;
        const auto ctx=observer_context();
        if(!ctx||!dropin_local::io::separate(ctx->transfer,directory()))return 0;
        const auto birth=private_route_native::scene_serial(ctx->owner.scene);
        cross_load=manual_shared_rejoin::CrossLoad::request(*ctx,loaded_lineage.id,slot,++cross_load_sequence,birth,now());
        if(cross_load)cross_dispatch_tag=cross_load_sequence;
    }catch(...){cross_load.reset();cross_dispatch_tag=0;}
    return cross_dispatch_tag;
}
bool manual_remote_load_stock_allowed(const char* slot,std::uint32_t sender)noexcept{
    using namespace impl;
    if(!manual_remote_load_server_blocked())return true;
    try{
        if(!remote_manual||!remote_manual->server_expected(slot,now())||!psNET_direct_connect||!g_pGameLevel||!Level().Server||
           (remote_manual->sole_host()&&!sole_remote_manual_current()))return false;
        const auto source=host_local_package();const auto owner=host_writer_scope();const auto* local=Level().Server->GetServerClient();
        return source&&local&&local->flags.bLocal&&local->flags.bConnected&&local->ID.value()==sender&&
            Level().Server->ID_to_client(local->ID)==local&&remote_manual->same_source(*source,owner,native_reader_world());
    }catch(...){return false;}
}
bool manual_remote_load_ignore_cancelled_reply(const char* slot)noexcept{
    using namespace impl;
    if(cancelled_cross_reply&&!(cancelled_cross_reply->history==native_reader_world()))cancelled_cross_reply.reset();
    if(!cancelled_cross_reply||!slot||cancelled_cross_reply->slot!=slot)return false;
    cancelled_cross_reply.reset();return true;
}
bool manual_remote_load_client_expected(const char* slot)noexcept{
    using namespace impl;
    try{
        if(remote_manual)remote_manual->note_response(slot);
        const auto source=host_local_package();
        return remote_manual&&source&&engine()&&Level().Server&&remote_manual->same_source(*source,host_writer_scope(),native_reader_world())&&
            (!remote_manual->sole_host()||sole_remote_manual_current())&&remote_manual->client_expected(slot,now());
    }catch(...){return false;}
}
bool manual_remote_load_cross_departing(const char* slot,const char* level,const char* options)noexcept{
    using namespace impl;
    try{
        const auto source=host_local_package();const auto owner=host_writer_scope();
        if(!remote_manual||!source||!remote_manual->same_source(*source,owner,native_reader_world())||
           (remote_manual->sole_host()? !sole_remote_manual_current():
            native::remote_load_vote_progress(remote_manual->target().package().base,remote_manual->ticket())!=native::RemoteLoadVote::unanimous)||
           native_checkpoint_inputs_blocked(false,true)||!native_custody_clear()||!remote_manual->depart(slot,level,options,now())){
            cancel_remote_manual();return false;
        }
        // Exactly the approved destination. Complete the real private
        // physical inverse while the source actor and server still exist.
        native::ordinary_load_begin();
        if(!private_owner_retired()){remote_manual->fail();r.managed_frozen=true;return false;}
        deferred_stock_saves.clear();private_loaded.clear();
        return true; // next call is the original MakeReconnect
    }catch(...){if(remote_manual)remote_manual->fail();r.managed_frozen=true;return false;}
}
void manual_cross_load_accepted(const char* slot,std::uint32_t sender) noexcept {
    using namespace impl;
    if(remote_manual&&remote_manual->crosses()){
        if(!manual_remote_load_stock_allowed(slot,sender)||
           !remote_manual->server_accepted(slot,Level().m_caServerOptions.c_str(),now()))cancel_remote_manual();
        return;
    }
    if(!cross_load||!cross_dispatch_tag)return;
    try{
        const auto ctx=observer_context();if(!ctx){cross_load.reset();return;}
        auto* local=Level().Server?Level().Server->GetServerClient():nullptr;
        if(!local||!local->flags.bLocal||!local->flags.bConnected||local->ID.value()!=sender||
           !cross_load->accepted(cross_dispatch_tag,slot,*ctx,private_route_native::scene_serial(ctx->owner.scene),now()))cross_load.reset();
    }catch(...){cross_load.reset();}
}
void manual_cross_load_dispatched(std::uint64_t tag) noexcept {
    using namespace impl;
    if(tag!=cross_dispatch_tag){cross_load.reset();cross_dispatch_tag=0;return;}
    cross_dispatch_tag=0;
    if(cross_load&&!cross_load->dispatched(tag))cross_load.reset();
}
void manual_cross_load_cancel() noexcept {impl::cross_load.reset();impl::cross_dispatch_tag=0;}
void manual_cross_load_departing(const char* slot,const char* level,const char* server_options) noexcept {
    using namespace impl;
    if(!cross_load)return;
    try{
        const auto ctx=observer_context();
        const auto birth=ctx?private_route_native::scene_serial(ctx->owner.scene):0;
        if(!ctx||!level||!*level||!cross_load->expecting(slot,*ctx,birth,now())){cross_load.reset();return;}
        // The accepted local cross-map load will replace the old world even
        // when no exact group exists. Close its publication before the real
        // MakeReconnect, not only on a successful auto-rejoin receipt.
        struct Fence {~Fence(){native::ordinary_load_begin();}} fence;
        // Called only on the already accepted actual stock M_LOAD_GAME
        // response whose CSavedGameWrapper lies on a different native map.
        // Read the same stock basename from the engine's save VFS, not a
        // network path or latest local transfer package. No file is written.
        auto target=ctx->target;target.adapter=std::string("openxray16:")+level;
        const auto destination=campaign_level_id(target.adapter);
        const auto* path=FS.path_exist("$game_saves$")?FS.get_path("$game_saves$")->m_Path:nullptr;
        if(!destination||!path||std::strlen(path)+std::strlen(slot)+5+std::strlen(SAVE_EXTENSION)>=sizeof(string_path)){
            cross_load.reset();return;
        }
        string_path stock_file;CSavedGameWrapper::saved_game_full_name(slot,stock_file,SAVE_EXTENSION);
        struct Reader {IReader* stream;~Reader(){if(stream)FS.r_close(stream);}} file{FS.r_open(stock_file)};
        if(!file.stream||!checkpoint_size::valid_image(file.stream->length())){cross_load.reset();return;}
        const auto n=file.stream->length();const auto* bytes=file.stream->begin();
        if(!bytes){cross_load.reset();return;}
        checkpoint_file::Header h{};std::memcpy(h.data(),bytes,sizeof(h));
        const auto receipt=checkpoint_file::fingerprint(bytes,n);
        if(h[0]!=UINT32_MAX||h[1]!=7||!h[2]||h[2]>512u*1024u*1024u||
           !cross_load->depart(slot,server_options,*ctx,target,{destination,receipt,n},birth,now())){cross_load.reset();return;}
        // net_Stop still performs the independently verified native owner
        // inverse before actual stock destruction; the fence does not erase it.
    }catch(...){cross_load.reset();}
}
void manual_cross_scene_birth(std::uint64_t birth) noexcept {
    using namespace impl;
    cancelled_cross_reply.reset();
    menu_continue_reading=false;if(menu_continue)menu_continue.reset(); // different actual scene cannot borrow this local reader
    if(remote_manual&&remote_manual->crosses()&&!remote_manual->birth(birth,now()))remote_manual->fail();
    if(cold_load&&!cold_load->scene(birth))cold_load.reset();
    if(cross_load&&!cross_load->birth(birth))cross_load.reset();
}
void manual_cross_scene_teardown(std::uint64_t birth,bool retiring) noexcept {
    using namespace impl;
    if(retiring){menu_continue_reading=false;menu_continue.reset();}
    if(remote_manual&&remote_manual->crosses()&&!remote_manual->retire(birth,retiring))cancel_remote_manual();
    if(cold_load&&retiring)cold_load.reset(); // no cold reader crosses actual stock Level retirement
    if(cross_load&&!cross_load->retire(birth,retiring))cross_load.reset();
}
void manual_cross_load_returned(const void* scene) noexcept {
    using namespace impl;
    // Same actual native OnAlifeSimulatorLoaded callback after stock task
    // manager reset: cold start and an accepted cross-map load are disjoint.
    const auto birth=private_route_native::scene_serial(scene);
    if(menu_continue){
        if(!menu_continue->selected||menu_continue->returned||!birth||birth!=menu_continue->selected->reader.scene||
           !(native_reader_world()==menu_continue->selected->reader)||now()>=menu_continue->deadline)menu_continue.reset();
        else menu_continue->returned=true;
    }
    if(remote_manual&&remote_manual->crosses()&&!remote_manual->returned(birth,now())){
        remote_manual->fail();private_loaded.clear();r.managed_frozen=true;
    }
    if(cold_load&&!cold_load->returned(birth))cold_load.reset();
    if(cross_load&&!cross_load->returned(birth))cross_load.reset();
}
std::optional<personal_checkpoint_native::Capture> manual_rejoin_capture() noexcept {
    using namespace impl;
    if(!r.rejoin_writing||!r.manual_rejoin||r.rejoin)return {};
    try{
        const auto ctx=observer_context();const auto loaded=host_loaded_checkpoint();
        if(ctx&&loaded)if(auto capture=r.manual_rejoin->take(*ctx,{loaded->world,loaded->campaign,loaded->key,loaded->actor}))return capture;
    }catch(...){}
    return personal_checkpoint_native::Capture{personal_checkpoint_native::CaptureState::blocked,{},{},{}};
}
bool watch_host_baseline() noexcept {
    if(native_write_blocked()||!native_custody_clear())return false;
    return !impl::r.managed_frozen&&!impl::typed_story_unsafe()&&native::shared_campaign()&&native::is_host();
}
std::optional<host_save_baseline::Metadata> host_baseline() noexcept{
    using namespace impl;
    try{
        const auto ctx=host_context();
        if(!ctx.valid()||!r.issuer)return {};
        return r.baseline.prepare(ctx,r.issuer,directory());
    }catch(...){return {};}
}
void saved_bytes(const char* local_slot,bool exclusive,const std::uint32_t* header,const void* compressed,std::size_t count,
    const std::optional<host_save_baseline::SourceFacts>& baseline) noexcept {
    using namespace impl;
    if(!native::shared_campaign()||!local_slot||(!exclusive&&native::is_host()&&(r.managed_frozen||typed_story_unsafe())))return;
    try{
        if(!bind())return;
        if(!exclusive&&native::is_host())r.baseline.clear(); // never fall back to an older save as "current"
        if(!exclusive&&native::is_host()&&host_package_requested()){
            if(!baseline)report_save_gate("serialize/source facts");
            else if(!baseline->world_sample)report_save_gate("serialize/world witness");
        }
        if(manual.held||checkpoints::travel_active())return;
        if((!exclusive&&native::is_host()&&!r.busy)||(exclusive&&!r.writing.empty()&&r.writing==local_slot))
            r.incoming=party_disk::capture(header,compressed,count);
    }catch(...){r.incoming.reset();r.baseline.clear();return;}
    try{
        // Share the existing immutable allocation, never duplicate the save buffer.
        if(!exclusive&&baseline&&r.incoming&&baseline_sequence!=UINT32_MAX){
            const auto context=host_context();
            if(r.baseline.remember(context,++baseline_sequence,*baseline,r.incoming)){
                r.recorded_lineage=baseline->lineage;
                r.proof=world_ledger.seal(baseline->world_sample,host_writer_scope(),r.recorded_lineage,
                    {context.epoch,context.level,r.incoming->receipt,r.incoming->bytes.size(),baseline_sequence},baseline->objects);
                if(r.proof&&host_package_requested())origin::writer_verified(context.world,context.epoch,context.level,baseline_sequence,
                    r.incoming->receipt,r.incoming->bytes.size(),baseline->objects);
            }
        }
    }catch(...){r.baseline.clear();}
}
namespace impl {
bool publish_local()noexcept{
    try{
        const auto dir=host_package_directory();
        if(dir.empty()||r.recorded_lineage==party_profile::Guid{}||loaded_lineage.kind!=dropin_lineage::Kind::marked||
            loaded_lineage.id!=r.recorded_lineage||!dropin_local::io::separate(dir,directory()))return false;
        const bool closed_group=menu_host_package_requested()&&!menu_host_route::no_private_members(dir);
        if(menu_host_package_requested()&&(closed_group!=(bool(r.menu_loaded_group)||bool(r.remote_save))||
           (r.menu_loaded_group&&r.remote_save)))return false;
        const auto ctx=host_context();if(!ctx.valid())return false;
        if(menu_host_package_requested()&&!dropin_local::opt_in()&&!host_epoch_current(dir,ctx.world))return false;
        const Profile target{Game::call_of_pripyat,std::string("openxray16:")+g_pGameLevel->name().c_str(),native::campaign_manifest(),wire_version};
        return r.baseline.publish_local(ctx,[&](const host_save_baseline::Metadata& meta,const party_disk::Pinned& image){
            const bootstrap::BaselineId b{meta.epoch,meta.level,meta.receipt,meta.byte_count,meta.generation};
            auto m=dropin_local::describe(target,ctx.world,r.recorded_lineage,b);
            if(!m)return false;
            const bool exact_native_witness=r.proof&&r.proof->data&&r.proof->base==b&&
                r.proof->campaign==r.recorded_lineage&&r.proof->data->party==host_writer_scope();
            if(!exact_native_witness){
                notify("Canonical ALife world checkpoint was not verified. New join snapshot withheld.",
                    u8"Полный мир A-Life не подтверждён. Новый снимок входа не опубликован.");
                return false;
            }
            // Recheck the cold/pristine receipt after the actual stock save
            // and before publishing its unused private capture. No concurrent
            // enrollment, changed mode or changed loaded facts may turn this
            // unoccupied world into a returning profile by accident.
            if(r.rejoin_writing&&r.manual_rejoin&&r.manual_rejoin->pristine_first()){
                const auto owner=observer_context();const auto loaded=host_loaded_checkpoint();
                if(!owner||!loaded||!r.manual_rejoin->publication_current(*owner,{loaded->world,loaded->campaign,loaded->key,loaded->actor}))return false;
            }
            // Single atomic group publication precedes the stock-world export.
            // If any participant/ground item is uncertain, the host save is not
            // advertised as a coherent drop-in baseline.
            // Dormant loaded-group recovery has exclusive provenance: no
            // live capture provider, exact current loaded owner and complete
            // private roster. The old immutable group remains untouched.
            if(!pending_inventory::checkpoint_capture_current())return false;
            if(r.remote_save){
                const auto retired=native_guest_host_runtime::detached_remote_checkpoint(r.remote_save->source());
                const auto history=native_reader_world();const auto& source=r.remote_save->source().world;
                if((r.remote_packet_owner&&!r.remote_packet_marked)||
                   (!r.remote_packet_owner&&(!r.late_writer||!r.late_writer->entered||!r.late_writer->marked||!r.remote_save->late()))||
                   history.scene!=source.scene_birth||history.load!=source.stock_load||
                   !private_owner_retired()||!retired||!personal_checkpoint_native::unused_for_closed_group()||
                   !r.remote_save->seal(host_writer_scope(),dir,*retired,{b.level,b.receipt,b.byte_count},*r.proof))return false;
            }else if(closed_group){
                const auto scope=menu_loaded_group_scope();
                if(!scope||!r.menu_loaded_group||!personal_checkpoint_native::unused_for_closed_group()||
                   !r.menu_loaded_group->seal(*scope,{b.level,b.receipt,b.byte_count},*r.proof))return false;
            }
            if(!pending_inventory::checkpoint_capture_current()||!personal_checkpoint_native::seal(dir.parent_path(),target,r.recorded_lineage,
                {b.level,b.receipt,b.byte_count},exact_native_witness)){
                notify("Private inventory checkpoint was not verified. New join snapshot withheld.",
                    u8"Личные рюкзаки не подтверждены. Новый общий снимок входа не опубликован.");
                return false;
            }
            dropin_local::ExportError why{};
            if(!dropin_local::publish(dir,*m,image,&why)){
                if(why==dropin_local::ExportError::quota)notify("Host export limit or free-space reserve reached. No new join snapshot.",
                    u8"Лимит снимков или свободного места исчерпан. Новый снимок не опубликован.");
                else Msg("! OXRMP: host package not published (reason %u); guest join fenced",static_cast<unsigned>(why));
                return false;
            }
            if(r.remote_save&&!native_guest_host_runtime::finish_remote_checkpoint(*r.remote_save))return false;
            if(r.remote_save){
                const personal::CheckpointKey key{b.level,b.receipt,b.byte_count};
                // Move EVERY earlier genuine still-unused receipt before
                // appending the separately verified new member. No prior
                // absent profile is replaced by the latest arrival.
                if(!r.remote_save->carry_first_receipt(key))return false;
                if(r.remote_save->late()){
                    auto receipt=r.remote_save->take_first_receipt(key);if(!receipt||
                       !remote_live_group_save::first_bank().remember(key,native_reader_world().load,std::move(*receipt)))return false;
                }
            }else if(r.menu_loaded_group){
                const auto scope=menu_loaded_group_scope();
                if(!scope||!remote_live_group_save::Capture::carry_closed_first(*r.menu_loaded_group,*scope,
                        {b.level,b.receipt,b.byte_count}))return false;
            }
            r.package=*m;
            // Retain compact exact local writer provenance independently of
            // the disposable transfer cache. Never retain another stock
            // image or overwrite a user's manual/autosave. Archive failure
            // cannot falsely turn a verified current checkpoint into failure,
            // but its later old-save lookup remains conservative.
            if(closed_group&&!remote_common_archive::remember(dir,*m,image,*r.proof))
                Msg("! OXRMP: common save archive receipt unavailable; historical load requires retained verified export");
            if(r.remote_save)remote_save_retry.reset(); // new native export/group and old owner retirement verified
            private_loaded.clear(); // never fall back to an older native load after a new group/package
            // Keep a local eligibility witness only after the actual native
            // writer, immutable export, and exact private member group exist.
            // No Ready IDs, rescue receipt, stock slot write or load command.
            if(exact_native_witness&&remote_death_mode()){
                r.remote_death_source=host_only_rollback::Candidate{*m,*r.proof,image,dir,true,true};
                // New pristine campaign has no group until the real first
                // native cohort is audited. Existing closed group is already
                // sealed by this actual native writer; arm it immediately.
                if(closed_group)(void)arm_remote_death();
            }else if(exact_native_witness)if(const auto owner=observer_owner()){
                const bool managed=pending_inventory::managed_requested();
                const host_only_rollback::Candidate candidate{*m,*r.proof,image,dir,managed};
                const auto life=observer_life(g_actor->GetfHealth());
                const auto kit=pending_inventory::managed_first_kit();
                if(managed&&kit&&personal_checkpoint_native::unused_sealed()){
                    if(r.observer_checkpoint.await_first(*owner,life,candidate,*kit))
                        Msg("OXRMP: waiting for first paired private group before arming generation %u",b.generation);
                }else if(r.observer_checkpoint.arm(*owner,life,candidate))
                    Msg("OXRMP: verified host-only observer rollback eligibility generation %u (no automatic load)",b.generation);
            }
            if(r.proof && r.proof->base==b){
                const auto& w=*r.proof->data;
                Msg("OXRMP: stock checkpoint %u: %u party, %u saved objects, %u tasks, journal rev %u (local writer proof only)",
                    b.generation,unsigned(w.party.members.size()),unsigned(w.objects.size()),w.journal.tasks,r.proof->journal_revision);
            }
            origin::capture_verified(target,ctx.world,r.recorded_lineage,b);
            native::stage_dropin_base(target,r.recorded_lineage,b);
            Msg("OXRMP: host package verified (generation %u); guest gameplay NOT authorized",meta.generation);
            return true;
        });
    }catch(...){fence_local();return false;}
}
}
void host_save_completed(){
    using namespace impl;
    // Every native writer exit consumes the one-use closed group proof,
    // including the existing typed-story/save/recovery fault branches.
    struct RetireMenuCapture{~RetireMenuCapture(){r.menu_loaded_group.reset();}} retire_menu_capture;
    if(native_write_blocked()||!native_custody_clear()){
        report_save_gate("complete/native action interlock or custody");r.incoming.reset();personal_checkpoint_native::finish(false);fence_local();r.baseline.clear();return;
    }
    if(r.managed_frozen||typed_story_unsafe()){report_save_gate("complete/story recovery required");r.incoming.reset();personal_checkpoint_native::finish(false);return;}
    if(!bind()||!native::is_host()||!r.incoming||manual.held||r.busy||!host_context().valid()){report_save_gate("complete/owner or image");personal_checkpoint_native::finish(false);return;}
    if(host_package_requested()&&r.recorded_lineage==party_profile::Guid{}){
        notify("No local join snapshot: check the private campaign folder and load its marked host save, or start with a new empty folder.",
               u8"Снимок входа не опубликован: проверьте папку кампании и загрузите её помеченное сохранение либо выберите новую пустую папку.");
    }
    const bool published=impl::publish_local(); // before rescue seal moves r.incoming; works while hosting alone
    personal_checkpoint_native::finish(published);
    if(remote_death_mode()&&local_stock_save){
        const auto& request=local_stock_save->request;
        stock_save_result=StockSaveFeedback{request.value.slot,request.history,published,request.serial};
        if(!published)notify("Stock save written, but common checkpoint not verified.",u8"Сохранение записано, но общая точка не подтверждена.");
    }
    // The launcherless authenticated party has one real host stock writer
    // and independent grouped private custody, not the legacy Ready peers'
    // separate local saves. Do not start a spurious legacy rescue quorum.
    if(remote_death_mode()){r.incoming.reset();return;}
    if(!r.issuer){std::random_device d;r.issuer=(std::uint64_t(d())<<32)^std::uint64_t(d());if(!r.issuer)r.issuer=1;}
    if(r.generation==UINT32_MAX||!r.host.seal(r.issuer,r.level,++r.generation,native::sync_members(),now())){
        r.incoming.reset();return;}
    r.busy=true;
}
bool managed_first_enrolled(const bootstrap::BaselineId& base,pending_inventory::FirstEnrollment& receipt) noexcept{
    using namespace impl;
    try{
        if(!session()||r.managed_frozen||!r.package||!(r.package->base==base)||!pending_inventory::managed_requested())return false;
        if(const auto owner=observer_owner())
            if(r.observer_checkpoint.confirm_first(*owner,observer_life(g_actor->GetfHealth()),base,receipt)){
                Msg(receipt.secondary()?"OXRMP: first secondary native ruck verified against armed generation %u":"OXRMP: first paired private native ruck verified; common recovery armed generation %u",base.generation);return true;
            }
    }catch(...){}
    return false;
}
bool managed_enrollment_ready(const personal::Binding& member,const observer_control::Lease& lease,bool pristine_first) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    using namespace impl;
    try{
        const auto owner=observer_owner();const auto paired=native::observer_action_binding(lease);
        if(!owner||!paired||!observer_action::same(*paired,member)||!observer_action::matches(member,lease.offer())||
           !lease.alive()||lease.session()!=owner->epoch||lease.world()!=owner->world_epoch||actions_blocked()||
           observer_life(g_actor->GetfHealth())!=host_only_rollback::Life::alive||loaded_lineage.kind!=dropin_lineage::Kind::marked||
           loaded_lineage.id!=member.campaign()||!r.package||r.package->campaign!=loaded_lineage.id||member.manifest()!=r.package->target.manifest)return false;
        const auto& offer=lease.offer();const auto& target=r.package->target;
        if(!(offer.base==r.package->base)||offer.campaign!=r.package->campaign||offer.target.game!=target.game||offer.target.protocol!=target.protocol||
           offer.target.adapter!=target.adapter||offer.target.manifest!=target.manifest||!(r.package->world==owner->world))return false;
        return r.observer_checkpoint.managed_enrollment_ready(*owner,offer.base,member,pristine_first);
    }catch(...){return false;}
#else
    (void)member;(void)lease;(void)pristine_first;return false;
#endif
}
void managed_presence(const host_only_rollback::ManagedLife& life,const lifetime::Mark& link) noexcept{
    using namespace impl;
    if(!r.managed_frozen&&owner_epoch&&owner_epoch==r.epoch){
        if(remote_death_mode()&&life.observed_positive()&&link.alive()&&!r.remote_arm_attempted)(void)arm_remote_death();
        r.observer_checkpoint.present(life,link,now());
    }
}
void managed_death(host_only_rollback::ManagedEdge& edge) noexcept{
    using namespace impl;
    try{
        // Save/route interlocks may legitimately suppress observer_context().
        // They are not a reason to lose a terminal edge for this live world.
        // Never allow an edge from a former session to freeze a newer one.
        if(r.managed_frozen||observer_recovery.fenced()||observer_recovery.offered()||observer_recovery.queued()||
           !session()||!native::is_host()||!owner_epoch||owner_epoch!=r.epoch||!matching_host_actor()||
           loaded_lineage.kind!=dropin_lineage::Kind::marked)return;
        const auto authority=native::companion_authority();
        if(!authority.endpoint||!authority.open()||authority.session!=r.epoch||
           !edge.belongs(r.epoch,r.level,campaign_world::capture(),authority.world,loaded_lineage.id))return;
        r.managed_revoke=r.managed_frozen=true;
        const auto ctx=observer_context(false,remote_death_mode());
        if(!ctx){
            notify("Companion died during a save or transition. Load a verified host save.",
                   u8"Напарник погиб во время сохранения или перехода. Загрузите проверенное сохранение.");
            return;
        }
        const bool ok=r.observer_checkpoint.confirm_managed(ctx->owner,observer_life(g_actor->GetfHealth()),edge);
        auto verified=r.observer_checkpoint.take_death();
        r.managed_schedule=ok&&verified&&observer_recovery.offer(std::move(*verified));
        if(!r.managed_schedule)
            notify("Companion died without a matching checkpoint. Load a verified host save.",
                   u8"Напарник погиб, но общая точка не подтверждена. Загрузите проверенное сохранение.");
        // Do not call fence_dropin_base here: it can invalidate the native
        // registry which is still sampling its actual CActor. The next Level
        // frame finishes revocation and queues QuickLoad after its inverse.
    }catch(...){r.managed_schedule=false;}
}
void managed_condition_fault(std::uint64_t epoch,std::uint64_t level,std::uint32_t world,personal::Guid campaign,const party_profile::World& facts) noexcept{
    using namespace impl;
    try{
        if(r.managed_frozen||!session()||!native::is_host()||!owner_epoch||owner_epoch!=r.epoch||r.epoch!=epoch||r.level!=level||
           !matching_host_actor()||loaded_lineage.kind!=dropin_lineage::Kind::marked||loaded_lineage.id!=campaign||
           !facts.valid()||!(campaign_world::capture()==facts))return;
        const auto authority=native::companion_authority();
        if(!authority.endpoint||!authority.open()||authority.session!=epoch||authority.world!=world)return;
        r.managed_revoke=r.managed_frozen=true;r.managed_schedule=false;
        notify("Companion condition could not be verified. Load the previous verified host checkpoint.",
               u8"Состояние напарника не подтверждено. Загрузите предыдущее проверенное сохранение хоста.");
    }catch(...){r.managed_schedule=false;}
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace impl {
std::optional<managed_guest_attribution::Context> managed_attribution_context(personal::Guid campaign,const managed_guest_attribution::Target& target){
    // Fix the actual owner-frame world and lineage. The native caller still
    // must independently seal exact source/target custody and the genuine
    // stock receiver readback; this is not a target or fire authority.
    if(!target.valid()||target.kind!=2||!session()||!native::is_host()||!owner_epoch||owner_epoch!=r.epoch||r.epoch!=target.epoch||r.level!=target.level||
       !matching_host_actor()||!g_actor->g_Alive()||r.managed_frozen||r.busy||r.committed||r.ticket||manual.held||native::ordinary_host_pending()||
       checkpoints::travel_active()||loaded_lineage.kind!=dropin_lineage::Kind::marked||loaded_lineage.id!=campaign||
       target.scene!=private_route_native::scene_serial(&Level())||target.load!=managed_scripted_emission::native_load_serial()||target.frame!=Device.dwFrame)return {};
    const auto authority=native::companion_authority();const auto world=campaign_world::capture();
    if(!authority.endpoint||!authority.open()||authority.session!=target.epoch||authority.world!=target.generation||!world.valid())return {};
    return managed_guest_attribution::Context{world,campaign};
}
}
#endif
bool managed_attribution_ready(const personal::Binding& member,const observer_control::Lease& lease) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    using namespace impl;
    try{
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)
        const auto authority=native::companion_authority();
        if(authority.open()&&authority.endpoint->owns_checkpoint_native_lease(lease)){
            // Authenticated remote role owns an independently witnessed
            // common-world native inventory. It is not a legacy observer,
            // opt-in fixture, or membership in the ordinary Ready roster.
            const auto writer=host_writer_scope();const auto proof=host_package_proof();
            const auto ack=authority.endpoint->native_guest_role_current(lease);
            if(!lease.alive()||!writer.valid()||writer.epoch!=lease.session()||authority.session!=lease.session()||
               authority.world!=lease.world()||!proof||!ack||!observer_action::matches(member,lease.offer())||
               ack->scope.identity.member!=member.player()||!(ack->scope.token==lease.offer().token)||
               ack->scope.world!=lease.world()||!(writer.world==proof->package.world)||
               loaded_lineage.kind!=dropin_lineage::Kind::marked||loaded_lineage.id!=member.campaign()||
               proof->package.campaign!=member.campaign()||proof->package.target.manifest!=member.manifest()||
               !(proof->package.base==lease.offer().base)||actions_blocked()||!g_actor||!g_actor->g_Alive())return false;
            unsigned exact=0;
            for(const auto& receipt:authority.endpoint->checkpoint_native_host_receipts())if(receipt.live()&&
                receipt.side()==checkpoint_transfer::NativeSide::host&&receipt.link_lifetime().same(lease.control_lifetime())&&
                observer_action::same(receipt.member(),member)&&receipt.offer().base==proof->package.base&&
                receipt.offer().campaign==proof->package.campaign&&receipt.offer().target.manifest==member.manifest())++exact;
            return exact==1&&managed_guest_attribution::ledger().ready({writer.world,member.campaign()},member,lease.body_lifetime());
        }
#endif
        const auto owner=observer_owner();
        const auto paired=native::observer_action_binding(lease);
        if(!paired||!observer_action::same(*paired,member)||!observer_action::matches(member,lease.offer())||!owner||!lease.alive()||lease.session()!=owner->epoch||lease.world()!=owner->world_epoch||actions_blocked()||
           observer_life(g_actor->GetfHealth())!=host_only_rollback::Life::alive||loaded_lineage.kind!=dropin_lineage::Kind::marked||
           loaded_lineage.id!=member.campaign()||!r.package||r.package->campaign!=loaded_lineage.id||member.manifest()!=r.package->target.manifest)return false;
        const auto& offer=lease.offer();const auto& target=r.package->target;
        if(!(offer.base==r.package->base)||offer.campaign!=r.package->campaign||offer.target.game!=target.game||offer.target.protocol!=target.protocol||
           offer.target.adapter!=target.adapter||offer.target.manifest!=target.manifest||!(r.package->world==owner->world))return false;
        return r.observer_checkpoint.managed_checkpoint_ready(*owner,offer.base,member)&&
            managed_guest_attribution::ledger().ready({owner->world,member.campaign()},member,lease.body_lifetime());
    }catch(...){return false;}
#else
    (void)member;(void)lease;return false;
#endif
}
std::optional<managed_guest_attribution::Attempt> managed_attribution_begin(const personal::Binding& member,const observer_control::Lease& lease,const managed_guest_attribution::Source& source,const managed_guest_attribution::Target& target,float before) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(source.domain!=managed_guest_attribution::SourceDomain::gear||!managed_attribution_ready(member,lease)||!source.lease.same(lease.body_lifetime())||!pending_inventory::managed_discharge_custody_current(source.transaction)||managed_scripted_emission::cop_party_busy()||managed_scripted_emission::ledger().busy()||managed_scripted_emission::psychic_ledger().busy()||managed_scripted_emission::first_wave_ledger().busy()||member.manifest()!=native::campaign_manifest())return {};
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        if(typed_stock_quest::native::transaction_active())return {};
#endif
        const auto context=impl::managed_attribution_context(member.campaign(),target);
        return context?managed_guest_attribution::ledger().begin(*context,member,source,target,before):std::nullopt;
    }catch(...){return {};}
#else
    (void)member;(void)lease;(void)source;(void)target;(void)before;return {};
#endif
}
std::optional<managed_guest_attribution::Receipt> managed_attribution_commit(managed_guest_attribution::Attempt& attempt,const managed_guest_attribution::Source& source,const managed_guest_attribution::Target& target,float after,bool alive,const managed_guest_attribution::NativeDeathWitness* native_death) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        const auto prior=managed_guest_attribution::ledger().context(attempt);
        const auto context=prior?impl::managed_attribution_context(prior->campaign,target):std::nullopt;
        // A terminal commit must be a positively verified original stock
        // physical body AND simulator death, sealed by the exact target
        // receiver. No bare dead HP, actor0 credit, or raw native killer.
        const bool observed=alive?!native_death:(native_death&&after==-1.f&&native_death->matches(source,target));
        if(context&&observed&&source.domain==managed_guest_attribution::SourceDomain::gear&&pending_inventory::managed_discharge_custody_current(source.transaction)){
            const auto death=native_death?std::optional<managed_guest_attribution::NativeDeath>(native_death->observation()):std::nullopt;
            if(auto receipt=managed_guest_attribution::ledger().commit(attempt,*context,source,target,after,alive,death))return receipt;
        }
    }catch(...){}
#else
    (void)source;(void)target;(void)after;(void)alive;(void)native_death;
#endif
    managed_attribution_fault(attempt);return {};
}
std::optional<managed_guest_attribution::Attempt> managed_attribution_begin_flight(const personal::Binding& member,const observer_control::Lease& lease,const managed_guest_attribution::Source& source,const managed_guest_attribution::Target& target,float before) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    using namespace managed_guest_attribution;
    try{
        if(source.domain!=SourceDomain::flight||!managed_attribution_ready(member,lease)||!source.lease.same(lease.body_lifetime())||
           !g_pGameLevel||!Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(source)||
           pending_inventory::managed_world_drop_blocked()||managed_scripted_emission::cop_party_busy()||managed_scripted_emission::ledger().busy()||managed_scripted_emission::psychic_ledger().busy()||managed_scripted_emission::first_wave_ledger().busy()||member.manifest()!=native::campaign_manifest())return {};
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        if(typed_stock_quest::native::transaction_active())return {};
#endif
        const auto context=impl::managed_attribution_context(member.campaign(),target);
        return context?ledger().begin(*context,member,source,target,before):std::nullopt;
    }catch(...){return {};}
#else
    (void)member;(void)lease;(void)source;(void)target;(void)before;return {};
#endif
}
std::optional<managed_guest_attribution::Receipt> managed_attribution_commit_flight(managed_guest_attribution::Attempt& attempt,const managed_guest_attribution::Source& source,const managed_guest_attribution::Target& target,float after,bool alive,const managed_guest_attribution::NativeDeathWitness* native_death) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    using namespace managed_guest_attribution;
    try{
        const auto prior=ledger().context(attempt);
        const auto context=prior?impl::managed_attribution_context(prior->campaign,target):std::nullopt;
        // Unlike the immediate gear-coupled path, the source round is
        // already independently paid. Only the exact live flight and its
        // current contact may finalize. A terminal result additionally
        // requires the same sealed canonical native death witness; a bare
        // negative HP or fabricated clock is not durable kill credit.
        const bool observed=alive?(after>0.f&&!native_death):(native_death&&after==-1.f&&native_death->matches(source,target));
        if(context&&observed&&source.domain==SourceDomain::flight&&g_pGameLevel&&
           Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(source)){
            const auto death=native_death?std::optional<NativeDeath>(native_death->observation()):std::nullopt;
            if(auto receipt=ledger().commit(attempt,*context,source,target,after,alive,death))return receipt;
        }
    }catch(...){}
#else
    (void)source;(void)target;(void)after;(void)alive;(void)native_death;
#endif
    managed_attribution_fault(attempt);return {};
}
void managed_attribution_fault(managed_guest_attribution::Attempt& attempt) noexcept{
    if(const auto fault=managed_guest_attribution::ledger().fault(attempt))
        managed_condition_fault(fault->target.epoch,fault->target.level,fault->target.generation,fault->context.campaign,fault->context.world);
}
bool managed_attribution_cancel(managed_guest_attribution::Attempt& attempt) noexcept{
    return managed_guest_attribution::ledger().cancel(attempt);
}
void managed_attribution_postcommit_fault(const managed_guest_attribution::Receipt& receipt,const managed_guest_attribution::Source& source) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        const auto prior=managed_guest_attribution::ledger().committed_context(receipt,source);
        const auto current=prior?impl::managed_attribution_context(prior->campaign,receipt.target):std::nullopt;
        if(current&&*current==*prior)if(const auto fault=managed_guest_attribution::ledger().fault_committed(receipt,source))
            managed_condition_fault(fault->target.epoch,fault->target.level,fault->target.generation,fault->context.campaign,fault->context.world);
    }catch(...){}
#else
    (void)receipt;(void)source;
#endif
}
void managed_emission_native_history_loaded() noexcept{
    // Existing successful native stock-world completion seam (ordinary or
    // pinned load, and successful new game). Do not clear the clock fault at
    // a mere load request, reader rejection, save, scene fence or reconnect.
    managed_scripted_emission::native_load_completed();
    managed_scripted_emission::first_wave_book().reset_stock_world();
    managed_scripted_emission::final_wave_book().reset_stock_world();
    managed_clock_change::reset_stock_world();
    managed_sleep::reset_stock_world();
}
void managed_emission_fault(std::uint64_t epoch,std::uint64_t level,std::uint32_t world) noexcept{
    using namespace impl;
    try{
        if(r.managed_frozen||!session()||!native::is_host()||!owner_epoch||owner_epoch!=r.epoch||r.epoch!=epoch||r.level!=level||
           !matching_host_actor()||native::ground_generation()!=world||loaded_lineage.kind!=dropin_lineage::Kind::marked)return;
        // Unlike managed_death, an uncertain local effect has no proven
        // terminal edge. Fence further writes/routes now; do not generate a
        // fake death witness or queue an unverified stock load.
        r.managed_revoke=r.managed_frozen=true;r.managed_schedule=false;
        notify("Scripted emission result could not be verified. Load the previous verified host checkpoint.",
               u8"Результат сценарного выброса не подтверждён. Загрузите предыдущее проверенное сохранение хоста.");
    }catch(...){r.managed_schedule=false;}
}
// Called only by the checked stock writer. An unrelated exclusive travel
// or legacy rescue write may never consume this post-load authorization.
bool first_host_writer_entered()noexcept{
    using namespace impl;
    return r.first_writer&&r.first_writer->entered&&r.rejoin_writing&&r.first_writer->history==native_reader_world()&&
        r.first_writer->generation==baseline_sequence+1;
}
bool enter_rejoin_writer(const char* local_slot) noexcept{
    using namespace impl;
    try{
        if(!r.rejoin_writing||r.managed_frozen||typed_story_unsafe()||native_write_blocked()||!native_custody_clear())return false;
        if(r.first_writer){
            if(!local_slot||r.first_writer->entered||r.first_writer->slot!=local_slot||
               loaded_lineage.kind!=dropin_lineage::Kind::unmarked||r.package||
               !menu_host_package_requested()||dropin_local::opt_in()||r.first_writer->generation!=baseline_sequence+1||
               !(r.first_writer->history==native_reader_world())||!(r.first_writer->owner==host_writer_scope())||
               !g_actor||g_actor!=r.first_writer->actor||!Level().Server||Level().Server!=r.first_writer->server||
               !ai().get_alife()||ai().alife().graph().actor()!=r.first_writer->story||
               !private_owner_retired()||!native::sync_members().empty())return false;
            return r.first_writer->entered=true;
        }
        if(r.continue_writer){
            auto& w=*r.continue_writer;const auto scope=menu_loaded_group_scope();
            if(!local_slot||w.entered||w.slot!=local_slot||!scope||!menu_host_loaded_group::same(w.scope,*scope)||
               w.generation!=baseline_sequence+1||!g_actor||g_actor!=w.actor||!Level().Server||Level().Server!=w.server||
               !ai().get_alife()||ai().alife().graph().actor()!=w.story||!private_owner_retired()||!native::remote_load_no_guests()||
               w.closed_group!=bool(r.menu_loaded_group)||w.closed_group==menu_host_route::no_private_members(scope->transfer)||
               !personal_checkpoint_native::unused_for_closed_group())return false;
            const auto* group=r.menu_loaded_group?r.menu_loaded_group->source_members(*scope):nullptr;
            if(w.closed_group!=bool(group)||!remote_common_archive::continue_receipt_matches(scope->transfer,scope->reader.stock_image,
                scope->profile,scope->reader.campaign,scope->reader.world,scope->reader.key,group))return false;
            return r.continue_writer->entered=true;
        }
        if(r.late_writer){
            if(!local_slot||r.late_writer->entered||r.late_writer->slot!=local_slot||!r.remote_save||!r.remote_save->late()||
               !private_owner_retired()||r.late_writer->generation!=baseline_sequence+1)return false;
            const auto source=r.remote_save->source();const auto retired=native_guest_host_runtime::detached_remote_checkpoint(source);
            if(!retired||!r.remote_save->current(host_writer_scope(),host_package_directory(),*retired))return false;
            r.late_writer->entered=true;return true;
        }
        if(remote_manual&&remote_manual->phase()==remote_manual_load::Run::Phase::writer){
            const auto loaded=host_loaded_checkpoint();return loaded&&remote_manual->writer_owner(host_writer_scope(),*loaded)&&remote_manual->enter_writer(local_slot,*loaded,now());
        }
        if(private_route_native::menu_rejoin_writing())return private_route_native::enter_menu_rejoin_writer(local_slot);
        if(!r.rejoin&&!r.manual_rejoin)return private_route_native::enter_arrival_rejoin_writer(local_slot);
        const auto ctx=observer_context(false,r.rejoin&&r.rejoin->authenticated_remote());const auto loaded=host_loaded_checkpoint();
        if(!ctx||!loaded)return false;
        const host_only_rollback::StockFacts facts{loaded->world,loaded->campaign,loaded->key,loaded->actor};
        return r.rejoin?r.rejoin->enter(local_slot,*ctx,facts):r.manual_rejoin->enter(local_slot,*ctx,facts);
    }catch(...){return false;}
}
namespace impl {
void remote_manual_tick(std::uint64_t t){
    if(!remote_manual)return;
    using Phase=remote_manual_load::Run::Phase;
    try{
        if(remote_manual->voting()){
            const auto source=host_local_package();const auto owner=host_writer_scope();
            const auto vote=native::remote_load_vote_progress(remote_manual->target().package().base,remote_manual->ticket());
            if(!source||!remote_manual->same_source(*source,owner,native_reader_world())||remote_manual->expired(t)||
               vote==native::RemoteLoadVote::unavailable||vote==native::RemoteLoadVote::declined||vote==native::RemoteLoadVote::cancelled){
                cancel_remote_manual();notify("Common-load vote cancelled.",u8"Голосование за загрузку отменено.");return;
            }
            if(vote==native::RemoteLoadVote::unanimous){
                if(!remote_manual->queue(t)){
                    // The pinned local file or its group no longer matches.
                    // End this exact ballot; don't re-read a changed save
                    // each frame or let it become loadable again on this vote.
                    cancel_remote_manual();
                    notify("Common save changed. Select it again to vote.",u8"Общее сохранение изменилось. Выберите его заново для голосования.");
                    return;
                }
                Engine.Event.Defer("Game:QuickLoad",size_t(xr_strdup(remote_manual->target().slot().c_str())),remote_manual->ticket());
            }
            return;
        }
        if(remote_manual->phase()==Phase::queued||remote_manual->phase()==Phase::dispatched){
            if(remote_manual->expired(t)||(remote_manual->sole_host()&&!sole_remote_manual_current()))cancel_remote_manual();return;
        }
        if(remote_manual->phase()==Phase::failed){if(!remote_manual->pinned())cancel_remote_manual();return;}
        if(remote_manual->phase()!=Phase::loaded)return;
        if(remote_manual->expired(t)||!menu_host_marked()||loaded_registry_bad||r.managed_frozen){cancel_remote_manual();return;}
        if(r.package){cancel_remote_manual();return;}
        if(!session()||native::ordinary_host_pending()||native_write_blocked()||!native_custody_clear()||!safe_save()||Device.Paused()||
           r.busy||r.committed||r.ticket||manual.held||!native::sync_members().empty()||!private_owner_retired()||!native::companion_authority().open())return;
        const auto loaded=host_loaded_checkpoint();if(!loaded||baseline_sequence==UINT32_MAX||!FS.path_exist("$game_saves$"))return;
        if(!remote_manual->writer_owner(host_writer_scope(),*loaded)){cancel_remote_manual();return;}
        const auto slot=remote_manual->prepare_writer(*loaded,baseline_sequence+1,t);if(!slot){cancel_remote_manual();return;}
        const auto* path=FS.get_path("$game_saves$")->m_Path;
        if(!path||std::strlen(path)+slot->size()+5+std::strlen(SAVE_EXTENSION)>=sizeof(string_path)){cancel_remote_manual();return;}
        r.rejoin_writing=true;const auto generation=baseline_sequence;host_save_started();
        const bool wrote=const_cast<CALifeSimulator*>(ai().get_alife())->oxrmp_checkpoint(slot->c_str(),true);
        const bool entered=remote_manual&&remote_manual->phase()==Phase::entered;
        if(wrote&&entered)host_save_completed();else personal_checkpoint_native::finish(false);
        r.rejoin_writing=false;cancel_remote_manual();
        if(r.package&&r.package->base.generation>generation)notify("Common save restored and a fresh join snapshot verified.",u8"Общее сохранение загружено, новый снимок входа подтверждён.");
        else notify("Loaded common save; save again to verify a new join snapshot.",u8"Общее сохранение загружено. Сохраните игру снова для нового снимка входа.");
    }catch(...){personal_checkpoint_native::finish(false);r.rejoin_writing=false;cancel_remote_manual();}
}
void menu_first_export(std::uint64_t t){
    if(!menu_new_game||!menu_new_game->complete.load)return;
    try{
        auto& pending=*menu_new_game;
        if(!menu_host_package_requested()||dropin_local::opt_in()||r.package||
           loaded_lineage.kind!=dropin_lineage::Kind::unmarked||loaded_registry_bad||
           !(native_reader_world()==pending.complete)||t>=pending.deadline){menu_new_game.reset();return;}
        if(!session()||!native::is_host()||!native::shared_campaign()||native::ordinary_host_pending()||
           native_write_blocked()||!native_custody_clear()||!safe_save()||Device.Paused()||
           r.remote_save||r.remote_packet_owner||r.first_writer||r.late_writer||remote_manual||r.rejoin||r.manual_rejoin||
           r.busy||r.committed||r.ticket||manual.held||r.managed_frozen||!native::sync_members().empty()||
           pending_inventory::managed_requested()||pending_inventory::route_enabled()||!private_owner_retired()||
           !native::companion_authority().open()||!matching_host_actor()){
            report_save_gate("first/host frame or custody not ready");pending.stable.reset();pending.since=0;return;
        }
        const auto owner=host_writer_scope();
        if(!owner.valid()||owner.members!=std::vector<std::uint64_t>{1}||owner.actor!=0){report_save_gate("first/owner scope");pending.stable.reset();return;}
        auto& server=*Level().Server;auto& sim=ai().alife();const auto* story=sim.graph().actor();const auto* local=server.GetServerClient();
        if(!story||!stock_story_actor_identity::exact(*g_actor,*story)||!local||
           !local->flags.bLocal||!local->flags.bConnected||server.ID_to_client(local->ID)!=local||story->owner!=local||story->owner->owner!=story||
           !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||story->ID!=0||
           Level().Objects.net_Find(0)!=g_actor||server.ID_to_entity(0)!=story||sim.objects().object(0,true)!=story){report_save_gate("first/actor identity or owner");pending.stable.reset();return;}
        if(!pending.stable||!(*pending.stable==owner)||pending.actor!=g_actor||pending.story!=story||pending.server!=&server){
            pending.stable=owner;pending.actor=g_actor;pending.story=story;pending.server=&server;pending.since=t;return;
        }
        if(t<pending.since||t-pending.since<1500)return; // actual stable native owner, not timer alone
        const auto history=pending.complete;
        menu_new_game.reset(); // one attempt for this explicit actual new-game receipt, including failure
        if(baseline_sequence==UINT32_MAX||!FS.path_exist("$game_saves$"))return;
        std::random_device random;const auto nonce=(std::uint64_t(random())<<32)^std::uint64_t(random());
        if(!nonce)return;
        const auto generation=baseline_sequence+1;
        const auto slot="oxrmp_cp_154_"+std::to_string(nonce)+"_"+std::to_string(history.load)+"_"+std::to_string(generation);
        const auto* path=FS.get_path("$game_saves$")->m_Path;
        if(!checkpoint_file::valid_slot(slot)||!path||std::strlen(path)+slot.size()+5+std::strlen(SAVE_EXTENSION)>=sizeof(string_path))return;
        r.first_writer=Runtime::FirstWriter{slot,owner,history,g_actor,story,&server,generation,false};r.rejoin_writing=true;
        host_save_started();
        const bool wrote=const_cast<CALifeSimulator*>(ai().get_alife())->oxrmp_checkpoint(slot.c_str(),true);
        const bool entered=r.first_writer&&r.first_writer->entered;
        if(wrote&&entered)host_save_completed();else personal_checkpoint_native::finish(false);
        r.first_writer.reset();r.rejoin_writing=false;
        if(r.package&&r.package->base.generation==generation)
            notify("First shared campaign checkpoint verified. Open Cooperative to invite players.",u8"Первая общая точка подтверждена. Откройте «Кооператив», чтобы пригласить игроков.");
        else notify("First shared checkpoint was not verified. Save the original game to prepare invitations.",u8"Первая общая точка не подтверждена. Сохраните игру, чтобы подготовить приглашения.");
    }catch(...){menu_new_game.reset();r.first_writer.reset();r.rejoin_writing=false;personal_checkpoint_native::finish(false);}
}
void menu_continue_export(std::uint64_t t){
    if(!menu_continue)return;
    const auto fail=[](){menu_continue.reset();r.continue_writer.reset();r.rejoin_writing=false;
        notify("Continued common save has no verified join snapshot. Save again or select a verified common save.",
            u8"Для загруженного общего сохранения снимок входа не подтверждён. Сохраните игру или выберите проверенную общую точку.");};
    try{
        auto& pending=*menu_continue;
        if(!menu_host_package_requested()||dropin_local::opt_in()||r.package){menu_continue.reset();return;}
        if(t>=pending.deadline){fail();return;}
        if(!pending.returned||!pending.selected)return; // actual stock load-return, not elapsed time
        if(!menu_host_marked()||loaded_registry_bad||!(native_reader_world()==pending.selected->reader)||r.managed_frozen){fail();return;}
        if(!session()||!native::is_host()||!native::shared_campaign()||native::ordinary_host_pending()||
           !safe_save()||Device.Paused()||r.remote_save||r.remote_packet_owner||r.first_writer||r.continue_writer||r.late_writer||
           remote_manual||r.rejoin||r.manual_rejoin||r.rejoin_writing||r.busy||r.committed||r.ticket||manual.held||
           !native::sync_members().empty()||pending_inventory::managed_requested()||pending_inventory::route_enabled()||
           private_route_native::arrival_rejoin_waiting()) {pending.stable.reset();return;}
        const auto scope=menu_loaded_group_scope();
        if(!scope||!same_loaded_checkpoint(scope->reader,*pending.selected)||!private_owner_retired()||!native::remote_load_no_guests()||
           native_checkpoint_inputs_blocked(false)||!native_custody_clear()) {pending.stable.reset();return;}
        auto& server=*Level().Server;const auto* story=ai().alife().graph().actor();
        if(!pending.stable||!menu_host_loaded_group::same(*pending.stable,*scope)||pending.actor!=g_actor||pending.story!=story||pending.server!=&server){
            pending.stable=*scope;pending.actor=g_actor;pending.story=story;pending.server=&server;pending.since=t;return;
        }
        if(t<pending.since||t-pending.since<1500)return; // actual stable native loaded owner
        if(baseline_sequence==UINT32_MAX||!FS.path_exist("$game_saves$")){fail();return;}
        const bool closed=!menu_host_route::no_private_members(scope->transfer);
        std::random_device random;const auto nonce=(std::uint64_t(random())<<32)^std::uint64_t(random());
        if(!nonce){fail();return;}
        const auto generation=baseline_sequence+1;
        const auto slot="oxrmp_cp_154_"+std::to_string(nonce)+"_"+std::to_string(scope->reader.reader.load)+"_"+std::to_string(generation);
        const auto* path=FS.get_path("$game_saves$")->m_Path;
        if(!checkpoint_file::valid_slot(slot)||!path||std::strlen(path)+slot.size()+5+std::strlen(SAVE_EXTENSION)>=sizeof(string_path)){fail();return;}
        // One exact local writer only; capture reuses the already verified
        // loaded group's immutable members, or truly pristine no-member
        // namespace. It may not initialize absent arbitrary personal data.
        menu_continue.reset();
        r.continue_writer=Runtime::ContinueWriter{slot,*scope,g_actor,story,&server,generation,closed,false};r.rejoin_writing=true;
        host_save_started();
        const bool wrote=const_cast<CALifeSimulator*>(ai().get_alife())->oxrmp_checkpoint(slot.c_str(),true);
        const bool entered=r.continue_writer&&r.continue_writer->entered;
        if(wrote&&entered)host_save_completed();else personal_checkpoint_native::finish(false);
        r.continue_writer.reset();r.rejoin_writing=false;
        if(r.package&&r.package->base.generation==generation)
            notify("Loaded common campaign verified. Open Cooperative to invite returning players.",u8"Общая кампания подтверждена. Откройте «Кооператив», чтобы пригласить вернувшихся игроков.");
        else fail();
    }catch(...){personal_checkpoint_native::finish(false);fail();}
}
void menu_rejoin_export(std::uint64_t t){
    if(!private_route_native::menu_rejoin_waiting())return;
    const auto fail=[](){private_route_native::finish_menu_rejoin();r.rejoin_writing=false;
        notify("New location host snapshot not verified. Save a new marked host checkpoint manually.",
            u8"Снимок новой локации не подтверждён. Сохраните новую общую точку вручную.");};
    try{
        if(r.package){private_route_native::finish_menu_rejoin();return;}
        if(private_route_native::menu_rejoin_expired(t)||!menu_host_marked()||loaded_registry_bad||r.managed_frozen){fail();return;}
        if(!session()||native::ordinary_host_pending()||native_write_blocked()||!native_custody_clear()||
           !safe_save()||Device.Paused()||r.busy||r.committed||r.ticket||manual.held||!native::sync_members().empty())return;
        if(baseline_sequence==UINT32_MAX||!FS.path_exist("$game_saves$")){fail();return;}
        const auto slot=private_route_native::prepare_menu_rejoin(baseline_sequence+1);
        if(!slot){if(!private_route_native::menu_rejoin_waiting())fail();return;} // actual owner may not be ready yet
        const auto* path=FS.get_path("$game_saves$")->m_Path;
        if(!path||std::strlen(path)+slot->size()+5+std::strlen(SAVE_EXTENSION)>=sizeof(string_path)){fail();return;}
        r.rejoin_writing=true;const auto generation=baseline_sequence;
        host_save_started();
        const bool wrote=const_cast<CALifeSimulator*>(ai().get_alife())->oxrmp_checkpoint(slot->c_str(),true);
        const bool entered=private_route_native::menu_rejoin_entered();
        if(wrote&&entered)host_save_completed();else personal_checkpoint_native::finish(false);
        if(!r.package||r.package->base.generation<=generation){fail();return;}
        private_route_native::finish_menu_rejoin();r.rejoin_writing=false;
        notify("New native host location checkpoint verified. A fresh remote offer may be opened.",
            u8"Новая общая точка хоста подтверждена. Можно открыть новый снимок входа.");
    }catch(...){personal_checkpoint_native::finish(false);fail();}
}
void rejoin_export(std::uint64_t t){
    const bool manual_ready=!r.rejoin&&r.manual_rejoin&&r.manual_rejoin->ready();
    const bool arrival=!r.rejoin&&!manual_ready&&private_route_native::arrival_rejoin_waiting();
    if(!r.rejoin&&!manual_ready&&!arrival)return;
    if(arrival&&!r.rejoin_until)r.rejoin_until=t+managed_rejoin_timing::host_export_ms;
    const auto fail=[arrival](){
        if(arrival)private_route_native::invalidate();
        r.rejoin.reset();r.manual_rejoin.reset();r.rejoin_writing=false;r.rejoin_until=0;
        notify("New common join snapshot not verified. Load or save a verified host checkpoint manually before reconnecting.",
               u8"Новый общий снимок входа не подтверждён. Загрузите или сохраните проверенную точку хоста вручную перед подключением.");
    };
    try{
    if(!session()||t>=r.rejoin_until||r.managed_frozen||loaded_registry_bad||typed_story_unsafe()){fail();return;}
    if(r.package){if(arrival)private_route_native::invalidate();r.rejoin.reset();r.manual_rejoin.reset();r.rejoin_until=0;return;} // a newer manual writer already won
    if(native_write_blocked()||!native_custody_clear()||r.busy||r.committed||r.ticket||manual.held||native::ordinary_host_pending()||
       checkpoints::travel_active()||!safe_save()||Device.Paused())return;
    if(!native::companion_authority().open())return; // stock world barrier opens on the following fresh owner frame
    const auto ctx=observer_context(false,r.rejoin&&r.rejoin->authenticated_remote());const auto loaded=host_loaded_checkpoint();
    // A native map can finish its stock file load before the actual local
    // actor/CSE/scene ownership and old private teardown become observable.
    // Wait inside the bounded post-load window; absence is never a grant,
    // but that temporary frame must not burn the valid destination receipt.
    if(!ctx||!loaded||!private_owner_retired())return;
    if(baseline_sequence==UINT32_MAX||!FS.path_exist("$game_saves$")){fail();return;}
    const host_only_rollback::StockFacts facts{loaded->world,loaded->campaign,loaded->key,loaded->actor};
    const auto slot=arrival?private_route_native::prepare_arrival_rejoin(baseline_sequence+1):
        manual_ready?r.manual_rejoin->prepare(*ctx,facts,baseline_sequence+1):r.rejoin->prepare(*ctx,facts,baseline_sequence+1);
    const auto* path=FS.get_path("$game_saves$")->m_Path;
    if(!slot||!path||std::strlen(path)+slot->size()+5+std::strlen(SAVE_EXTENSION)>=sizeof(string_path)){fail();return;}
    r.rejoin_writing=true;
    const auto generation=baseline_sequence;
    host_save_started(); // actual independent group from the exact stock input
    const bool wrote=const_cast<CALifeSimulator*>(ai().get_alife())->oxrmp_checkpoint(slot->c_str(),true);
    const bool entered=arrival?private_route_native::arrival_rejoin_entered():
        manual_ready?(r.manual_rejoin&&r.manual_rejoin->entered()):(r.rejoin&&r.rejoin->entered());
    if(wrote&&entered)host_save_completed();
    else personal_checkpoint_native::finish(false);
    if(arrival)private_route_native::finish_arrival_rejoin();
    // Disk writer may have succeeded but group/lineage or publication failed.
    // The pinned original recovery slot remains; never retry the same slot.
    if(!r.package||r.package->base.generation<=generation){fail();return;}
    r.rejoin.reset();r.manual_rejoin.reset();r.rejoin_writing=false;r.rejoin_until=0;
    notify("A fresh common host snapshot is verified. Guests can reconnect to this exact level.",
           u8"Новый общий снимок хоста подтверждён. Игроки могут подключиться к этой локации снова.");
    }catch(...){personal_checkpoint_native::finish(false);fail();}

}
}
bool host_recovery_key() noexcept{
    using namespace impl;
    if(!observer_recovery.offered())return observer_recovery.queued()||observer_recovery.fenced();
    try{
        const auto ctx=recovery_context();const auto slot=observer_recovery.proposed_slot();
        if(!ctx||ticket_id==UINT32_MAX||!safe_recovery_slot(slot)||!observer_recovery.current_dead(*ctx,observer_life(g_actor->GetfHealth()),now())){
            observer_recovery.clear();notify("Host recovery refused: the exact dead owner was lost.",u8"Откат хоста отклонён: исходное состояние хоста недоступно.");return true;}
        const auto ticket=observer_tag|++ticket_id;
        const auto cmd=observer_recovery.prepare(*ctx,observer_life(g_actor->GetfHealth()),directory(),ticket,now());
        if(!cmd){notify("Host recovery refused: the confirmed private checkpoint or exclusive slot is unavailable.",u8"Откат хоста отклонён: проверенная личная точка или выделенный слот недоступны.");return true;}
        FS.rescan_path(FS.get_path("$game_saves$")->m_Path,false);
        Engine.Event.Defer("Game:QuickLoad",size_t(xr_strdup(cmd->slot.c_str())),cmd->ticket);
        notify("Host recovery scheduled from the verified marked checkpoint.",u8"Начат откат хоста из проверенного помеченного сохранения.");
    }catch(...){observer_recovery.clear();Msg("! OXRMP: host-only recovery scheduling failed");}
    return true;
}
bool host_pinned_required() noexcept{return impl::observer_recovery.requires_pinned()||
    (impl::remote_manual&&impl::remote_manual->pinned());}
bool authorize(const char* local_slot,std::uint64_t ticket){
    using namespace impl;
    if(observer_ticket(ticket)){
        try{
            const auto ctx=recovery_context();
            if(!ctx||!local_slot||!safe_recovery_slot(local_slot)||!observer_recovery.authorize(*ctx,observer_life(g_actor->GetfHealth()),local_slot,ticket,now())){
                if(!observer_recovery.fenced())observer_recovery.clear();
                return false;
            }
            // This tag uses the stock QuickLoad path but never the legacy
            // rescue quorum. The actual engine input remains pinned by this
            // coordinator, while the ordinary world barrier seals authority.
            native::ordinary_load_begin();
            if(!native::ordinary_host_pending()||!session()||native::ground_generation()!=0){observer_recovery.event_ended(ticket);return false;}
            return true;
        }catch(...){observer_recovery.event_ended(ticket);return false;}
    }
    if(!ticket||ticket!=r.ticket||!local_slot||r.slot!=local_slot||r.authorized)return false;
    if(!session()||manual.held||!engine()||!r.committed||!file_ready(r.guest.current())){
        missing();return false;
    }
    // Only same-level pinned images are eligible for stock QuickLoad. The world GUIDs
    // were matched by admission, and the slot was generated in this very level.
    r.authorized=true;return true;
}
party_disk::Pinned loading(const char* slot) noexcept {
    using namespace impl;
    if(remote_manual&&remote_manual->pinned())return remote_manual->loading(slot,native_reader_world(),now());
    if(observer_recovery.requires_pinned())return observer_recovery.loading(slot);
    return slot&&r.authorized&&r.ticket&&r.slot==slot?r.held:party_disk::Pinned{};
}
bool recovery_image(const char* slot,const void* bytes,std::size_t n,bool tagged) noexcept{
    using namespace impl;
    // A rejected automatic OR voted pinned image must not fall through
    // into the ordinary load setup, mutate the recovery state, or reach
    // stock ALife unload. The post-input hook independently checks that
    // the exact selected read was consumed before destructive stock I/O.
    if(observer_recovery.requires_pinned()&&!observer_recovery.input(slot,bytes,n,tagged))return false;
    if(remote_manual&&remote_manual->pinned()&&!remote_manual->input(slot,bytes,n,tagged,native_reader_world(),now()))return false;
    remote_save_retry.reset();deferred_stock_saves.clear();stock_save_result.reset();cancelled_cross_reply.reset(); // actual stock reader supersedes previous uncommitted detached state
    menu_continue.reset(); // old reader/intent cannot survive a different actual stock input
    const bool explicit_continue=menu_session::take_native_continue_entry();
    menu_continue_reading=explicit_continue;
    menu_new_game.reset(); // actual unrelated stock reader cannot become first-new-game authority
    (void)menu_session::take_native_create_entry();
    // All non-pinned native readers discard an old automatic offer.
    if(!observer_recovery.requires_pinned()){observer_recovery.clear();observer_actor_until=0;}
    r.managed_schedule=r.managed_revoke=false;
    r.rejoin.reset();r.rejoin_writing=false;r.rejoin_until=0;cold_load.reset();
    // Expected live arrival must consume the exact sealed exclusive bytes
    // before native unload. An unrelated ordinary/rollback load drops the
    // route token but may establish its own exact stock loaded group.
    const bool private_input=private_route_native::load_input(slot,bytes,n,tagged);
    // This callback runs before unloading ALife even for ordinary same-map QuickLoad.
    personal_checkpoint_native::finish(false);
    managed_guest_attribution::begin_native_load(); // actual stock input, not a local candidate file
    ground_native::reset_stock_world(); // never inherit public placement identity across a real stock reader
    pending_inventory::native_shutdown(); // a real native load replaces uncommitted custody, even on the same level
    fence_local(true);r.baseline.clear();loaded_lineage={}; // no inherited authorization during a native restore
    private_loaded.clear();
    const auto* role=menu_session::launch_value("OXRMP_MODE");
    // Stock loading may occur before the shared host endpoint is ready.
    // Retain exact inert stock byte receipt before the title may select
    // Host. The actual completed marker/registry/graph still decides whether
    // this reader is a loaded checkpoint; normal solo files get no grant.
    const bool local_reader=private_input&&CallOfPripyatMode&&private_loaded.begin(slot,bytes,n,native_reader_world());
    const bool native_input=local_reader&&host_package_requested()&&role&&!std::strcmp(role,"host");
    if(explicit_continue&&native_input&&!dropin_local::opt_in()&&!tagged&&!native::session_ready()&&
       !private_route_native::arrival_rejoin_waiting()&&!remote_manual&&slot&&remote_manual_load::local_slot_ok(slot)){
        try{menu_continue=MenuContinue{slot,native_reader_world(),now()+managed_rejoin_timing::native_load_ms};}catch(...){menu_continue.reset();}
    }
    // Title/cold host load is a native read with no prior live network owner.
    // It may be a selected older save; absence of a session is NOT permission
    // to use the newest disk candidate. Require the exact existing group
    // or an explicit first mode with no private namespace at reader start.
    if(native_input&&dropin_local::opt_in()&&!tagged&&!native::session_ready()&&!r.manual_rejoin&&!cross_load&&
       pending_inventory::managed_requested()&&menu_session::wants_campaign()&&checkpoint_options::shared()){
        try{
            const auto transfer=dropin_local::configured();
            if(g_pGameLevel&&dropin_local::io::separate(transfer,directory()))
                cold_load=manual_shared_rejoin::ColdLoad::input(slot,transfer,private_route_native::scene_serial(&Level()),now(),pending_inventory::managed_first_kit());
        }catch(...){cold_load.reset();}
    }
    if(r.manual_rejoin){
        const auto authority=native::companion_authority();
        if(!native_input||tagged||!g_pGameLevel||!Level().Server||!authority.endpoint||
           !r.manual_rejoin->input(slot,authority.session,native::campaign_level(),&Level(),Level().Server,
                 native::ordinary_host_pending()&&!authority.world,tagged,now()))r.manual_rejoin.reset();
    }
    if(cross_load){
        const auto birth=private_route_native::scene_serial(g_pGameLevel?static_cast<const void*>(&Level()):nullptr);
        const auto receipt=native_input?checkpoint_file::fingerprint(bytes,n):0;
        if(!native_input||!cross_load->input(slot,birth,receipt,n,tagged,now()))cross_load.reset();
    }
    if(!tagged)native::ordinary_load_begin(); // also covers direct native loads not using QuickLoad
    return slot&&bytes&&manual.held&&manual.slot==slot&&manual.held->bytes.size()==n&&
        std::memcmp(bytes,manual.held->bytes.data(),n)==0;
}
void loaded(const char* slot,const party_disk::Pinned& bytes,bool matched) noexcept {
    using namespace impl;
    managed_emission_native_history_loaded(); // this is the completed native load, not a save/fence request
    menu_continue_reading=false; // the original load succeeded; failed fallback can no longer consume this attempt
    // The pinned stock callback runs only after successful native load,
    // groups().on_after_game_load and VERIFY(graph().actor()). Bind receipt
    // to the actual loaded graph actor and level; never a requested map.
    std::optional<pending_inventory::LoadedCheckpoint> actual;
    std::string destination;std::uint32_t loaded_graph=UINT32_MAX,loaded_node=UINT32_MAX;
    try{
        const auto* sim=ai().get_alife();const auto* graph=ai().get_game_graph();
        const auto* actor=sim?sim->graph().actor():nullptr;
        // A complete read witness is itself durable admission evidence.
        // Never install it before proving actual canonical ALife ownership:
        // refusing only the local `actual` copy left stale complete_ available
        // to startup_source() by reused world/actor ID on a later frame.
        if(loaded_registry_bad||!actor||!graph||!actor->m_bALifeControl||sim->objects().object(actor->ID,true)!=actor||!graph->valid_vertex_id(actor->m_tGraphID))private_loaded.clear();
        else{
            const auto& levels=graph->header().levels();const auto at=levels.find(graph->vertex(actor->m_tGraphID)->level_id());
            const char* name=at==levels.end()?nullptr:at->second.name().c_str();
            if(!name||!*name)private_loaded.clear();
            else{
                const auto world=campaign_world::capture();const auto level=campaign_level_id(std::string("openxray16:")+name);
                const auto reader=native_reader_world();
                if(private_loaded.finish(slot,loaded_lineage,world,level,actor->ID,reader)){
                    actual=private_loaded.current(loaded_lineage,world,level,actor->ID,reader);
                    if(actual){destination=name;loaded_graph=actor->m_tGraphID;loaded_node=actor->m_tNodeID;}
                }
            }
        }
    }catch(...){actual.reset();private_loaded.clear();}
    if(!managed_attribution_load_completed()){actual.reset();private_loaded.clear();Msg("! OXRMP: invalid or foreign native attribution history; shared rejoin withheld");}
    if(!private_route_native::loaded_checkpoint(actual,destination.c_str(),loaded_graph,loaded_node)){actual.reset();private_loaded.clear();}
    if(menu_continue){
        const auto reader=native_reader_world();
        if(bytes||!actual||!slot||menu_continue->slot!=slot||actual->actor!=0||!(actual->reader==reader)||
           reader.scene!=menu_continue->before.scene||reader.load!=menu_continue->before.load+1||now()>=menu_continue->deadline)
            menu_continue.reset();
        else{menu_continue->selected=*actual;menu_continue->deadline=now()+managed_rejoin_timing::host_export_ms;}
    }
    if(cold_load){
        try{
            const auto* label=menu_session::launch_value("OXRMP_MANIFEST");
            const auto birth=private_route_native::scene_serial(g_pGameLevel?static_cast<const void*>(&Level()):nullptr);
            // An expected arrival has its own stronger stock source/target
            // witness; never use cold startup as a fallback for that route.
            if(bytes||!actual||!label||party_profile::reserved(label)||private_route_native::arrival_rejoin_waiting()||cross_load) cold_load.reset();
            else{
                const Profile target{Game::call_of_pripyat,std::string("openxray16:")+destination,party_profile::manifest(actual->world,label),wire_version};
                if(!cold_load->loaded(slot,target,{actual->world,actual->campaign,actual->key,actual->actor},birth,now()))cold_load.reset();
            }
        }catch(...){cold_load.reset();}
    }
    if(cross_load){
        const auto birth=private_route_native::scene_serial(g_pGameLevel?static_cast<const void*>(&Level()):nullptr);
        if(bytes||!actual||!cross_load->loaded({actual->world,actual->campaign,actual->key,actual->actor},birth))cross_load.reset();
    }
    if(remote_manual&&remote_manual->pinned()){
        if(actual&&remote_manual->read_complete(slot,bytes,*actual,now())&&
           remote_live_group_save::Capture::carry_rollback_first(remote_manual->source(),remote_manual->target().package(),
               remote_manual->target().transfer(),remote_manual->prior_reader(),*actual)){
            r.managed_frozen=false;native::ordinary_load_verified();
        }else{
            remote_manual->fail();private_loaded.clear();r.managed_frozen=true;
            try{notify("Common-load custody could not be fully verified. Shared rejoin withheld.",u8"Личная группа при общей загрузке не подтверждена. Переподключение отложено.");}catch(...){}
        }
        return;
    }
    if(observer_recovery.requires_pinned()){
        if(actual&&observer_recovery.stock_loaded(slot,bytes,{actual->world,actual->campaign,actual->key,actual->actor}))
            native::ordinary_load_verified(); // do not reopen until fresh, matching stock CActor returns
        else{observer_recovery.invalidate();private_loaded.clear();}
        return;
    }
    if(!bytes){
        if(r.manual_rejoin&&(!actual||!r.manual_rejoin->loaded({actual->world,actual->campaign,actual->key,actual->actor}))){
            r.manual_rejoin.reset();
            try{notify("Loaded stock save has no exact private party group. Automatic rejoin withheld.",
                   u8"В загруженном сохранении нет подтверждённой личной группы. Автоматическое подключение отложено.");}catch(...){}
        }
        r.managed_frozen=false; // regular local recovery verified by the stock reader
        native::ordinary_load_verified(); // after stock load(), groups and VERIFY(graph().actor())
        if(matched){manual.verified=true;manual.epoch=native::connection_epoch();}
        if(r.guest.current().session)r.unmanaged_load=true;
        return;
    }
    if(r.authorized&&r.held==bytes&&slot&&r.slot==slot)r.observed_load=true;
}
void event_ended(std::uint64_t ticket) noexcept{
    using namespace impl;
    if(observer_ticket(ticket)){
        if(observer_recovery.event_ended(ticket))observer_actor_until=now()+managed_rejoin_timing::native_load_ms;
        else{private_loaded.clear();Msg("! OXRMP: host-only recovery lacked a verified stock load receipt; world remains fenced");}
        return;
    }
    r.authorized=false;r.event_returned=true;
}
void reset() noexcept{using namespace impl;if(!remote_manual||!remote_manual->carry_reset())cancel_remote_manual();personal_checkpoint_native::finish(false);owner_epoch=0;fence_local();if(observer_recovery.fenced())private_loaded.clear();observer_recovery.clear();observer_actor_until=0;try{if(uncertain_departure())lock();r=Runtime{};}catch(...){r.ticket=0;r.authorized=false;}}
bool recovery_required() noexcept {
    using namespace impl;
    return menu_session::wants_campaign() && (loaded_registry_bad || r.managed_frozen || managed_clock_change::checkpoint_blocked() || managed_scripted_emission::checkpoint_faulted() || pending_inventory::managed_checkpoint_faulted() || managed_sleep::faulted() || (native::is_host()&&native::shared_campaign()&&managed_guest_attribution::ledger().faulted()) || bool(manual.held) || observer_recovery.fenced() || (!session()&&uncertain_departure()));
}
bool blocks_travel() noexcept {
    using namespace impl;
    return menu_session::wants_campaign() && (typed_story_unsafe()||native::ordinary_host_pending()||r.busy||r.committed||recovery_required());
}
bool actions_blocked() noexcept {
    return blocks_travel() || (menu_session::wants_campaign() && checkpoints::travel_active());
}
bool loot_snapshot_only() noexcept {
    using namespace impl;
    if(typed_story_unsafe())return false;
    if(!r.busy || !session() || !engine() || !g_actor->g_Alive() || !(g_actor->GetfHealth()>0.f))return false;
    const bool host=native::is_host();
    // observed_load can be historical after a successful previous episode;
    // committed/ticket/event_returned cover every still-active native load.
    const bool unsafe=manual.held || r.committed || r.unmanaged_load || r.authorized ||
        r.event_returned || r.ticket || checkpoints::travel_active();
    return ground_gate::passive(host,r.host.phase(),host?r.host.current():r.guest.current(),r.level,true,r.busy,unsafe);
}
bool begin_travel(bool remote_carry){
    using namespace impl;
    if(!native::shared_campaign())return true;
    if(!native::is_host()||blocks_travel()||!disarm_travel(r.host,r.guest,now()))return false;
    if(remote_carry){
        // Authentic live-party route already completed the physical inverse.
        // Keep only the previous immutable group/package as recovery source
        // until actual stock departure. host_context refuses active travel;
        // the actual scene teardown still drops all old package authority.
        if(!r.package||!r.proof||!private_owner_retired()||native_write_blocked())return false;
        r.observer_checkpoint.fence();r.remote_death_source.reset();r.remote_arm_attempted=false;native::fence_dropin_base();origin::invalidate();
    }else fence_local();
    deferred_stock_saves.clear(); // confirmed stock departure has its own verified arrival writer
    observer_recovery.clear();observer_actor_until=0;r.baseline.clear();private_loaded.clear(); // the confirmed native route no longer names this snapshot
    r.rejoin.reset();r.manual_rejoin.reset();r.rejoin_writing=false;r.rejoin_until=0;
    manual_cross_load_cancel();cold_load.reset();r.life.stop();
    // Send invalidation on the reliable channel before the local route request.
    for(const auto& row:r.host.take())if(row.first!=1)native::rescue_send(row.first,row.second);
    if(r.held)notify("Location change: save again after arrival to enable party rollback.",
                     u8"Переход: после прибытия сохранитесь снова для общего отката.");
    r.held.reset();r.previous={};r.slot.clear();return true;
}
bool awaiting_actor() noexcept{
    using namespace impl;
    return native::ordinary_host_pending() || (session()&&r.committed&&r.busy&&!manual.held&&now()<r.actor_until);
}
void tick(){
    using namespace impl;
    if(!bind()){if(r.epoch)reset();return;}
    owner_epoch=(native::is_host()&&session())?r.epoch:0;
    const auto t=now();
    // Reconcile the persistent native history fault to this actual owner
    // immediately after a transport rebind. This revokes stale offers, never
    // invents a terminal edge, and leaves an existing verified rollback
    // request untouched. Only the completed native stock load clears it.
    if(native::is_host()&&managed_scripted_emission::checkpoint_faulted()&&!r.managed_frozen){
        r.managed_frozen=r.managed_revoke=true;r.managed_schedule=false;
        try{notify("Scripted emission result could not be verified. Load the previous verified host checkpoint.",
                   u8"Результат сценарного выброса не подтверждён. Загрузите предыдущее проверенное сохранение хоста.");}catch(...){}
    }
    if(r.managed_revoke){r.managed_revoke=false;
        if(r.managed_schedule)cancel_remote_manual(); // actual terminal edge supersedes manual vote
        fence_local();r.baseline.clear();}
    if(native::ordinary_host_pending()){
        if(observer_recovery.awaiting_live()){
            // Host ordinary-load gate remains closed until actual stock owner
            // and the exact durable group both match; not merely a map name.
            if(t>=observer_actor_until){observer_recovery.invalidate();private_loaded.clear();}
            else if(const auto ctx=recovery_context(true)){
                if(private_owner_retired()&&observer_recovery.finish(*ctx,observer_life(g_actor->GetfHealth()))){
                    r.rejoin=observer_recovery.take_resume();
                    if(r.rejoin&&r.rejoin->authenticated_remote()&&!remote_live_group_save::first_bank().empty()){
                        const auto loaded=private_loaded.current(loaded_lineage,ctx->owner.world,ctx->owner.level,ctx->owner.actor_id,native_reader_world());
                        // A real automatic rollback already verified exact
                        // pinned native bytes and all enrolled profiles. An
                        // unchanged unused first receipt is narrower still:
                        // it must span only the actual single stock load.
                        const auto& exact=r.rejoin->restored_package();
                        if(!loaded||!loaded->reader.load||!remote_live_group_save::Capture::carry_rollback_first(exact,exact,
                               r.rejoin->restored_transfer(),{loaded->reader.scene,loaded->reader.load-1},*loaded)){
                            r.rejoin.reset();private_loaded.clear();observer_actor_until=0;r.managed_frozen=true;
                            notify("Rollback custody could not be fully verified. Load a verified common save.",
                                u8"Личная группа при откате не подтверждена. Загрузите проверенное общее сохранение.");return;
                        }
                    }
                    if(r.rejoin)r.rejoin_until=t+managed_rejoin_timing::host_export_ms;
                    native::ordinary_load_actor(true);observer_actor_until=0;r.managed_frozen=false;
                    if(!r.rejoin)notify("Host checkpoint restored. Save again to verify a new shared snapshot before reconnecting observers.",
                        u8"Сохранение хоста восстановлено. Сохранитесь заново для общего снимка и повторного подключения наблюдателей.");
                }else{private_loaded.clear();Msg("! OXRMP: host recovery actor/group did not match; world remains fenced");}
            }
        }else if(r.manual_rejoin&&r.manual_rejoin->awaiting_live()){
            // Old protected owner was already retired by the actual stock
            // QuickLoad. The loaded durable group and the first matching
            // living native replacement actor must agree before unfreezing.
            if(r.manual_rejoin->expired(t)){
                r.manual_rejoin.reset();native::ordinary_load_actor(matching_host_actor());
            }else if(const auto ctx=observer_context(true)){
                const auto loaded=private_loaded.current(loaded_lineage,ctx->owner.world,ctx->owner.level,ctx->owner.actor_id,native_reader_world());
                if(loaded&&private_owner_retired()&&observer_life(g_actor->GetfHealth())==host_only_rollback::Life::alive&&
                   r.manual_rejoin->restore(*ctx,{loaded->world,loaded->campaign,loaded->key,loaded->actor},t)){
                    r.rejoin_until=t+managed_rejoin_timing::host_export_ms;native::ordinary_load_actor(true);
                }else{
                    r.manual_rejoin.reset();native::ordinary_load_actor(matching_host_actor());
                    notify("Loaded host owner or private group did not match. No automatic rejoin.",
                           u8"Хост или личная группа не совпали с сохранением. Автоматического подключения нет.");
                }
            }
        }else if(!observer_recovery.fenced())native::ordinary_load_actor(matching_host_actor());
    }
    if(native::is_host())r.host.tick(native::sync_members(),t);
    if(r.unmanaged_load){r.unmanaged_load=false;missing();}
    if(r.retry){
        if(t-r.retry_at>=5000){r.retry.reset();missing();}
        else if(send(*r.retry))r.retry.reset();
    }
    for(const auto& m:native::rescue_take()){
        if(native::is_host())r.host.receive(m.first,m.second,t);
        else if(m.first==1)command(m.second);
    }
    // Ordered host commands are also consumed by the host's own guest-side file gate.
    if(native::is_host()){
        for(auto& row:r.host.take()){
            if(row.first==1)command(row.second);
            else native::rescue_send(row.first,row.second); // no sent packet counts as an acknowledgement
        }
    }
    if(r.committed&&r.busy&&r.actor_until&&t>=r.actor_until){missing();return;}
    if(!engine()){
        r.observer_checkpoint.fence();if(observer_recovery.offered()||observer_recovery.queued())observer_recovery.clear();return;
    }
    const float hp=g_actor->GetfHealth();
    if(r.managed_schedule){
        r.managed_schedule=false;
        // Native role inverse has completed. Never load across a surviving
        // local guest actor or while a second CSE/client is still staged.
        // The life edge may have come from the pre-save/travel guard, not
        // frame_managed. Its exact row is then still present. We have left
        // the callback stack now; synchronously retire the old native owner
        // before verifying that no private object/client can cross QuickLoad.
        if(native_guest_host_runtime::retire_for_recovery()&&Level().Server&&Level().Server->GetClientsCount()==1&&observer_recovery.automatic()&&observer_recovery.offered()
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
           &&!Level().Objects.OXRMP_HasHostParticipantRow()
#endif
        )
            (void)host_recovery_key();
        else{
            observer_recovery.clear();
            notify("Companion rollback could not verify retirement. Load a verified host save.",
                   u8"Не подтверждено отключение напарника. Загрузите проверенное сохранение.");
        }
    }
    // A real native host death fences old pending bodies immediately. Only
    // a current paired role or explicit local confirmation can schedule the pinned event;
    // no pending observer becomes a rescue Ready participant.
    if(observer_recovery.offered()||observer_recovery.queued()){
        const auto ctx=recovery_context();
        if(!ctx||!observer_recovery.current_dead(*ctx,observer_life(hp),t))observer_recovery.clear();
    }
    if(const auto owner=observer_owner(false,remote_death_mode())){
        if(const auto notice=r.observer_checkpoint.observe(*owner,observer_life(hp),t)){
            auto confirmed=r.observer_checkpoint.take_death(); // move exact writer proof before revocation
            if(remote_death_mode())cancel_remote_manual();
            fence_local();r.baseline.clear();
            if(notice->eligible&&confirmed&&observer_recovery.offer(std::move(*confirmed))){
                if(observer_recovery.automatic()){
                    r.managed_frozen=r.managed_schedule=true;
                    notify("Host died. Restoring the confirmed party checkpoint.",u8"Хост погиб. Восстанавливаем проверенную общую точку.");
                }else notify("Host died. Alt+Shift+R: restore the verified marked checkpoint. Observers must reconnect after a new save.",
                       u8"Хост погиб. Alt+Shift+R: загрузить проверенное общее сохранение. После отката сохранитесь и переподключите наблюдателей.");
            }else
                notify("Host died. No exact private checkpoint eligibility; observers disconnected. Load a verified host save.",
                       u8"Хост погиб. Общая локальная точка не подтверждена; наблюдатели отключены. Загрузите проверенное сохранение хоста.");
        }
    }else r.observer_checkpoint.fence();
    if(cross_load){
        if(cross_load->expired(t))cross_load.reset();
        else if(cross_load->awaiting_owner()&&native::companion_authority().open()&&!native::ordinary_host_pending()){
            const auto ctx=observer_context();
            if(ctx&&private_owner_retired()&&observer_life(hp)==host_only_rollback::Life::alive){
                const auto loaded=host_loaded_checkpoint();const auto birth=private_route_native::scene_serial(ctx->owner.scene);
                if(loaded)r.manual_rejoin=cross_load->adopt(*ctx,{loaded->world,loaded->campaign,loaded->key,loaded->actor},birth,t);
                cross_load.reset();
                if(r.manual_rejoin)r.rejoin_until=t+managed_rejoin_timing::host_export_ms;
                else notify("Loaded destination does not match the confirmed private party group. No automatic rejoin.",
                    u8"Загруженная локация не совпала с подтверждённой личной группой. Автоматического подключения нет.");
            }
        }
    }
    if(cold_load){
        if(cold_load->expired(t)||r.package||r.rejoin||r.manual_rejoin||cross_load||private_route_native::arrival_rejoin_waiting()||
           !checkpoint_options::shared()||r.managed_frozen||typed_story_unsafe())cold_load.reset();
        else if(cold_load->awaiting_owner()&&safe_save()&&!Device.Paused()&&native::companion_authority().open()&&!native::ordinary_host_pending()){
            const auto ctx=observer_context();
            if(ctx&&private_owner_retired()&&observer_life(hp)==host_only_rollback::Life::alive){
                try{
                    const auto loaded=host_loaded_checkpoint();const auto birth=private_route_native::scene_serial(ctx->owner.scene);
                    // Process-local epoch/generation reset at startup. A new
                    // local nonce keeps the exclusive writer distinct from
                    // an older process's reserved native save basename.
                    std::random_device random;
                    const auto writer_nonce=(std::uint64_t(random())<<32)^std::uint64_t(random());
                    if(loaded&&dropin_local::io::separate(ctx->transfer,directory()))
                        r.manual_rejoin=cold_load->adopt(*ctx,{loaded->world,loaded->campaign,loaded->key,loaded->actor},birth,t,writer_nonce);
                }catch(...){}
                cold_load.reset();
                if(r.manual_rejoin)r.rejoin_until=t+managed_rejoin_timing::host_export_ms;
                else notify("Cold host save has no matching loaded private group. Save a verified host checkpoint manually.",
                    u8"Личная группа загруженного сохранения хоста не подтверждена. Сохраните проверенную общую точку вручную.");
            }
        }
    }
    remote_manual_tick(t);
    menu_first_export(t);
    menu_continue_export(t);
    menu_rejoin_export(t);
    rejoin_export(t);
    if(!std::isfinite(hp))return;
    const bool alive=g_actor->g_Alive()&&hp>0.f;
    native::rescue_health(alive?static_cast<std::uint16_t>((std::max)(1l,std::lround((std::min)(1.f,hp)*1000.f))):0);
    r.life.sample(alive);
    const auto v=r.guest.current().verb;
    if(!manual.held&&r.held&&r.life.take(v==V::armed||v==V::finish))reply(V::death,r.held->receipt);
    if(r.event_returned){
        if(!r.observed_load){r.event_returned=false;missing();}
        else if(alive){r.event_returned=false;r.ticket=0;reply(V::loaded,r.held->receipt);}
    }
}
}
