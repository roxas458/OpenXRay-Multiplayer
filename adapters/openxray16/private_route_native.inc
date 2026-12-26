// Level.cpp owner stack only. Private group data travels through the exact
// exclusive stock arrival writer; this does NOT admit a guest or install an
// independent actor/backpack. The default observer/off paths never create Run.
#include "private_route_hooks.hpp"
#include "pending_inventory_hooks.hpp"
namespace oxrmp::private_route_native {
namespace {
using Run=private_route_run::Run;
using Phase=Run::Phase;
using Source=private_route_run::Source;
using Capture=personal_checkpoint_native::Capture;
using State=personal_checkpoint_native::CaptureState;
namespace pr=personal_route_carry;
std::unique_ptr<Run> run;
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
    if(run||follow||expected_departure)return Preparation::blocked;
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
void cancel_before_writer()noexcept{abort_unsealed(true);}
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
void departed(bool ok)noexcept{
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
    follow.reset();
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
    if((run||follow)&&!scenes.teardown(scene,retiring))invalidate();
}
bool requires_arrival_pin(const char* slot)noexcept{
    // Do not turn a wrong-thread attempt into an ordinary disk fallback.
    return (expected_departure&&slot&&*expected_departure==slot)||
        (run&&run->requires_reader(slot));
}
party_disk::Pinned loading_image(const char* slot)noexcept{
    if(!expected_departure||!slot||*expected_departure!=slot||!run||!run->owner_thread()||!run->expected_slot(slot)||
       !scenes.destination(actual_scene())||run->phase()!=Phase::departing)return {};
    return run->pin_input(slot);
}
bool arrival_input_consumed(const char* slot)noexcept{
    return expected_departure&&slot&&*expected_departure==slot&&
        run&&run->owner_thread()&&run->expected_slot(slot)&&scenes.destination(actual_scene())&&run->phase()==Phase::read;
}
bool load_input(const char* slot,const void* bytes,std::size_t n,bool tagged)noexcept{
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
bool arrival_rejoin_waiting()noexcept{
    return !follow&&run&&run->phase()==Phase::loaded&&pending_inventory::managed_requested();
}
std::optional<std::string> prepare_arrival_rejoin(std::uint32_t generation)noexcept{
    if(!arrival_rejoin_waiting())return {};
    try{
        const auto owner=fresh_owner();const auto loaded=party_rollback::host_loaded_checkpoint();
        if(!owner||!loaded||!run->source())return {};
        const auto& group=run->source()->capture.members;
        if(group.empty()||!std::all_of(group.begin(),group.end(),[](const auto& member){return pending_inventory::managed_state(member.state);}))return {};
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
