#pragma once
#include "managed_zone_hooks.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "native_guest_host_runtime.hpp"
#include "host_agent_source.hpp"
#include "runtime_api.hpp"
#include "checkpoint_hooks.hpp"
#include "managed_zone_stock_native.hpp"
#include "managed_zone_damage.hpp"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrPhysics/PHCharacter.h"
#include "xrEngine/xr_collide_form.h"
#include "xrPhysics/IPHWorld.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <typeinfo>
#endif
namespace oxrmp::managed_zone_native {
namespace {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
using Clock=std::chrono::steady_clock;
constexpr std::size_t capacity=64;
struct Hint {native_guest_actor::Observation actor;observer_control::Lease lease;std::uint64_t epoch{},step{};std::uint32_t frame{};std::uintptr_t scene{},physics{};Clock::time_point at;};
struct Source {
    std::uint16_t id{};std::uintptr_t object{},entity{};std::uint64_t revision{};std::uint32_t spawned{};StockPulse phase;
    std::array<float,21> shape{};
    bool same_lifetime(const Source& b)const noexcept{return id==b.id&&object==b.object&&entity==b.entity&&spawned==b.spawned&&shape==b.shape;}
    bool same(const Source& b)const noexcept{return same_lifetime(b)&&revision==b.revision&&phase==b.phase;}
};
struct Pulse {Source source;native_guest_actor::Observation actor;observer_control::Lease lease;
    std::uint64_t epoch{},step{};std::uint32_t frame{};std::uintptr_t scene{},physics{};};
// CRadioactiveZone stores its original f_time_affected per actual touched
// stock actor. Keep the corresponding private scalar only, never add a
// protected CActor to stock touch/object vectors. No ordinary engine
// pointer is retained or dereferenced from this local numeric book.
struct RadioContact {Source source;native_guest_actor::Observation actor;observer_control::Lease lease;
    std::uint64_t epoch{},step{};std::uintptr_t scene{},physics{};float observed{},affected{};};
// Only the actual Level owner frame has this lease/hint. Worker threads see
// an empty thread-local book. Everything retained is local numeric or weak
// lease evidence; no zone/guest/CSE pointer survives the stock callback.
thread_local std::optional<Hint> hint;
thread_local std::array<std::optional<Pulse>,capacity> pending;
thread_local std::array<std::optional<RadioContact>,capacity> radio_contacts;
thread_local std::array<std::uint16_t,capacity> seen{};
thread_local std::size_t seen_count{};
thread_local std::uint32_t seen_frame{};
thread_local std::uint64_t serial{};
std::atomic<std::uint64_t> destroy_revision{1};
std::uintptr_t addr(const void* p){return reinterpret_cast<std::uintptr_t>(p);}
bool allowed(){return native::is_host()&&native::shared_campaign()&&g_pGameLevel&&Level().game&&OnServer()&&IsGameTypeSingle()&&Level().Server&&Level().bReady&&g_actor&&g_actor->g_Alive()&&
    g_actor->getReady()&&!g_actor->getDestroy()&&Level().CurrentEntity()==g_actor&&Level().CurrentControlEntity()==g_actor&&!Device.Paused()&&!g_bRendering&&
    !Device.dwPrecacheFrame&&!runtime::campaign_actions_blocked()&&!checkpoints::travel_active()&&!native::ordinary_host_pending()&&
    physics_world()&&!physics_world()->Processing();}
bool hint_current(){const auto now=Clock::now();return hint&&hint->lease.alive()&&now>=hint->at&&now-hint->at<std::chrono::milliseconds(150)&&allowed()&&
    hint->epoch==native::connection_epoch()&&hint->scene==addr(g_pGameLevel)&&hint->physics==addr(physics_world());}
std::optional<Source> owned_shape(CCustomZone& zone){
    // Only the independently verified exact common or hairs stock class.
    // No moving subclass/campfire/scripted or generic zone implementation.
    if(!managed_zone_stock::family(zone)||!zone.IsEnabled()||zone.ID()==UINT16_MAX||
       zone.getDestroy()||!zone.getReady()||!zone.Local()||!zone.is_spawned()||zone.H_Parent()||Level().Objects.net_Find(zone.ID())!=&zone)return {};
    const auto host=campaign_native::HostAgentSource::bind(*g_actor);if(!host)return {};
    const auto* entity=dynamic_cast<const CSE_ALifeAnomalousZone*>(host->host.ID_to_entity(zone.ID()));
    if(!entity||!managed_zone_stock::entity_matches(zone,*entity)||entity->ID_Phantom!=UINT16_MAX||!entity->m_bALifeControl||
       entity->m_owner_id!=u32(-1)||entity->m_tClassID!=zone.GetClassId()||entity->m_tHitType!=zone.GetHitType()||
       (entity->m_story_id!=INVALID_STORY_ID&&host->sim.story_objects().object(entity->m_story_id,true)!=entity)||
       !campaign_native::host_world_row(entity,&host->local,host->sim.objects().object(zone.ID(),true),host->graph,zone.ID(),zone.cNameSect().c_str(),zone.story_id(),Level().name().c_str()))return {};
    auto* shape=dynamic_cast<CCF_Shape*>(zone.GetCForm());
    if(!shape||shape->Owner()!=&zone||shape->Shapes().size()!=1||shape->Shapes()[0].type!=0)return {};
    const auto& s=shape->Shapes()[0].data.sphere;const auto& bound=shape->getSphere();const auto& x=zone.XFORM();const auto radius=zone.Radius();
    if(!_valid(s.P)||!_valid(bound.P)||!_valid(x.i)||!_valid(x.j)||!_valid(x.k)||!_valid(x.c)||
       !std::isfinite(s.R)||s.R<=0.f||!std::isfinite(bound.R)||bound.R<=0.f||!std::isfinite(radius)||radius<=0.f||radius>1000.f)return {};
    const auto rev=destroy_revision.load(std::memory_order_relaxed);if(!rev||rev==UINT64_MAX)return {};
    return Source{zone.ID(),addr(&zone),addr(entity),rev,zone.spawn_time(),{}, {x.i.x,x.i.y,x.i.z,x.j.x,x.j.y,x.j.z,x.k.x,x.k.y,x.k.z,x.c.x,x.c.y,x.c.z,
        s.P.x,s.P.y,s.P.z,s.R,bound.P.x,bound.P.y,bound.P.z,bound.R,radius}};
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
RadioContact* remember_radio(Source source,const native_guest_actor::Observation& pose,const observer_control::Lease& lease,u64 step){
    const float now=Device.fTimeGlobal;
    if(!hint||!step||!std::isfinite(now)||now<0.f||!lease.alive())return nullptr;
    // The native field's time belongs to one exact contact/lifetime only.
    // Its stock three-interval cap also bounds allowed contact uncertainty;
    // an unobserved longer interval cannot create retroactive dose.
    source.phase={};
    for(auto& row:radio_contacts)if(row&&row->source.id==source.id){
        if(row->source.same_lifetime(source)&&(source.spawned!=Device.dwFrame||row->source.revision==source.revision)&&row->lease.same_lifetime(lease)&&native_guest_actor::same_identity(row->actor,pose)&&
           row->epoch==hint->epoch&&row->scene==hint->scene&&row->physics==hint->physics&&row->step<=step&&
           now>=row->observed&&now-row->observed<=.3f){row->source.revision=source.revision;row->step=step;row->observed=now;return &*row;}
        row.reset();break;
    }
    for(auto& row:radio_contacts)if(!row){
        row.emplace(RadioContact{source,pose,lease,hint->epoch,step,hint->scene,hint->physics,now,now});
        return &*row;
    }
    return nullptr;
}
void prune(){
    if(seen_frame!=Device.dwFrame){seen_frame=Device.dwFrame;seen_count=0;}
    for(auto& p:pending)if(p&&p->frame!=Device.dwFrame)p.reset();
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
    const bool current=native_guest_host_runtime::visit_managed_attention([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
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
        if(!current_zone->OXRMP_ManagedTouch(const_cast<CActor&>(guest))||
           !native_guest_host_runtime::managed_zone_ready(guest,pose,solved.step,current_zone->GetHitType())){
            forget_radio(p.source.id);return;
        }
        zone=smart_cast<CCustomZone*>(Level().Objects.net_Find(p.source.id));
        if(!zone||addr(static_cast<CCustomZone*>(zone))!=p.source.object)return;
        const auto ready_source=proof(*zone,p.source.phase.secondary);if(!ready_source||!p.source.same(*ready_source))return;
        const auto family=managed_zone_stock::family(*zone);
        if(family&&*family==managed_zone_stock::Family::radiation){
            // Exactly the actual stock radio AffectObjects callback, not a
            // private repeating timer. A contact beginning now has no dose.
            if(p.source.phase.secondary||!managed_zone_stock::contact(*zone,const_cast<CActor&>(guest),false,0.f)){
                forget_radio(p.source.id);return;
            }
            auto* contact=remember_radio(*ready_source,pose,lease,solved.step);if(!contact)return;
            const auto raw=managed_zone_stock::radiation_power(*zone,guest);
            const auto plan=raw?managed_zone_damage::field_plan(contact->affected,Device.fTimeGlobal,*raw,EPS):std::nullopt;
            if(!plan){forget_radio(p.source.id);return;}
            if(!plan->count){contact->affected=plan->affected;return;}
            const auto still=proof(*zone,false);
            if(!still||!p.source.same(*still)||!same_frame(p)){forget_radio(p.source.id);return;}
            // Stock field uses BI_NONE and zero direction/impulse. Queue
            // each original equal dose in order, all or none, preserving
            // the actual binary32 accumulations rather than scaling HP.
            const float previous=contact->affected;
            if(!native_guest_host_runtime::record_managed_zone(guest,pose,solved.step,++serial,*zone,ALife::eHitTypeRadiation,
                BI_NONE,plan->dose,Fvector().set(0.f,0.f,0.f),false,plan->count)){
                forget_radio(p.source.id);return;
            }
            // Reborrow the same private clock after the exact owner callback.
            // No pointer to an optional book row survives a native call.
            auto* committed=remember_radio(*still,pose,lease,solved.step);
            if(committed&&committed->affected==previous)committed->affected=plan->affected;
            else forget_radio(p.source.id);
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
        (void)native_guest_host_runtime::record_managed_zone(guest,pose,solved.step,++serial,*zone,zone->GetHitType(),u16(0),power,direction,secondary);
    });
    return inspected||current;
}
#endif
}
void clear() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    hint.reset();for(auto& p:pending)p.reset();for(auto& c:radio_contacts)c.reset();seen_count=0;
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
        if(!hint_current()){hint.reset();for(auto& p:pending)p.reset();for(auto& c:radio_contacts)c.reset();}
    }catch(...){clear();}
#endif
}
bool checkpoint_clear() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    prune();for(const auto& p:pending)if(p)return false;
#endif
    return true;
}
static bool observe_active_contact(CCustomZone& zone,bool awaken_hairs,bool radio=false) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        // Unlike a pending real pulse, an activation cannot borrow a previous
        // transform. A stock schedule pass without a current solved native
        // body changes absolutely nothing; the next real pass can observe it.
        if(!hint_current())return false;
        const auto step=physics_world()->StepsNum();if(!step)return false;
        const auto source=owned_shape(zone);if(!source){if(radio)forget_radio(zone.ID());return false;}
        const auto state=zone.ZoneState();
        const auto family=managed_zone_stock::family(zone);
        if(!family||radio!=(*family==managed_zone_stock::Family::radiation)||
           (awaken_hairs&&(*family!=managed_zone_stock::Family::hairs||state!=CCustomZone::eZoneStateIdle)))return false;
        bool contact=false,inspected=false;
        const bool current=native_guest_host_runtime::visit_managed_attention([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(!hint->lease.same_lifetime(lease)||!native_guest_actor::same_identity(hint->actor,pose)||solved.step!=step||
               !(pose.body==solved.body)||pose.pitch!=solved.pitch||&guest==g_actor||!guest.g_Alive()||!pose.body.health||
               guest.ID()!=pose.id||entity.ID!=pose.id||guest.spatial.node_ptr||Level().Objects.net_Find(guest.ID())||
               !guest.Visual()||!guest.GetCForm()||!hint_current())return;
            inspected=true;
            const auto checked=owned_shape(zone);if(!checked||!source->same(*checked)||zone.ZoneState()!=state)return;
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
            if(!managed_zone_stock::contact(zone,target,awaken_hairs,stock_speed)||
               !native_guest_host_runtime::managed_zone_ready(guest,pose,step,zone.GetHitType()))return;
            if(radio&&!remember_radio(*checked,pose,lease,step))return;
            contact=true;
        });
        if(radio&&inspected&&(!current||!contact))forget_radio(zone.ID());
        if(!current||!contact||!hint_current()||physics_world()->StepsNum()!=step)return false;
        const auto checked=owned_shape(zone);
        return checked&&source->same(*checked)&&zone.ZoneState()==state;
    }catch(...){return false;}
#else
    (void)zone;(void)awaken_hairs;(void)radio;return false;
#endif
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
        if(!hint_current())return;prune();
        const auto step=physics_world()->StepsNum();if(!step||step<hint->step||seen_count==capacity)return;
        const auto source=proof(zone,secondary);if(!source)return;
        for(std::size_t i=0;i<seen_count;++i)if(seen[i]==source->id)return;
        seen[seen_count++]=source->id;
        for(auto& slot:pending)if(!slot){
            slot.emplace(Pulse{*source,hint->actor,hint->lease,hint->epoch,step,Device.dwFrame,hint->scene,hint->physics});
            // Some stock callbacks occur before the native owner observes this
            // frame's physics step. Never test a stale actor XFORM then. Keep
            // only numeric source evidence until its same actual step is read.
            if(hint->frame==Device.dwFrame&&hint->step==step){const auto captured=*slot;if(deliver(captured))slot.reset();}
            return;
        }
    }catch(...){}
#else
    (void)zone;(void)secondary;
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
        for(auto& p:pending)if(p){const auto captured=*p;(void)deliver(captured);p.reset();}
        hint.reset();std::optional<Hint> observed;
        const bool current=native_guest_host_runtime::visit_managed_attention([&](const CActor& actor,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(solved.step&&solved.step==physics_world()->StepsNum()&&pose.body==solved.body&&pose.pitch==solved.pitch&&actor.g_Alive()&&pose.body.health&&
               actor.ID()==pose.id&&entity.ID==pose.id&&&actor!=g_actor&&!actor.spatial.node_ptr&&lease.alive())
                observed.emplace(Hint{pose,lease,native::connection_epoch(),solved.step,Device.dwFrame,addr(g_pGameLevel),addr(physics_world()),Clock::now()});
        });
        if(current&&observed)hint=std::move(observed);
    }catch(...){clear();}
#endif
}
}
