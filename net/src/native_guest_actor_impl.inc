// One optional descriptor, at most four reliable updates/sec per exact own
// grant. Only native owner-thread publish revalidates stock objects; poll
// never calls a native registry callback (which may be between frames).
static constexpr auto native_guest_source_ttl=std::chrono::milliseconds(400);
static constexpr auto native_guest_refresh=std::chrono::milliseconds(250);
static constexpr auto native_body_refresh=std::chrono::milliseconds(50); // only for a retained, proven OV8 recipient
static constexpr auto native_guest_view_ttl=std::chrono::milliseconds(750);
bool native_guest_source_current(const BoundObserverInput& c,Clock::time_point now)const{
    const auto& s=c.native_guest;
    return s.source&&s.source->alive()&&now>=s.verified_at&&now-s.verified_at<native_guest_source_ttl;
}
#include "native_guest_game_impl.inc"
#include "native_guest_role_impl.inc"
#include "native_solved_body_impl.inc"
#include "native_npc_identity_impl.inc"
#include "native_agent_roster_impl.inc"
#include "native_world_props_impl.inc"
#include "native_ground_scene_impl.inc"
#include "native_atmosphere_impl.inc"
#include "native_combat_impl.inc"
#include "native_npc_perception_impl.inc"
#include "native_quest_markers_impl.inc"
#include "native_player_names_impl.inc"
#include "native_party_sleep_impl.inc"
void flush_native_guest_actor(ENetPeer* peer,Probe& p,Clock::time_point now){
    if(!p.native_guest_capable||!p.control||!p.control->native_guest.source)return;
    auto& c=*p.control;auto& s=c.native_guest;
    if(!native_guest_actor_host_enabled||!observer_paired(peer,p,now)||!native_guest_source_current(c,now))s.retired=true;
    flush_native_guest_game(peer,p,now);
    flush_native_guest_role(peer,p,now);
    flush_native_solved_body(peer,p,now);
    if(!s.retired||s.withdrawn)return;
    // A row that was never queued needs no tombstone. If a link is congested,
    // the guest view expires on its own; don't buffer a new descriptor.
    if(!s.sequence||s.sequence==UINT32_MAX){s.withdrawn=true;return;}
    if(!probe_control_room(peer))return;
    const auto key=c.input.key();
    if(send_bytes(peer,native_guest_actor::wire::encode({c.lease.offer().token,key.serial,key.epoch,s.sequence+1,{}}))){
        ++s.sequence;s.withdrawn=true;
    }
}
bool service_native_guest_actor(const ENetEvent& event,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    if(native_solved_body::wire::prefix(d,n))return service_native_solved_body(event,d,n,now);
    if(native_guest_role::wire::prefix(d,n))return service_native_guest_role(event,d,n,now);
    if(native_guest_actor::game_wire::prefix(d,n))return service_native_guest_game(event,d,n,now);
    if(native_npc_identity::wire::prefix(d,n))return service_native_npc_identity(event,d,n,now);
    if(native_agent_roster::wire::prefix(d,n))return service_native_agent_roster(event,d,n,now);
    if(native_world_props::wire::prefix(d,n))return service_native_world_props(event,d,n,now);
    if(native_ground_scene::wire::prefix(d,n))return service_native_ground_scene(event,d,n,now);
    if(native_atmosphere::wire::prefix(d,n))return service_native_atmosphere(event,d,n,now);
    if(native_combat::wire::prefix(d,n))return service_native_combat(event,d,n,now);
    if(native_npc_perception::wire::prefix(d,n))return service_native_npc_perception(event,d,n,now);
    if(native_quest_markers::wire::prefix(d,n))return service_native_quest_markers(event,d,n,now);
    if(native_player_names::wire::prefix(d,n))return service_native_player_names(event,d,n,now);
    if(native_party_sleep::wire::prefix(d,n))return service_native_party_sleep(event,d,n,now);
    // OV1 has deliberately no incoming verb or acknowledgement at host.
    if(server||!native_guest_actor_requested||event.peer!=remote||event.channelID!=0||!observer_loopback(remote))return true;
    const auto f=native_guest_actor::wire::decode(d,n);if(!f)return false;
    if(!observer_guest_current(f->token,now)||!observer_permit||f->grant!=observer_permit->key.serial||
       f->world!=observer_permit->key.epoch||!observer_pair_accepted||!observer_pair_claim)return true;
    if(native_guest_actor_mirror.view()&&now-native_guest_actor_received>=native_guest_view_ttl)native_guest_actor_mirror.expire();
    if(f->sequence<=native_guest_actor_mirror.sequence()||(f->row&&native_guest_actor_mirror.retired()))return true;
    if(!native_guest_actor_mirror.apply(f->token,f->grant,f->world,observer_pair_claim->member,*f))return false;
    native_guest_actor_received=now;return true;
}
