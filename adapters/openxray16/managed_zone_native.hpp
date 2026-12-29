#pragma once
#include "managed_zone_hooks.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "native_guest_host_runtime.hpp"
#include "host_agent_source.hpp"
#include "runtime_api.hpp"
#include "checkpoint_hooks.hpp"
#include "managed_zone_stock_native.hpp"
#include "managed_alife_switch_native.hpp"
#include <limits>
#include "managed_zone_damage.hpp"
#include "managed_gigant_stomp_native.hpp"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrPhysics/PHCharacter.h"
#include "xrEngine/xr_collide_form.h"
#include "xrPhysics/IPHWorld.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <typeinfo>
#include <vector>
#include <algorithm>
#endif
namespace oxrmp::managed_zone_native {
namespace {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
using Clock=std::chrono::steady_clock;
constexpr std::size_t source_capacity=64;
constexpr std::size_t owner_capacity=bootstrap::max_managed_guests;
constexpr std::size_t capacity=source_capacity*owner_capacity;
struct Hint {native_guest_actor::Observation actor;observer_control::Lease lease;std::uint64_t epoch{},step{};std::uint32_t frame{};std::uintptr_t scene{},physics{};Clock::time_point at;};
using Source=StockSource;
struct Pulse {Source source;native_guest_actor::Observation actor;observer_control::Lease lease;
    std::uint64_t epoch{},step{};std::uint32_t frame{};std::uintptr_t scene{},physics{};u64 capture_order{};};
// CRadioactiveZone (including original non-radiation fields) stores
// its original f_time_affected per actual touched stock actor. Keep the corresponding private scalar only, never add a
// protected CActor to stock touch/object vectors. No ordinary engine
// pointer is retained or dereferenced from this local numeric book.
struct RadioContact {Source source;native_guest_actor::Observation actor;observer_control::Lease lease;
    std::uint64_t epoch{},step{};std::uintptr_t scene{},physics{};float observed{},affected{};ALife::EHitType type{};};
// Only the actual Level owner frame has this lease/hint. Worker threads see
// an empty thread-local book. Everything retained is local numeric or weak
// lease evidence; no zone/guest/CSE pointer survives the stock callback.
thread_local std::vector<Hint> hints;
thread_local std::array<std::optional<Pulse>,capacity> pending;
// Same-frame completed original kick marker, independently bound to each
// exact native owner. This is separate from the zone phase/source map.
struct StompPulse {managed_gigant_stomp::Source source;Hint owner;u64 step{},capture_order{};};
thread_local std::array<std::optional<StompPulse>,capacity> stomp_pending;
thread_local std::array<std::optional<RadioContact>,capacity> radio_contacts;
thread_local std::array<std::uint16_t,source_capacity> seen{};
thread_local std::size_t seen_count{};
thread_local std::uint32_t seen_frame{};
thread_local std::uint64_t serial{},capture_order{};
std::atomic<std::uint64_t> destroy_revision{1};
std::uintptr_t addr(const void* p){return reinterpret_cast<std::uintptr_t>(p);}
bool allowed(){return native::is_host()&&native::shared_campaign()&&g_pGameLevel&&Level().game&&OnServer()&&IsGameTypeSingle()&&Level().Server&&Level().bReady&&g_actor&&g_actor->g_Alive()&&
    g_actor->getReady()&&!g_actor->getDestroy()&&Level().CurrentEntity()==g_actor&&Level().CurrentControlEntity()==g_actor&&!Device.Paused()&&!g_bRendering&&
    !Device.dwPrecacheFrame&&!runtime::campaign_actions_blocked()&&!checkpoints::travel_active()&&!native::ordinary_host_pending()&&
    physics_world()&&!physics_world()->Processing();}
bool hint_current(const Hint& hint){const auto now=Clock::now();return hint.lease.alive()&&now>=hint.at&&now-hint.at<std::chrono::milliseconds(150)&&allowed()&&
    hint.epoch==native::connection_epoch()&&hint.scene==addr(g_pGameLevel)&&hint.physics==addr(physics_world());}
bool hints_current(){return !hints.empty()&&hints.size()<=owner_capacity&&std::all_of(hints.begin(),hints.end(),[](const auto& h){return hint_current(h);});}
std::optional<Source> owned_shape(CCustomZone& zone){
    // Only the independently verified exact common, hairs or radiation
    // stock class. No moving subclass/campfire/generic zone implementation.
    if(!managed_zone_stock::family(zone)||!zone.IsEnabled()||zone.ID()==UINT16_MAX||
       zone.getDestroy()||!zone.getReady()||!zone.Local()||!zone.is_spawned()||zone.H_Parent()||Level().Objects.net_Find(zone.ID())!=&zone)return {};
    const auto host=campaign_native::HostAgentSource::bind(*g_actor);if(!host)return {};
    const auto* entity=dynamic_cast<const CSE_ALifeAnomalousZone*>(host->host.ID_to_entity(zone.ID()));
    if(!entity||!managed_zone_stock::entity_matches(zone,*entity)||entity->ID_Phantom!=UINT16_MAX||!entity->m_bALifeControl||
       entity->m_owner_id!=u32(-1)||entity->m_tClassID!=zone.GetClassId()||entity->m_tHitType!=zone.GetHitType()||
       (entity->m_story_id!=INVALID_STORY_ID&&host->sim.story_objects().object(entity->m_story_id,true)!=entity)||
       !campaign_native::host_world_row(entity,&host->local,host->sim.objects().object(zone.ID(),true),host->graph,zone.ID(),zone.cNameSect().c_str(),zone.story_id(),Level().name().c_str()))return {};
    const auto shape=managed_zone_stock::geometry(zone,*entity);if(!shape)return {};
    const auto rev=destroy_revision.load(std::memory_order_relaxed);if(!rev||rev==UINT64_MAX)return {};
    return Source{zone.ID(),addr(&zone),addr(entity),rev,zone.spawn_time(),{},*shape};
}
// Scheduler-only proximity to the real stock zone bound. No contact,
// damage, phase, speed or power inference is made here. Retain the stock
// transform/shape and exact canonical owner proof after the cheap distance
// preflight, and keep the original camera result on all uncertainties.
std::optional<float> guest_boundary_distance(CCustomZone& zone,float limit){
    const auto view=managed_alife_proximity::owner_view;
    if(!view||!std::isfinite(limit)||limit<0.f)return {};
    const auto era=managed_alife_proximity::era().load(std::memory_order_acquire);
    if(view->era!=era||!view->fresh(view->scope,Clock::now())||!zone.IsEnabled()||
       !zone.Local()||!zone.is_spawned()||!zone.getReady()||zone.getDestroy()||zone.H_Parent()||!zone.GetCForm())return {};
    const auto kind=managed_zone_stock::family(zone);
    if(!kind)return {};
    const auto bounds=managed_zone_stock::sphere_value(zone.GetCForm()->getSphere());
    const auto world=managed_zone_stock::matrix_value(zone.XFORM());
    if(!managed_zone_geometry::valid_sphere(bounds)||!managed_zone_geometry::valid_matrix(world))return {};
    Fvector center{};
    zone.XFORM().transform_tiny(center,zone.GetCForm()->getSphere().P);
    if(!_valid(center))return {};
    float best=std::numeric_limits<float>::max();
    for(std::size_t n=0;n<view->count;++n){
        const auto dist=center.distance_to(view->positions[n])-bounds[3];
        if(!std::isfinite(dist))return {};
        best=std::min(best,std::max(0.f,dist));
    }
    // No expensive canonical/shape query when no solved guest can change
    // the stock result. Inside the bound, use the normal shortest stock
    // schedule interval; radius is NOT used to grant actual contact.
    if(best>limit||!allowed()||!g_ai_space||!g_ai_space->get_alife()||
       !(view->scope==managed_alife_proximity::scope(ai().alife()))||
       !zone.OXRMP_ManagedActivationReady(*kind==managed_zone_stock::Family::common))return {};
    const auto source=owned_shape(zone);
    if(!source||source->shape.bounds!=bounds||source->shape.world!=world||
       view->era!=managed_alife_proximity::era().load(std::memory_order_acquire)||
       !view->fresh(view->scope,Clock::now())||!allowed()||!g_ai_space||!g_ai_space->get_alife()||
       !(view->scope==managed_alife_proximity::scope(ai().alife())))return {};
    return best;
}
std::optional<Source> proof(CCustomZone& zone,bool secondary){
    if(!secondary&&zone.ZoneState()!=CCustomZone::eZoneStateBlowout)return {};
    auto source=owned_shape(zone);if(!source)return {};
    StockPulse phase;
    const bool witnessed=managed_zone_stock::pulse(zone,Device.dwFrame,secondary,phase);
    if(!witnessed||phase.secondary!=secondary||phase.state!=u8(zone.ZoneState())||phase.type!=u16(zone.GetHitType()))return {};
    const auto& c=phase.config;if(!std::isfinite(c[0])||c[0]<=0.f||c[0]>1000.f||!std::isfinite(c[1])||c[1]<0.f||
        !std::isfinite(c[2])||c[2]<=0.f||c[2]>1000.f||!std::isfinite(c[3])||c[3]<0.f)return {};
    source->phase=phase;return source;
}
bool same_frame(const Pulse& p){return p.frame==Device.dwFrame&&p.epoch==native::connection_epoch()&&p.scene==addr(g_pGameLevel)&&
    physics_world()&&p.physics==addr(physics_world())&&!physics_world()->Processing()&&p.step==physics_world()->StepsNum()&&p.lease.alive();}
void forget_radio(u16 id){for(auto& r:radio_contacts)if(r&&r->source.id==id)r.reset();}
void forget_radio(u16 id,const observer_control::Lease& owner){
    for(auto& r:radio_contacts)if(r&&r->source.id==id&&r->lease.same_lifetime(owner))r.reset();
}
RadioContact* remember_radio(Source source,const native_guest_actor::Observation& pose,const observer_control::Lease& lease,u64 step,
        u64 epoch,std::uintptr_t scene,std::uintptr_t physics,ALife::EHitType type){
    const float now=Device.fTimeGlobal;
    if(!step||!std::isfinite(now)||now<0.f||!lease.alive()||!allowed()||
       epoch!=native::connection_epoch()||scene!=addr(g_pGameLevel)||physics!=addr(physics_world()))return nullptr;
    // The native field's time belongs to one exact contact/lifetime only.
    // Its stock three-interval cap also bounds allowed contact uncertainty;
    // an unobserved longer interval cannot create retroactive dose.
    source.phase={};
    for(auto& row:radio_contacts)if(row&&row->source.id==source.id&&row->lease.same_lifetime(lease)){
        if(row->source.same_lifetime(source)&&(source.spawned!=Device.dwFrame||row->source.revision==source.revision)&&row->lease.same_lifetime(lease)&&native_guest_actor::same_identity(row->actor,pose)&&
           row->epoch==epoch&&row->scene==scene&&row->physics==physics&&row->type==type&&row->step<=step&&
           now>=row->observed&&now-row->observed<=.3f){row->source.revision=source.revision;row->step=step;row->observed=now;return &*row;}
        row.reset();break;
    }
    for(auto& row:radio_contacts)if(!row){
        row.emplace(RadioContact{source,pose,lease,epoch,step,scene,physics,now,now,type});
        return &*row;
    }
    return nullptr;
}
void prune(){
    if(seen_frame!=Device.dwFrame){seen_frame=Device.dwFrame;seen_count=0;}
    for(auto& p:pending)if(p&&p->frame!=Device.dwFrame)p.reset();
    for(auto& p:stomp_pending)if(p&&p->source.frame!=Device.dwFrame)p.reset();
    const float now=Device.fTimeGlobal;
    for(auto& row:radio_contacts)if(row&&(!row->lease.alive()||
        !std::isfinite(now)||now<row->observed||now-row->observed>.3f))row.reset();
}
// Returns true for a completed/refused source; false only if a current exact
// managed actor publication is not yet available. Never replays an accepted
// condition receipt, even if a subsequent read-only post-check changes.
bool deliver(const Pulse& p){
    if(!allowed()||p.frame!=Device.dwFrame||!same_frame(p)||serial==UINT64_MAX)return true;
    auto* zone=smart_cast<CCustomZone*>(Level().Objects.net_Find(p.source.id));
    if(!zone||addr(static_cast<CCustomZone*>(zone))!=p.source.object)return true;
    const auto live=proof(*zone,p.source.phase.secondary);if(!live||!p.source.same(*live))return true;
    bool inspected=false;
    const bool current=native_guest_host_runtime::with_managed_zone_member(p.lease,[&](native_guest::Registry& registry,const CActor& guest,const CSE_ALifeCreatureActor& entity,
        const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
        inspected=true;
        if(!p.lease.same_lifetime(lease)||!native_guest_actor::same_identity(p.actor,pose)||!(p.step==solved.step)||!(pose.body==solved.body)||pose.pitch!=solved.pitch||
           &guest==g_actor||!guest.g_Alive()||!pose.body.health||guest.ID()!=pose.id||entity.ID!=pose.id||guest.spatial.node_ptr||Level().Objects.net_Find(guest.ID())||
           !guest.Visual()||!guest.GetCForm()||!same_frame(p))return;
        auto* current_zone=smart_cast<CCustomZone*>(Level().Objects.net_Find(p.source.id));
        if(!current_zone||addr(static_cast<CCustomZone*>(current_zone))!=p.source.object)return;
        const auto verified=proof(*current_zone,p.source.phase.secondary);if(!verified||!p.source.same(*verified))return;
        const auto radius=guest.Radius();if(!std::isfinite(radius)||radius<=0.f||(live->phase.ignore_small&&radius<SMALL_OBJECT_RADIUS))return;
        // Both actual stock lanes obey the nearest sphere, deny list, actual
        // CCF_Shape/Actor contact and absence of an ordinary enrolled row.
        // No duplicate ordinary callbacks or private stock touch insertion.
        const auto current_family=managed_zone_stock::family(*current_zone);
        if(!current_family||!current_zone->OXRMP_ManagedTouch(const_cast<CActor&>(guest))||
           !registry.managed_zone_ready(guest,pose,solved.step,current_zone->GetHitType(),*current_family==managed_zone_stock::Family::radiation)){
            forget_radio(p.source.id,p.lease);return;
        }
        zone=smart_cast<CCustomZone*>(Level().Objects.net_Find(p.source.id));
        if(!zone||addr(static_cast<CCustomZone*>(zone))!=p.source.object)return;
        const auto ready_source=proof(*zone,p.source.phase.secondary);if(!ready_source||!p.source.same(*ready_source))return;
        const auto family=managed_zone_stock::family(*zone);
        if(family&&*family==managed_zone_stock::Family::radiation){
            // Exactly the actual stock radio AffectObjects callback, not a
            // private repeating timer. A contact beginning now has no dose.
            if(p.source.phase.secondary||!managed_zone_stock::contact(*zone,const_cast<CActor&>(guest),false,0.f)){
                forget_radio(p.source.id,p.lease);return;
            }
            const auto type=zone->GetHitType();
            auto* contact=remember_radio(*ready_source,pose,lease,solved.step,p.epoch,p.scene,p.physics,type);if(!contact)return;
            const auto raw=managed_zone_stock::radiation_power(*zone,guest,ready_source->shape);
            const auto plan=raw?managed_zone_damage::field_plan(contact->affected,Device.fTimeGlobal,*raw,EPS):std::nullopt;
            if(!plan){forget_radio(p.source.id,p.lease);return;}
            if(!plan->count){contact->affected=plan->affected;return;}
            const auto still=proof(*zone,false);
            if(!still||!p.source.same(*still)||!same_frame(p)){forget_radio(p.source.id,p.lease);return;}
            // Stock field uses BI_NONE and zero direction/impulse. Queue
            // each original equal dose in one ordered receipt, preserving
            // its actual sequential binary32 condition commits.
            const float previous=contact->affected;
            if(!registry.record_managed_zone(guest,pose,solved.step,++serial,*still,type,
                BI_NONE,plan->dose,Fvector().set(0.f,0.f,0.f),false,plan->count)){
                forget_radio(p.source.id,p.lease);return;
            }
            // Reborrow the same private clock after the exact owner callback.
            // No pointer to an optional book row survives a native call.
            auto* committed=remember_radio(*still,pose,lease,solved.step,p.epoch,p.scene,p.physics,type);
            if(committed&&committed->affected==previous)committed->affected=plan->affected;
            else forget_radio(p.source.id,p.lease);
            return;
        }
        if(family&&*family==managed_zone_stock::Family::gravity){
            // Every real BlowoutState callback for the exact stock mincer
            // may pull a living body; only the explosion interval and its
            // inner radius may strike that same independently proved actor.
            Fvector value{};float raw{},impulse{};bool pull{};
            if(!managed_zone_stock::gravity_plan(*zone,const_cast<CActor&>(guest),value,raw,impulse,pull))return;
            const auto still=proof(*zone,false);if(!still||!p.source.same(*still)||!same_frame(p))return;
            if(pull){if(_valid(value)&&value.square_magnitude()>0.f)
                (void)registry.record_managed_zone_pull(guest,pose,solved.step,++serial,*still,value);}
            else if(raw>.01f&&raw<=1000.f&&impulse>=0.f&&_valid(value)&&fsimilar(value.square_magnitude(),1.f,EPS_L))
                (void)registry.record_managed_zone(guest,pose,solved.step,++serial,*still,ALife::eHitTypeStrike,u16(0),raw,value,false,1);
            return;
        }
        Fvector direction{};float power{},impulse{};
        // Same original computation for that actual witnessed stock lane:
        // primary Power or secondary configured power * RelativePower.
        const bool secondary=p.source.phase.secondary;
        const bool calculated=managed_zone_stock::power(*zone,const_cast<CActor&>(guest),secondary,direction,power,impulse);
        // Original primary threshold is .01. Actual secondary positive
        // sub-threshold pulses are real damage, never a periodic guess.
        if(!calculated||!std::isfinite(power)||power<=(secondary?0.f:.01f)||power>1000.f||
           !std::isfinite(impulse)||impulse<0.f||!_valid(direction)||!fsimilar(direction.square_magnitude(),1.f,EPS_L))return;
        zone=smart_cast<CCustomZone*>(Level().Objects.net_Find(p.source.id));
        if(!zone||addr(static_cast<CCustomZone*>(zone))!=p.source.object)return;
        const auto still=proof(*zone,p.source.phase.secondary);if(!still||!p.source.same(*still)||!same_frame(p))return;
        // No physics impulse, ordinary event, sound or particle. The native
        // condition owner applies the original supported HP/power portion.
        (void)registry.record_managed_zone(guest,pose,solved.step,++serial,*still,zone->GetHitType(),u16(0),power,direction,secondary,1);
    });
    return inspected||current;
}
// Level stock animation update precedes the native owner publication.
// First try an already-current owner, otherwise retain only this exact
// original marker and prior lifetime hint to the SAME-frame solve refresh.
// No raw input, no peer hit event, no next-frame/later source reconstruction.
bool stomp_current(const StompPulse& p){
    return allowed()&&p.owner.lease.alive()&&p.source.frame==Device.dwFrame&&p.source.epoch==native::connection_epoch()&&
        p.owner.epoch==p.source.epoch&&p.owner.scene==addr(g_pGameLevel)&&p.owner.physics==addr(physics_world())&&
        p.step==physics_world()->StepsNum()&&managed_gigant_stomp::current(p.source).has_value();
}
bool deliver_stomp(const StompPulse& p){
    if(!stomp_current(p)||serial==UINT64_MAX)return true;
    bool inspected=false;
    const bool current=native_guest_host_runtime::with_managed_zone_member(p.owner.lease,[&](native_guest::Registry& registry,const CActor& guest,
        const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
        inspected=true;
        if(!lease.same_lifetime(p.owner.lease)||!native_guest_actor::same_identity(p.owner.actor,pose)||solved.step!=p.step||
           !(pose.body==solved.body)||pose.pitch!=solved.pitch||&guest==g_actor||!guest.g_Alive()||!pose.body.health||
           guest.ID()!=pose.id||entity.ID!=pose.id||guest.spatial.node_ptr||Level().Objects.net_Find(guest.ID())||
           !guest.Visual()||!guest.GetCForm()||solved.jumping||!stomp_current(p))return;
        // Actual native stock callback already handles ordinary actor0 and
        // props. Each protected guest in the shared shockwave independently
        // gets the same bounded original distance falloff if not jumping.
        (void)registry.record_managed_gigant_stomp(guest,pose,solved.step,++serial,p.source);
    });
    return inspected||current;
}

// The two native source families share one actual accepted receipt order.
// A deferred earlier same-owner marker cannot be overtaken by a later
// immediately deliverable source. No source-specific priority changes HP.
bool earlier_source(const observer_control::Lease& lease,u64 ordering){
    for(const auto& p:pending)if(p&&p->capture_order<ordering&&p->lease.same_lifetime(lease))return true;
    for(const auto& p:stomp_pending)if(p&&p->capture_order<ordering&&p->owner.lease.same_lifetime(lease))return true;
    return false;
}
void flush_sources(){
    struct Key {u64 order{};std::size_t index{};bool stomp{};};
    std::array<Key,capacity*2> order{};std::size_t count{};
    for(std::size_t i=0;i<capacity;++i){
        if(pending[i])order[count++]={pending[i]->capture_order,i,false};
        if(stomp_pending[i])order[count++]={stomp_pending[i]->capture_order,i,true};
    }
    std::sort(order.begin(),order.begin()+count,[](const auto& a,const auto& b){return a.order<b.order;});
    for(std::size_t i=0;i<count;++i){const auto& key=order[i];
        if(key.stomp){auto& p=stomp_pending[key.index];if(p){const auto captured=*p;(void)deliver_stomp(captured);p.reset();}}
        else{auto& p=pending[key.index];if(p){const auto captured=*p;(void)deliver(captured);p.reset();}}
    }
}

#endif
}
void clear() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    hints.clear();for(auto& p:pending)p.reset();for(auto& p:stomp_pending)p.reset();for(auto& c:radio_contacts)c.reset();seen_count=0;
#endif
}
bool stock_revision_current(std::uint64_t revision)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return revision&&revision!=UINT64_MAX&&destroy_revision.load(std::memory_order_relaxed)==revision;
#else
    (void)revision;return false;
#endif
}
void stock_destroyed() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    auto rev=destroy_revision.load(std::memory_order_relaxed);while(rev!=UINT64_MAX&&!destroy_revision.compare_exchange_weak(rev,rev+1,std::memory_order_relaxed)){}
#endif
}
void begin_owner_frame() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{prune(); // keep real same-frame pulses before the Level native update
        if(!allowed()){clear();return;}
        if(!hints_current()){
            hints.clear(); // no new source capture from an incomplete cohort
            // A different departed owner cannot erase an already captured
            // same-frame stock source for a still exact owner. Its own
            // delivery reborrows the real role and source before any hit.
            for(auto& p:pending)if(p&&!same_frame(*p))p.reset();
            for(auto& p:stomp_pending)if(p&&!stomp_current(*p))p.reset();
            for(auto& c:radio_contacts)if(c&&(!c->lease.alive()||c->epoch!=native::connection_epoch()||
                c->scene!=addr(g_pGameLevel)||c->physics!=addr(physics_world())))c.reset();
        }
    }catch(...){clear();}
#endif
}
bool checkpoint_clear() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    prune();for(const auto& p:pending)if(p)return false;
    for(const auto& p:stomp_pending)if(p)return false;
#endif
    return true;
}
static bool observe_active_contact(CCustomZone& zone,bool awaken_hairs,bool radio=false) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        // Unlike a pending real pulse, an activation cannot borrow a previous
        // transform. A stock schedule pass without a current solved native
        // body changes absolutely nothing; the next real pass can observe it.
        if(!hints_current())return false;
        const auto step=physics_world()->StepsNum();if(!step)return false;
        const auto source=owned_shape(zone);if(!source){if(radio)forget_radio(zone.ID());return false;}
        const auto state=zone.ZoneState();
        const auto family=managed_zone_stock::family(zone);
        if(!family||radio!=(*family==managed_zone_stock::Family::radiation)||
           (awaken_hairs&&(*family!=managed_zone_stock::Family::hairs||state!=CCustomZone::eZoneStateIdle)))return false;
        bool any_contact=false;
        const auto owners=hints; // numeric/weak owner evidence only
        for(const auto& hint:owners){
            bool contact=false,inspected=false;
            const bool current=native_guest_host_runtime::with_managed_zone_member(hint.lease,[&](native_guest::Registry& registry,const CActor& guest,const CSE_ALifeCreatureActor& entity,
                const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
                if(!hint.lease.same_lifetime(lease)||!native_guest_actor::same_identity(hint.actor,pose)||solved.step!=step||
                   !(pose.body==solved.body)||pose.pitch!=solved.pitch||&guest==g_actor||!guest.g_Alive()||!pose.body.health||
                   guest.ID()!=pose.id||entity.ID!=pose.id||guest.spatial.node_ptr||Level().Objects.net_Find(guest.ID())||
                   !guest.Visual()||!guest.GetCForm()||!hint_current(hint))return;
                inspected=true;
                auto* exact=smart_cast<CCustomZone*>(Level().Objects.net_Find(source->id));
                if(!exact||addr(exact)!=source->object)return;
                const auto checked=owned_shape(*exact);if(!checked||!source->same(*checked)||exact->ZoneState()!=state)return;
                // Do not activate a condition lane that cannot accept the actual
                // stock no-wound health/power receipt once the blowout occurs.
                auto& target=const_cast<CActor&>(guest);
                float stock_speed{};
                if(awaken_hairs){
                    // The ordinary actor CPHMovementControl::Calculate reads
                    // GetSavedVelocity().magnitude() into fActualVelocity.
                    // This protected controller does not execute generic
                    // Calculate/Hit, so read that SAME original velocity source
                    // from its exact admitted native solved body, not a stale
                    // default GetVelocityActual or a received input speed.
                    auto* support=target.character_physics_support();
                    auto* movement=support?support->movement():nullptr;
                    auto* body=movement?movement->PHCharacter():nullptr;
                    u64 exact_step{};
                    if(!body||!oxrmp_host_participant_body_exact(&Level().ObjectSpace,&Level().Objects,body,&target,exact_step)||
                       exact_step!=step)return;
                    Fvector saved{};body->GetSavedVelocity(saved);if(!_valid(saved))return;
                    stock_speed=saved.magnitude();
                    if(!std::isfinite(stock_speed)||stock_speed<0.f||stock_speed>200.f)return;
                }
                if(!managed_zone_stock::contact(*exact,target,awaken_hairs,stock_speed)||
                   !registry.managed_zone_ready(guest,pose,step,exact->GetHitType(),radio))return;
                exact=smart_cast<CCustomZone*>(Level().Objects.net_Find(source->id));
                if(!exact||addr(exact)!=source->object)return;
                const auto still=owned_shape(*exact);if(!still||!source->same(*still)||exact->ZoneState()!=state)return;
                if(radio&&!remember_radio(*still,pose,lease,step,hint.epoch,hint.scene,hint.physics,exact->GetHitType()))return;
                contact=true;
            });
            if(radio&&(!current||!inspected||!contact))forget_radio(source->id,hint.lease);
            if(current&&contact&&hint_current(hint))any_contact=true;
        }
        if(!any_contact||!allowed()||physics_world()->StepsNum()!=step)return false;
        auto* exact=smart_cast<CCustomZone*>(Level().Objects.net_Find(source->id));
        if(!exact||addr(exact)!=source->object)return false;
        const auto checked=owned_shape(*exact);
        return checked&&source->same(*checked)&&exact->ZoneState()==state;
    }catch(...){return false;}
#else
    (void)zone;(void)awaken_hairs;(void)radio;return false;
#endif
}
float schedule_scale(const CCustomZone& zone,float stock)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    // The pinned CGameObject scheduler divides camera distance by 200 and
    // clamps at scale 1. Keep that value unless an exact closer guest can
    // shorten its existing interval. Only read through this const stock
    // object; the bridge's query uses legacy nonconst native getters.
    if(!std::isfinite(stock)||stock<=0.f)return stock;
    try{
        const auto guest_distance=guest_boundary_distance(const_cast<CCustomZone&>(zone),std::min(stock,1.f)*200.f);
        if(guest_distance){
            const auto scale=*guest_distance/200.f;
            if(scale<stock&&scale<1.f)return scale;
        }
    }catch(...){}
#else
    (void)zone;
#endif
    return stock;
}
bool fast_near(CCustomZone& zone,float stock_limit)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{return bool(guest_boundary_distance(zone,stock_limit));}catch(...){}
#else
    (void)zone;(void)stock_limit;
#endif
    return false;
}
bool active_contact(CCustomZone& zone) noexcept{return observe_active_contact(zone,false);}
bool radioactive_contact(CCustomZone& zone) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    const auto kind=managed_zone_stock::family(zone);
    return kind&&*kind==managed_zone_stock::Family::radiation&&observe_active_contact(zone,false,true);
#else
    (void)zone;return false;
#endif
}
bool hairs_awaking_contact(CCustomZone& zone) noexcept{return observe_active_contact(zone,true);}
static void capture_pulse(CCustomZone& zone,bool secondary) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!hints_current()||capture_order==UINT64_MAX)return;prune();
        const auto step=physics_world()->StepsNum();if(!step||seen_count==source_capacity)return;
        const auto owners=hints;
        for(const auto& hint:owners)if(step<hint.step)return;
        if(std::size_t(std::count_if(pending.begin(),pending.end(),[](const auto& slot){return !slot;}))<owners.size())return;
        const auto source=proof(zone,secondary);if(!source)return;
        for(std::size_t i=0;i<seen_count;++i)if(seen[i]==source->id)return;
        // The original affect-frame fence admits the source once, but its
        // real touch/damage receipt belongs to each exact body separately.
        const auto ordering=++capture_order;
        std::array<std::size_t,owner_capacity> reserved{};std::size_t count=0;
        struct Reservation {
            std::array<std::size_t,owner_capacity>& slots;std::size_t& count;bool committed{};
            ~Reservation(){if(!committed)for(std::size_t i=0;i<count;++i)pending[slots[i]].reset();}
        } reservation{reserved,count};
        for(const auto& hint:owners){
            for(std::size_t i=0;i<pending.size();++i)if(!pending[i]){
                pending[i].emplace(Pulse{*source,hint.actor,hint.lease,hint.epoch,step,Device.dwFrame,hint.scene,hint.physics,ordering});
                reserved[count++]=i;break;
            }
        }
        if(count!=owners.size())return;
        reservation.committed=true;seen[seen_count++]=source->id;
        // Some stock callbacks precede the native owner observation of the
        // current physics step. Keep only the real source/owner evidence.
        for(std::size_t i=0;i<count;++i){
            auto& slot=pending[reserved[i]];
            if(slot&&owners[i].frame==Device.dwFrame&&owners[i].step==step&&!earlier_source(slot->lease,slot->capture_order)){const auto captured=*slot;if(deliver(captured))slot.reset();}
        }
    }catch(...){}
#else
    (void)zone;(void)secondary;
#endif
}
void gigant_stomp(CPseudoGigant& giant) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!hints_current()||capture_order==UINT64_MAX)return;prune();
        const auto step=physics_world()->StepsNum();const auto source=managed_gigant_stomp::proof(giant);if(!step||!source)return;
        const auto owners=hints;
        for(const auto& hint:owners)if(step<hint.step)return;
        if(std::size_t(std::count_if(stomp_pending.begin(),stomp_pending.end(),[](const auto& p){return !p;}))<owners.size())return;
        // Stock Threaten already consumes the actual marker once per global
        // activation. Reserve all matching owner rows before any delivery.
        for(const auto& p:stomp_pending)if(p&&p->source.same(*source))return;
        const auto ordering=++capture_order;
        std::array<std::size_t,owner_capacity> reserved{};std::size_t count=0;
        struct Reservation {std::array<std::size_t,owner_capacity>& slots;std::size_t& count;bool committed{};
            ~Reservation(){if(!committed)for(std::size_t i=0;i<count;++i)stomp_pending[slots[i]].reset();}} reservation{reserved,count};
        for(const auto& hint:owners)for(std::size_t i=0;i<stomp_pending.size();++i)if(!stomp_pending[i]){
            stomp_pending[i].emplace(StompPulse{*source,hint,step,ordering});reserved[count++]=i;break;
        }
        if(count!=owners.size())return;reservation.committed=true;
        for(std::size_t i=0;i<count;++i){auto& slot=stomp_pending[reserved[i]];
            if(slot&&owners[i].frame==Device.dwFrame&&owners[i].step==step&&!earlier_source(slot->owner.lease,slot->capture_order)){const auto pulse=*slot;if(deliver_stomp(pulse))slot.reset();}}
    }catch(...){}
#else
    (void)giant;
#endif
}
void pulse(CCustomZone& zone) noexcept{capture_pulse(zone,false);}
void secondary_pulse(CCustomZone& zone) noexcept{capture_pulse(zone,true);}
void refresh_owner_frame() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        prune();if(!allowed()){clear();return;}
        // This is the real post-controller-read Level frame. No future frame
        // or physics step can turn an old phase pulse into damage.
        flush_sources();
        hints.clear();std::vector<Hint> observed;bool malformed=false;
        const auto inspect=[&](const CActor& actor,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
            if(observed.size()<owner_capacity&&solved.step&&solved.step==physics_world()->StepsNum()&&pose.body==solved.body&&pose.pitch==solved.pitch&&actor.g_Alive()&&pose.body.health&&
               actor.ID()==pose.id&&entity.ID==pose.id&&&actor!=g_actor&&!actor.spatial.node_ptr&&lease.alive())
                observed.push_back(Hint{pose,lease,native::connection_epoch(),solved.step,Device.dwFrame,addr(g_pGameLevel),addr(physics_world()),Clock::now()});
            else malformed=true;
        };
        bool current=false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(native_guest_host_runtime::remote_manual_load_required()){
            if(native_guest_host_runtime::runtime().idle())current=native_guest_host_runtime::remote_pending::native_owner().visit_zone_party(
                [&](native_guest::Registry&,const CActor& actor,const CSE_ALifeCreatureActor& entity,const observer_control::Lease& lease,
                    const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){inspect(actor,entity,lease,pose,solved,true);});
        }else
#endif
        current=native_guest_host_runtime::visit_managed_sensory_party(inspect);
        if(current&&!malformed&&!observed.empty())hints=std::move(observed);
        else for(auto& c:radio_contacts)c.reset(); // no future dose from an unverified contact gap
    }catch(...){clear();}
#endif
}
}
