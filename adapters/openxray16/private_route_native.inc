// Level.cpp owner stack only. Private group data travels through the exact
// exclusive stock arrival writer; this does NOT admit a guest or install an
// independent actor/backpack. The default observer/off paths never create Run.
#include "private_route_hooks.hpp"
#include "oxrmp/cop_campaign_maps.hpp"
#include "pending_inventory_hooks.hpp"
#include "menu_host_route.hpp"
namespace oxrmp::private_route_native {
namespace {
using Run=private_route_run::Run;
using Phase=Run::Phase;
using Source=private_route_run::Source;
using Capture=personal_checkpoint_native::Capture;
using State=personal_checkpoint_native::CaptureState;
namespace pr=personal_route_carry;
std::unique_ptr<Run> run;
std::optional<menu_host_route::Run> menu_run;
std::unique_ptr<menu_host_loaded_group::Travel> menu_group;
std::unique_ptr<remote_live_group_save::Travel> remote_group;
bool menu_writing=false;
std::optional<private_route_run::ArrivalExport> follow;
// Value-only reservation left by an actual committed departure. A failed
// replacement SceneLife may burn Run, but must not thereby turn the very
// same pending stock read into an ordinary mutable-file load.
std::optional<std::string> expected_departure;
private_route_run::SceneLife scenes;
const void* actual_scene()noexcept{return g_pGameLevel?static_cast<const void*>(&Level()):nullptr;}
void abort_unsealed(bool before_writer)noexcept{
    if(!run||run->phase()!=Phase::prepared)return;
    try{
        const auto* snapshot=run->source();if(snapshot){
            const auto source=*snapshot;const bool unchanged=before_writer&&run->cancel_before_writer(&pending_inventory::route_source_current);
            pending_inventory::finish_route_source(source,false,unchanged);
        }
    }catch(...){}
    run->invalidate();run.reset();scenes.clear();
}
std::optional<pr::Owner> fresh_owner(){
    const auto live=party_rollback::impl::observer_owner();
    const auto loaded=party_rollback::host_loaded_checkpoint();
    const auto authority=native::companion_authority();
    if(!scenes.destination(actual_scene())||!live||!loaded||!authority.open()||live->epoch!=authority.session||live->world_epoch!=authority.world||
       !(live->world==loaded->world)||live->level!=loaded->key.level||live->actor_id!=loaded->actor||!g_pGameLevel)return {};
    const Profile profile{Game::call_of_pripyat,std::string("openxray16:")+g_pGameLevel->name().c_str(),native::campaign_manifest(),wire_version};
    return pr::Owner{profile,loaded->world,loaded->campaign,live->epoch,live->world_epoch,live->actor_id,live->ready_guests};
}
}
// Only a host-approved, validated local route can reach this pre-fence stage.
// "unused" is the untouched off mode or pristine explicitly-first setup.
enum class Preparation{unused,captured,blocked};
Preparation prepare(const std::string& level_name,std::uint32_t graph,std::uint32_t node,const pr::Point& position,const pr::Point& angle,
                    std::uint64_t nonce,std::uint64_t changer,std::uint32_t transaction)noexcept{
    if(run||follow||menu_run||expected_departure)return Preparation::blocked;
    auto source=pending_inventory::prepare_route_source();
    if(source.capture.state==State::unused)return Preparation::unused;
    if(source.capture.state!=State::captured||!source.owner)return Preparation::blocked;
    try{
        auto target_profile=source.owner->profile;target_profile.adapter="openxray16:"+level_name;
        pr::Target target{std::move(target_profile),graph,node,position,angle};
        auto next=std::make_unique<Run>();
        if(scenes.capture_source(actual_scene())&&next->prepare(source,target,nonce,changer,transaction,party_rollback::impl::directory(),&pending_inventory::route_source_current)){
            run=std::move(next);return Preparation::captured;
        }
        scenes.clear();
    }catch(...){scenes.clear();}
    // No travel/authority fence has been requested yet. Thaw only if exact
    // current private source owner/state still matches, otherwise fail closed.
    pending_inventory::finish_route_source(source,false,true);
    return Preparation::blocked;
}
void cancel_before_writer(bool untouched_native=false)noexcept{
    menu_group.reset();
    if(untouched_native&&remote_group)
        party_rollback::impl::remember_cancelled_remote_route(std::move(remote_group));
    else remote_group.reset();
    abort_unsealed(true);
}
bool seal(const std::optional<native_arrival_writer::Proof>& proof)noexcept{
    if(!run||run->phase()!=Phase::prepared||!run->source())return false;
    try{
        const auto source=*run->source();
        const bool sealed=proof&&run->seal(*proof,&pending_inventory::route_source_frozen);
        const bool retired=pending_inventory::finish_route_source(source,sealed,false);
        if(sealed&&retired)return true;
    }catch(...){abort_unsealed(false);}
    if(run){run->invalidate();run.reset();scenes.clear();}
    return false;
}
// Called before the actual route freezes transport and clears loaded-reader
// state. Only an already exact dormant group can accompany the stock writer.
bool prepare_menu_host(const std::string& target,std::uint64_t nonce,std::uint64_t changer,std::uint32_t transaction)noexcept{
    try{
        if(run||follow||menu_run||menu_group||remote_group||expected_departure||!party_rollback::menu_host_marked())return false;
        const auto transfer=party_rollback::host_package_directory();
        if(menu_host_route::no_private_members(transfer)){
            if(!party_rollback::impl::private_owner_retired()||party_rollback::native_write_blocked()||!party_rollback::native_custody_clear())return false;
            // A claimed marker can survive a failed initial stock writer.
            // That is not proof of a shared campaign checkpoint, even when
            // nobody has enrolled. Require an actual completed source
            // export on disk, OR the exact completed marked native reader.
            if(party_rollback::impl::r.package){
                const auto source=party_rollback::host_live_package_proof();const auto disk=dropin_local::discover(transfer);
                return source&&disk&&dropin_local::same(*disk,source->package)&&
                    bool(dropin_local::detail::load_image(transfer,source->package));
            }
            const auto loaded=party_rollback::impl::menu_loaded_group_scope(true);
            return loaded&&loaded->transfer==transfer;
        }
        // A valid vertex in the host's graph does not mean that our
        // managed guest can enter that level. Reject before capture retires
        // the live cohort. A never-enrolled host retains the stock path above.
        if(!cop_campaign_maps::has_name(target))return false;
        if(!party_rollback::native_custody_clear())return false;
        if(party_rollback::impl::r.package){
            remote_group=party_rollback::impl::capture_remote_travel(target,nonce,changer,transaction);
            return bool(remote_group); // real live+detached Handoff proof, not older dormant loaded data
        }
        if(party_rollback::native_write_blocked())return false;
        const auto scope=party_rollback::impl::menu_loaded_group_scope(true);
        if(!scope||scope->transfer!=transfer)return false;
        auto profile=scope->profile;profile.adapter="openxray16:"+target;
        auto group=menu_host_loaded_group::Travel::begin(*scope,std::move(profile),nonce,changer,transaction);
        if(!group)return false;
        menu_group=std::make_unique<menu_host_loaded_group::Travel>(std::move(*group));
        return true;
    }catch(...){menu_group.reset();remote_group.reset();return false;}
}
bool remote_menu_carry()noexcept{return bool(remote_group);}
bool seal_menu_host(const std::optional<native_arrival_writer::Proof>& proof)noexcept{
    try{
        if(!proof||run||follow||menu_run||expected_departure||!party_rollback::menu_host_marked()||
           !native::sync_members().empty()||!party_rollback::impl::private_owner_retired()||
           ((menu_group||remote_group)&&(dropin_local::opt_in()||pending_inventory::managed_requested()||pending_inventory::route_enabled()))||
           (menu_group&&!menu_group->source_reader_current(party_rollback::impl::native_reader_world()))||
           (remote_group&&!remote_group->source_reader_current(party_rollback::impl::native_reader_world()))||
           !scenes.capture_source(actual_scene())){menu_group.reset();remote_group.reset();return false;}
        std::optional<remote_live_group_save::Images> retired;
        if(remote_group){
            retired=native_guest_host_runtime::detached_remote_checkpoint(remote_group->source());
            if(!retired){remote_group.reset();scenes.clear();return false;}
        }
        auto next=menu_host_route::Run::seal(*proof,party_rollback::impl::directory(),party_rollback::host_package_directory(),party_rollback::impl::now(),
            std::move(menu_group),std::move(remote_group),std::move(retired));
        if(!next){scenes.clear();return false;}
        menu_run.emplace(std::move(*next));return true;
    }catch(...){menu_group.reset();remote_group.reset();scenes.clear();return false;}
}
void departed(bool ok)noexcept{
    if(menu_run){
        try{
            if(ok&&scenes.departed(actual_scene())&&menu_run->departed()){expected_departure=menu_run->slot();return;}
        }catch(...){}
        invalidate();return;
    }
    if(!run)return;
    if(run->phase()==Phase::prepared){abort_unsealed(false);return;}
    // Preserve the intended exact local reserved slot even if an unexpected
    // old/new scene invalidates the usable route ticket after departure.
    if(ok&&run->phase()==Phase::sealed&&run->description()){
        try{expected_departure=pr::slot_name(*run->description());}
        catch(...){invalidate();return;}
    }
    if(!ok||!scenes.departed(actual_scene())||!run->departed(ok)){run->invalidate();run.reset();scenes.clear();}
}
void invalidate()noexcept{
    follow.reset();menu_run.reset();menu_group.reset();remote_group.reset();menu_writing=false;
    abort_unsealed(false);
    if(run){run->invalidate();run.reset();}
    scenes.clear();
}
void abandon_arrival_input()noexcept {
    // Actual failed expected reader/new game; the previously sealed common
    // save is still available for an explicit later ordinary recovery.
    expected_departure.reset();invalidate();
}
std::uint64_t scene_serial(const void* scene)noexcept{return scenes.serial(scene);}
void scene_birth(const void* scene)noexcept{
    if(!scenes.birth(scene))invalidate();
}
void scene_teardown(const void* scene,bool retiring)noexcept{
    // Stock calls both net_Stop and ~CLevel. Preserve repeated retirement
    // ONLY of the exact old CLevel birth, even after normal State was reset.
    if((menu_group||remote_group)&&retiring){menu_group.reset();remote_group.reset();invalidate();return;}
    if((run||follow||menu_run)&&!scenes.teardown(scene,retiring))invalidate();
}
bool requires_arrival_pin(const char* slot)noexcept{
    // Do not turn a wrong-thread attempt into an ordinary disk fallback.
    return (expected_departure&&slot&&*expected_departure==slot)||
        (run&&run->requires_reader(slot));
}
party_disk::Pinned loading_image(const char* slot)noexcept{
    if(menu_run){
        return expected_departure&&slot&&*expected_departure==slot&&scenes.destination(actual_scene())?
            menu_run->pin(slot,party_rollback::impl::now()):party_disk::Pinned{};
    }
    if(!expected_departure||!slot||*expected_departure!=slot||!run||!run->owner_thread()||!run->expected_slot(slot)||
       !scenes.destination(actual_scene())||run->phase()!=Phase::departing)return {};
    return run->pin_input(slot);
}
bool arrival_input_consumed(const char* slot)noexcept{
    if(menu_run)return expected_departure&&slot&&*expected_departure==slot&&scenes.destination(actual_scene())&&menu_run->consumed();
    return expected_departure&&slot&&*expected_departure==slot&&
        run&&run->owner_thread()&&run->expected_slot(slot)&&scenes.destination(actual_scene())&&run->phase()==Phase::read;
}
bool load_input(const char* slot,const void* bytes,std::size_t n,bool tagged)noexcept{
    if(menu_run){
        if(!expected_departure||!slot||*expected_departure!=slot){abandon_arrival_input();return true;}
        if(tagged||!scenes.destination(actual_scene())||!menu_run->input(slot,bytes,n,party_rollback::impl::now())){invalidate();return false;}
        return true;
    }
    if(follow){abandon_arrival_input();return true;} // a different actual native load ends this writer intent
    if(!run){
        if(expected_departure&&slot&&*expected_departure==slot)return false;
        expected_departure.reset();return true; // actual unrelated ordinary reader
    }
    // The Gate's exact source owner thread may not be silently replaced by
    // an unrelated loader thread. Do not treat that mismatch as an ordinary
    // unrelated-slot load and thereby bypass the exact-byte route check.
    if(!run->owner_thread()){invalidate();return false;}
    // This exact arrival already finished its stock reader and checked the
    // durable group. Any subsequent actual native read (even of the SAME
    // saved basename before our follow-up writer) is a new ordinary load,
    // not a second request to consume the old one-shot route permit.
    if(!expected_departure&&run->completed_reader()){abandon_arrival_input();return true;}
    const bool expected=run->expected_slot(slot);
    // An ordinary/different save or a rollback must discard the unconsumed
    // in-process route, and may establish its OWN exact loaded group instead.
    if(!expected){abandon_arrival_input();return true;}
    if(!expected_departure||!slot||*expected_departure!=slot||tagged||!scenes.destination(actual_scene())||
       run->phase()!=Phase::departing||!run->load_input(slot,bytes,n)){invalidate();return false;}
    return true;
}
bool loaded_checkpoint(const std::optional<pending_inventory::LoadedCheckpoint>& actual,
                       const char* level_name,std::uint32_t graph,std::uint32_t node)noexcept{
    if(menu_run){
        if(expected_departure&&scenes.destination(actual_scene())&&actual&&menu_run->loaded(*actual,graph,node,party_rollback::impl::now())){
            expected_departure.reset();return true;
        }
        abandon_arrival_input();return false;
    }
    if(!run){
        const bool unrelated=!expected_departure;
        expected_departure.reset();return unrelated;
    }
    try{
        if(scenes.destination(actual_scene())&&run->phase()==Phase::read&&actual&&level_name&&*level_name&&run->description()){
            auto profile=run->description()->target.profile;profile.adapter=std::string("openxray16:")+level_name;
            const pr::Loaded facts{profile,actual->world,actual->campaign,actual->key,actual->actor,graph,node};
            // Actual native loader supplies these facts only after stock groups
            // and graph actor/ALife registration verification, never from wire.
            if(run->loaded(facts,[&](const pr::Route&,const pr::Loaded& got){return got.actor==actual->actor&&
                got.world==actual->world&&got.campaign==actual->campaign&&pr::same_key(got.key,actual->key);})){expected_departure.reset();return true;}
        }
    }catch(...){}
    abandon_arrival_input();return false;
}
bool menu_rejoin_waiting()noexcept{return menu_run&&menu_run->waiting();}
bool menu_rejoin_expired(std::uint64_t now)noexcept{return !menu_run||menu_run->expired(now);}
namespace {
std::optional<save_world_witness::Scope> menu_fresh_scope(){
    if(!menu_run||!scenes.destination(actual_scene())||!party_rollback::menu_host_marked()||!native::session_ready()||
       native::ordinary_host_pending()||!native::sync_members().empty()||!party_rollback::impl::private_owner_retired()||
       !party_rollback::impl::safe_save()||!native::companion_authority().open()||!Level().Server||!g_actor||g_actor->ID()!=0)return {};
    const auto scope=party_rollback::host_writer_scope();if(!scope.valid()||scope.actor!=0||scope.members.size()!=1)return {};
    auto& host=*Level().Server;auto& sim=ai().alife();const auto* story=sim.graph().actor();const auto* local=host.GetServerClient();
    if(!story||!stock_story_actor_identity::exact(*g_actor,*story)||!local||
       !local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||story->owner!=local||story->owner->owner!=story||
       !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||story->ID!=0||Level().Objects.net_Find(0)!=g_actor||host.ID_to_entity(0)!=story||sim.objects().object(0,true)!=story)return {};
    return scope;
}
}
std::optional<std::string> prepare_menu_rejoin(std::uint32_t generation)noexcept{
    try{
        if(!menu_rejoin_waiting())return {};
        const auto owner=menu_fresh_scope();const auto loaded=party_rollback::host_loaded_checkpoint();
        if(!owner||!loaded)return {};
        auto slot=menu_run->prepare(*owner,*loaded,party_rollback::host_package_directory(),generation,party_rollback::impl::now());
        menu_writing=slot.has_value();return slot;
    }catch(...){return {};}
}
bool menu_rejoin_writing()noexcept{return menu_writing&&menu_run.has_value();}
bool enter_menu_rejoin_writer(const char* slot)noexcept{
    try{
        if(!menu_rejoin_writing())return false;
        const auto owner=menu_fresh_scope();const auto loaded=party_rollback::host_loaded_checkpoint();
        return owner&&loaded&&menu_run->enter(slot,*owner,*loaded,party_rollback::host_package_directory(),party_rollback::impl::now());
    }catch(...){return false;}
}
bool menu_rejoin_entered()noexcept{return menu_run&&menu_run->entered();}
void finish_menu_rejoin()noexcept{menu_run.reset();menu_writing=false;scenes.clear();}
bool arrival_rejoin_waiting()noexcept{
    return !follow&&run&&run->phase()==Phase::loaded&&pending_inventory::managed_requested();
}
std::optional<std::string> prepare_arrival_rejoin(std::uint32_t generation)noexcept{
    if(!arrival_rejoin_waiting())return {};
    try{
        const auto owner=fresh_owner();const auto loaded=party_rollback::host_loaded_checkpoint();
        if(!owner||!loaded||!run->source())return {};
        const auto& group=run->source()->capture.members;
        if(group.empty()||!std::all_of(group.begin(),group.end(),[](const auto& member){return pending_inventory::managed_checkpoint_state(member.state);}))return {};
        auto next=run->follow_writer(*owner,loaded->key,generation,[&](const pr::Route&,const pr::Owner& wanted){
            const auto now=fresh_owner();const auto actual=party_rollback::host_loaded_checkpoint();
            return now&&actual&&pr::same_owner(*now,wanted)&&pr::same_key(actual->key,loaded->key);
        });
        if(!next){invalidate();return {};}
        follow=std::move(next);run.reset(); // keep exact destination SceneLife until writer returns
        return follow->slot();
    }catch(...){invalidate();return {};}
}
bool enter_arrival_rejoin_writer(const char* slot)noexcept{
    if(!follow)return false;
    try{
        const auto owner=fresh_owner();const auto loaded=party_rollback::host_loaded_checkpoint();
        return owner&&loaded&&follow->enter(slot,*owner,loaded->key);
    }catch(...){return false;}
}
bool arrival_rejoin_entered()noexcept{return follow&&follow->entered();}
void finish_arrival_rejoin()noexcept{if(follow){follow.reset();scenes.clear();}}
std::optional<Capture> capture_for_writer()noexcept{
    if(follow){
        try{
            const auto owner=fresh_owner();const auto loaded=party_rollback::host_loaded_checkpoint();
            if(owner&&loaded)if(auto capture=follow->take(*owner,loaded->key))return capture;
        }catch(...){}
        invalidate();return Capture{State::blocked,{},{},{}};
    }
    if(!run)return {};
    try{
        const auto owner=fresh_owner();const auto loaded=party_rollback::host_loaded_checkpoint();
        if(owner&&loaded&&run->phase()==Phase::loaded){
            auto capture=run->writer(*owner,loaded->key,[&](const pr::Route&,const pr::Owner& wanted){
                const auto now=fresh_owner();const auto current=party_rollback::host_loaded_checkpoint();
                return now&&current&&pr::same_owner(*now,wanted)&&pr::same_key(current->key,loaded->key);
            });
            if(capture){run.reset();scenes.clear();return capture;}
        }
    }catch(...){}
    invalidate();return Capture{State::blocked,{},{},{}};
}
}
