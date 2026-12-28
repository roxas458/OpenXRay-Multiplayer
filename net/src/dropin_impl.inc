// Separate ENet mode, separate peers: a package preflight never acquires
// Session membership, a gameplay player id, permissions, a roster entry or a
// ready signal. Even an OB ACK/Admit (or a legacy OX ready) cannot change that.
bool dropin=false;
std::optional<lifetime::Owner> observer_link;
std::optional<bootstrap::Host> probe_host;
std::optional<bootstrap::Guest> probe_guest;
struct ObserverActions {
    bool attempted=false,pairing_approved=false;
    // One immutable candidate decision per native grant, even if its first
    // nonmutating response cannot be queued or arrives after permit rotation.
    std::optional<personal::Guid> pairing_member;
    std::uint32_t pairing_reply_window{};std::size_t pairing_replies{};
    // The precise member accepted on this grant, never a global current
    // profile and never rewritten by another player's local enrollment.
    std::optional<personal::Binding> binding;
    std::uint32_t sequence{};
    std::optional<observer_action::Frame> pending;
    Clock::time_point request_at{};
};
struct NativeGuestStage {
    std::optional<native_guest_actor::Source> source;
    std::optional<native_guest_actor::Observation> identity;
    std::optional<native_guest_actor::Observation> announced; // actual last sent OV1 row, not latest unsent native pose
    std::uint32_t sequence{};
    Clock::time_point verified_at{},sent_at{};
    bool retired=false,withdrawn=false;
    struct WorldPropsStage{
        std::optional<native_world_props::Scope> request;
        struct Pending{
            native_world_props::Scope scope;
            native_world_props::Rows rows;
            Clock::time_point source_at{},started{};
            std::uint16_t source_age{};std::uint8_t index{};
        };
        std::optional<Pending> pending;
        std::optional<native_world_props::Rows> last;
        std::uint32_t sequence{};bool complete{},sent_incomplete{};Clock::time_point sent{};
    } world_props;
    struct GameStage {
        bool requested=false,retired=false,withdrawn=false;
        std::optional<native_guest_actor::GameClock> last;
        std::uint32_t sequence{};
        Clock::time_point attempt_at{},verified_at{},sent_at{};
    } game;
    struct RosterStage {
        std::optional<native_agent_roster::Scope> request;
        native_agent_roster::Rows last;bool complete{};std::uint32_t sequence{};Clock::time_point sent{};
    } roster;
    struct NameStage {
        bool requested=false,repair_requested=false;std::uint32_t sequence{},last_complete{};std::uint16_t offset{};
        Clock::time_point started{},sent{},repair_at{};
        std::optional<native_npc_identity::Scope> scope;
        std::optional<native_npc_identity::Rows> pending,last;
    } names;
    struct RoleStage {
        std::optional<native_guest_role::Scope> request;
        std::optional<native_guest_role::HostSource> source;
        std::optional<native_guest_role::Frame> sent;
        struct SentGrant {native_guest_role::Frame frame;Clock::time_point at;};
        std::array<std::optional<SentGrant>,3> issued{};
        std::optional<SentGrant> acknowledged;
        native_guest_motion::Buffer motion;

        std::optional<native_guest_role::Solved> solved;
        Clock::time_point verified_at{},step_at{},sent_at{},first_sent{},ack_at{};
        std::uint32_t ack_sequence{};
        bool retired{},withdrawn{};
    } role;
    struct DialogueStage{
        bool subscribed{},handling{},host_speech{};std::uint32_t seen{},sent{};
        Clock::time_point accepted_at{},expires{},request_at{};
        std::optional<native_guest_dialogue::Request> pending,receipt_request;
        struct DeferredChoice{native_guest_dialogue::Request request;native_guest_dialogue::Outcome before;};
        std::optional<DeferredChoice> deferred;
        // Once native owner execution has completed, keep the exact returned
        // result even if preparing its two owning copies cannot allocate.
        struct CompletedChoice{native_guest_dialogue::Request request;native_guest_role::Frame ack;
            native_guest_dialogue::Outcome value;Clock::time_point at;};
        static_assert(std::is_nothrow_move_constructible_v<CompletedChoice>);
        std::optional<CompletedChoice> completed;
        native_guest_dialogue::Outcome current{native_guest_dialogue::Status::idle,{},{},{},{},{}};
        std::optional<std::pair<std::uint32_t,native_guest_dialogue::Outcome>> response;
        std::deque<std::pair<Clock::time_point,native_guest_dialogue::Event>> events;
    } dialogue;
    struct ActionStage {
        enum class ScopeMode{readonly,single,private_medicine,private_ground};
        struct ScopeStamp{ScopeMode mode;native_guest_action::Caps base;native_guest_role::Frame acknowledged;
            Clock::time_point at;std::vector<Endpoint::NativePartyMember> party;};
        bool scoped_channel{};std::optional<ScopeStamp> scoped;
        bool subscribed{},handling{},pickup_protocol{},supply_protocol{},box_protocol{},weapon_protocol{},combat_protocol{},treatment_protocol{},flight_protocol{},extended_protocol{},consumption_protocol{},gear_protocol{},expanded_boxes_protocol{},jacket_drop_protocol{},echo_protocol{},echo_drop_protocol{},echo_active_protocol{},medusa_protocol{},jacket_active_protocol{},flight_ready{},recovery{};std::uint32_t seen{};
        Clock::time_point combat_ready_at{},treatment_ready_at{},extended_ready_at{},consumption_ready_at{},jacket_ready_at{},expanded_boxes_ready_at{},jacket_drop_ready_at{},echo_ready_at{},echo_drop_ready_at{},echo_active_ready_at{},medusa_ready_at{},jacket_active_ready_at{};std::uint64_t discharge_highwater{};
        std::uint8_t extended_ready_mask{},consumption_ready_mask{},expanded_boxes_ready_mask{};bool extended_drop_ready{};
        Clock::time_point received{};
        std::optional<native_guest_action::Request> pending,deferred,receipt_request;
        std::optional<native_guest_action::Outcome> initial;
        std::optional<std::pair<std::uint32_t,native_guest_action::Outcome>> response;
    } managed_action;
    struct VisualSceneStage {
        std::optional<native_npc_identity::Scope> request;
        std::optional<native_ground_scene::Rows> last;
        std::uint32_t sequence{};Clock::time_point sent{},sent_source_at{};
        std::uint16_t sent_source_age{};bool timed{},sent_incomplete{};
    } observed_scene;
    struct AtmosphereStage {
        std::optional<native_atmosphere::Scope> request;
        std::uint32_t sequence{},revision{};Clock::time_point sent{};
        bool contact_requested{},latest_requested{},idle_requested{},burst_requested{};
        struct HostContact {ShelterGuide guide;native_atmosphere::Contact contact;std::uint64_t step{};Clock::time_point at{};};
        std::optional<HostContact> contact;
    } atmosphere;
    struct SolvedStage {
        std::optional<native_solved_body::Scope> request;
        std::optional<native_solved_body::HostSource> source;
        std::optional<native_solved_body::NativeSample> last;
        std::optional<native_solved_body::Frame> sent;
        Clock::time_point verified_at{},sent_at{};bool retired{},withdrawn{},path_requested{},psy_requested{};
    } solved_body;
    struct CombatStage {
        std::optional<native_combat::Scope> request;bool timed{},shots_requested{},shots_disposable{},reload_phase{},weapon_mount{};std::uint64_t shot_cursor{};
        std::optional<native_combat::Rows> last;std::optional<native_combat::Scope> last_scope;
        std::uint32_t sequence{};Clock::time_point sent{},considered{};
    } combat;
    struct PerceptionStage {
        std::optional<native_npc_perception::Scope> request;
        native_npc_perception::Rows last;bool cycles{},stalker{},parts{},global{},sight{};
        std::uint32_t sequence{};Clock::time_point sent{};
    } perception;
    struct QuestMarkerStage {
        std::optional<native_guest_role::Frame> request;
        std::uint32_t sequence{};Clock::time_point sent{};
        bool available{};
    } quest_markers;
    struct PlayerNameStage{
        std::optional<native_guest_role::Frame> request;
        std::uint32_t proposal{},sent_proposal{},sequence{};
        std::string nickname;native_player_names::Rows last;
        Clock::time_point updated{},sent{};
    } player_names;
    struct PartySleepStage{
        std::optional<native_guest_role::Frame> request;
        native_party_sleep::Ballot ballot;std::optional<native_party_sleep::State> sent;
        std::uint32_t sequence{};
    } sleep;
};
struct BoundObserverInput {
    observer_control::Lease lease;
    companion_input::Slot input;
    std::uint32_t feedback_seq{};
    Clock::time_point feedback_at{};
    ObserverActions actions{};
    NativeGuestStage native_guest{};
    // Actual host owner observation from publish_observer_feedback only.
    // Interest is read-only and has no bearing on any control/action grant.
    std::optional<companion_input::BodyPose> observed_body;
    Clock::time_point observed_body_at{};
};
struct Probe {
    bool control_capability=false,action_capability=false,native_guest_capable=false;
    bool visual_capable=false;std::uint32_t visual_sent{};std::uint64_t visual_grant{};
    bool corpse_capable=false;std::uint64_t corpse_grant{};
    std::uint32_t corpse_floor{},corpse_sent{},corpse_wire_sequence{},corpse_pending_source{},corpse_ranked_source{};
    std::uint8_t corpse_index{};Clock::time_point corpse_started{};
    std::shared_ptr<const corpse_pose::Image> corpse_pending,corpse_last;
    std::optional<corpse_pose::Position> corpse_center;
    corpse_pose::Rows corpse_ranked;
    bool companion_scene_capable=false;std::uint32_t companion_scene_seq{};
    std::uint64_t companion_scene_grant{};Clock::time_point companion_scene_sent_at{};observer_scene::Rows companion_scene_last;
    std::optional<bootstrap::Offer> control_offer;
    std::optional<lifetime::Owner> control_link;
    std::optional<BoundObserverInput> control;
    std::optional<observer_control::Lease> prior_control;
    std::uint64_t id{};bool entity_subscribed=false;std::uint32_t entity_sent=0;
    bool scene=false,camera=false,host_preview=false;std::uint32_t camera_sent=0,host_preview_sent=0;std::uint16_t scene_offset=0;std::uint32_t scene_sent=0;npc_scene::View scene_page,scene_last;
    Clock::time_point scene_started{};
    probe_scene_schedule::Rotation<probe_scene_schedule::count> presentation;
    bool journal_capable=false;JournalStream observer_journal;oxrmp::observer_journal::Supersession journal_supersession;
    std::uint32_t journal_sequence{},journal_epoch{};Clock::time_point journal_pulse{};
    std::optional<Profile> requested;
    std::optional<bootstrap::Token> offered;
    Clock::time_point started=Clock::now(),last_response{};std::uint32_t query_mark{};
};
std::map<ENetPeer*,Probe> probes;
std::uint64_t native_party_sleep_ticket{};
std::vector<observer_control::Lease> native_party_sleep_members;
std::optional<bootstrap::Offer> remote_offer;
    #include "entity_probe_impl.inc"
    #include "npc_scene_impl.inc"
static constexpr auto probe_ttl=std::chrono::milliseconds(bootstrap::observed_grace_ms);
    #include "observer_journal_impl.inc"
Clock::time_point last_probe_frame{},probe_queried{},probe_confirmed{};
std::uint32_t query_number{};bool query_pending=false,live_confirmed=false;
#include "native_guest_dialogue_state.inc"
#include "native_guest_action_state.inc"
#include "native_guest_actor_state.inc"
#include "observer_action_state.inc"
#include "observer_control_impl.inc"
#include "observer_scene_impl.inc"
#include "visual_overlay_impl.inc"
#include "corpse_scene_impl.inc"
#include "observer_action_impl.inc"
#include "native_guest_actor_impl.inc"
#include "native_guest_dialogue_impl.inc"
#include "native_guest_action_impl.inc"
bool refresh_probe(Clock::time_point now){
    if(!remote_offer||!probe_guest||!probe_guest->complete())return true;
    if(query_pending)return now-probe_queried<probe_ttl;
    if(live_confirmed&&now-probe_confirmed<std::chrono::milliseconds(600))return true;
    if(query_number==UINT32_MAX)return false;
    query_pending=true;probe_queried=now;
    return send_bytes(remote,bootstrap::wire::query(bootstrap::wire::Query::challenge,remote_offer->token,++query_number));
}
static std::uint64_t millis(Clock::time_point now){return std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();}
void probe_left(ENetPeer* peer){
    auto it=probes.find(peer);
    if(it!=probes.end()){if(probe_host)probe_host->leave(it->second.id);probes.erase(it);}
}
void drop_probe(ENetPeer* p){probe_left(p);enet_peer_disconnect_now(p,0);}
void revoke_probes(){
    checkpoint_stop_attached(); // independent checkpoint readers cannot cross a native baseline fence
    native_guest_dialogue_host_events.clear();native_guest_dialogue_enabled=false;native_guest_dialogue_host_seq=0;
    native_quest_marker_source={};
    native_guest_action_enabled=false;native_guest_action_readonly=false;native_guest_action_scoped=false;
    native_ground_rows.reset();native_ground_sampled={};
    native_world_props_source.reset();native_world_props_visible.clear();native_world_props_world=0;native_world_props_sampled={};
    native_atmosphere_source.reset();native_atmosphere_world=0;native_atmosphere_sampled={};
    native_managed_combat_rows.clear();native_managed_combat_sampled={};native_combat_shots.clear();native_combat_shot_serial=0;
    corpse_image.reset();corpse_sampled={};corpse_observed={};
    visual_rows.clear();native_combat_world_rows.clear();visual_sampled={};
    companion_scene_bodies.clear();companion_scene_sampled={};
    disable_observer_actions();
    npc_image.reset();npc_identity_rows.clear();npc_observed={};npc_sampled={};native_npc_perception_source.clear();native_npc_perception_world=0;native_npc_perception_sampled={};camera_pose.reset();camera_observed={};camera_sampled={};host_preview_actor.reset();host_preview_sampled={};
    entity_base.reset();entity_row.reset();entity_campaign={};entity_seq=0;entity_retired=false;
    if(!probe_host)return;
    for(auto it=probes.begin();it!=probes.end();){
        auto curr=it++;auto& x=curr->second;
        if(!x.offered)continue;
        revoke_observer(curr->first,x);
        if(!send_bytes(curr->first,bootstrap::wire::control(bootstrap::wire::Control::revoke,*x.offered))){drop_probe(curr->first);continue;}
        x.visual_sent=0;x.visual_grant=0;x.corpse_pending.reset();x.corpse_last.reset();x.corpse_center.reset();x.corpse_ranked.clear();x.corpse_sent=x.corpse_floor=x.corpse_wire_sequence=x.corpse_pending_source=x.corpse_ranked_source=0;x.corpse_grant=0;x.corpse_index=0;x.companion_scene_last.clear();x.companion_scene_seq=0;x.companion_scene_sent_at={};x.companion_scene_grant=0;
        x.scene_page.reset();x.scene_last.reset();x.scene_sent=0;x.camera_sent=0;x.host_preview_sent=0;x.scene_offset=0;x.presentation={};
        x.observer_journal={};x.journal_supersession={};x.journal_sequence=x.journal_epoch=0;x.journal_pulse={};
        x.entity_subscribed=false;x.entity_sent=0;x.offered.reset();x.query_mark=0;x.last_response={};
    }
    enet_host_flush(host);
}
void invalidate_probe(){checkpoint_stop_attached();if(probe_host){probe_host->fence();revoke_probes();}}
std::size_t managed_probe_count()const noexcept{
    std::size_t count=0;
    for(const auto& row:probes)if(row.second.native_guest_capable)++count;
    return count;
}
bool service_probe(const ENetEvent& e){
    using namespace bootstrap;
    const auto now=Clock::now();
    if(server)discard_sleep_handshakes(now,e.peer);
    if(e.type==ENET_EVENT_TYPE_CONNECT){
        if(server){
            if(sleep_admission_owner(now)&&probes.find(e.peer)==probes.end()){drop_probe(e.peer);return true;}
            // Refuse the previous managed dialogue build before creating
            // any probe/role. Unknown older hosts cannot admit NPSC as a
            // native role either; never downgrade to an admitted OV7 actor.
            if(e.data==native_guest_actor::previous_capability){drop_probe(e.peer);return true;}
            const bool managed=e.data==native_guest_actor::capability;
            if(!probe_host||probes.size()>=max_guests||!next||
               (managed&&managed_probe_count()>=max_managed_guests)){drop_probe(e.peer);return true;}
            auto& peer=probes[e.peer];peer.id=next++;
            peer.native_guest_capable=managed;
            peer.action_capability=e.data==observer_action::capability||peer.native_guest_capable;
            peer.corpse_capable=e.data==corpse_pose::capability;
            peer.visual_capable=e.data==visual_overlay::capability||peer.corpse_capable;
            peer.companion_scene_capable=e.data==observer_scene::capability||peer.action_capability||peer.visual_capable;
            peer.journal_capable=observer_journal::capable(e.data)||peer.companion_scene_capable;
            peer.control_capability=e.data==observer_control::capability||e.data==npc_scene::controlled_host_capability||e.data==observer_journal::control_capability||peer.companion_scene_capable;
            peer.host_preview=npc_scene::host_preview_capable(e.data)||peer.journal_capable;
            peer.camera=e.data==npc_scene::camera_capability||e.data==npc_scene::host_capability||e.data==observer_journal::camera_capability;
            peer.scene=peer.control_capability||peer.camera||e.data==npc_scene::capability;
            return true;
        }
        return send_bytes(remote,wire::request(profile));
    }
    if(e.type==ENET_EVENT_TYPE_DISCONNECT){
        if(!server)return false;
        probe_left(e.peer);return true;
    }
    if(e.type!=ENET_EVENT_TYPE_RECEIVE)return true;
    std::unique_ptr<ENetPacket,decltype(&enet_packet_destroy)> pkt(e.packet,enet_packet_destroy);
    if(pkt&&observer_control::wire::prefix(pkt->data,pkt->dataLength))return service_observer(e,pkt->data,pkt->dataLength,now);
    if(pkt&&observer_action::wire::prefix(pkt->data,pkt->dataLength))return service_observer_action(e,pkt->data,pkt->dataLength,now);
    if(pkt&&native_guest_dialogue::wire::prefix(pkt->data,pkt->dataLength))return service_native_guest_dialogue(e,pkt->data,pkt->dataLength,now);
    if(pkt&&native_guest_action::wire::prefix(pkt->data,pkt->dataLength))return service_native_guest_action(e,pkt->data,pkt->dataLength,now);
    if(pkt&&native_guest_actor::wire::prefix(pkt->data,pkt->dataLength))return service_native_guest_actor(e,pkt->data,pkt->dataLength,now);
    if(!pkt||e.channelID!=0){if(server){drop_probe(e.peer);return true;}return false;}
    const auto* d=pkt->data;const auto n=pkt->dataLength;
    if(server){
        auto it=probes.find(e.peer);
        // No production path accepts peer claims of native install. Staging
        // does not prove that the private actor inventory has been isolated.
        if(auto q=wire::queried(d,n,wire::Query::challenge)){
            if(it==probes.end()||!it->second.requested){drop_probe(e.peer);return true;}
            auto& m=it->second;
            if(!m.offered||!(q->first==*m.offered)||ground_blocked||travel_frozen)return true; // fenced in transit
            if(q->second<=m.query_mark||now-m.last_response<std::chrono::milliseconds(100))return true;
            m.query_mark=q->second;m.last_response=now;
            if(!send_bytes(e.peer,wire::query(wire::Query::response,*m.offered,q->second)))drop_probe(e.peer);
            return true;
        }
        if(auto t=entity_probe::wire::subscribed(d,n)){
            if(it==probes.end()||!it->second.requested){drop_probe(e.peer);return true;}
            auto& m=it->second;
            if(!m.offered||!(*t==*m.offered)||!m.query_mark||ground_blocked||travel_frozen)return true;
            m.entity_subscribed=true;return true;
        }
        auto req=wire::requested(d,n);
        if(it==probes.end()||it->second.requested||!req||!compatible_world(profile,*req)){drop_probe(e.peer);return true;}
        it->second.requested=std::move(*req);return true;
    }
    if(e.peer!=remote)return false;
    if(corpse_pose::wire::prefix(d,n)){
        if(!corpse_requested&&!native_guest_visual_current(now))return native_guest_actor_requested; // retired optional own grant
        const auto f=corpse_pose::wire::decode(d,n);if(!f)return false;
        if(!observer_guest_current(f->token,now)||!observer_permit||f->grant!=observer_permit->key.serial)return true;
        if(!corpse_mirror.apply(f->token,observer_permit->key.serial,*f,now))return false;
        return true;
    }
    if(visual_overlay::wire::prefix(d,n)||visual_overlay::wire::prefix_extended(d,n)){
        const bool extended=visual_overlay::wire::prefix_extended(d,n);
        if(extended&&!native_guest_visual_current(now))return native_guest_actor_requested; // delayed retired optional grant
        if(!extended&&!visual_requested)return false;
        auto f=extended?visual_overlay::wire::decode_extended(d,n):visual_overlay::wire::decode(d,n);if(!f)return false;
        if(!observer_guest_current(f->token,now)||!observer_permit||f->grant!=observer_permit->key.serial)return true;
        if(!visual_mirror.apply(f->token,observer_permit->key.serial,std::move(*f)))return false;
        visual_received=now;return true;
    }
    if(observer_scene::wire::prefix(d,n)){
        if(!companion_scene_requested)return false;
        const auto f=observer_scene::wire::decode(d,n);if(!f)return false;
        // A reliable frame can race a locally stopped grant. Withdraw it,
        // never revive a peer model after the observer's own lease was lost.
        if(!observer_guest_current(f->token,now)||!observer_permit||f->grant!=observer_permit->key.serial)return true;
        if(!companion_scene_mirror.apply(f->token,observer_permit->key.serial,*f))return false;
        companion_scene_received=now;return true;
    }
    if(npc_scene::wire::host_header(d,n)){
        if(!host_preview_requested||!live_confirmed||!remote_offer||!probe_guest||!probe_guest->complete())return false;
        const auto f=npc_scene::wire::host_decode(d,n);
        if(!f||!host_preview_mirror.apply(remote_offer->token,*f,now))return false;
        host_preview_received=now;return true;
    }
    if(observer_journal::wire::prefix(d,n)){
        if(!journal_requested||!live_confirmed||!remote_offer||!probe_guest||!probe_guest->complete())return false;
        const auto f=observer_journal::wire::decode(d,n);
        if(!f||!observer_journal_mirror.apply(*remote_offer,*f))return false;
        if(observer_journal_mirror.view())observer_journal_received=now;
        return true;
    }
    if(npc_scene::wire::camera_header(d,n)){
        if(!scene_requested||!live_confirmed||!remote_offer||!probe_guest||!probe_guest->complete())return false;
        const auto f=npc_scene::wire::camera_decode(d,n);
        if(!f||!camera_mirror.apply(remote_offer->token,*f))return false;
        camera_received=now;return true;
    }
    if(npc_scene::wire::header(d,n)){
        if(!scene_requested||!live_confirmed||!remote_offer||!probe_guest||!probe_guest->complete())return false;
        const auto f=npc_scene::wire::decode(d,n);
        if(!f||!npc_mirror.apply(remote_offer->token,*f,now))return false;
        return true;
    }
    if(auto frame=entity_probe::wire::decode(d,n)){
        if(!remote_offer||!entity_requested||!probe_guest||!probe_guest->complete())return false;
        return entity_mirror.apply(remote_offer->token,*frame);
    }
    const auto valid_control=[&](wire::Control c){auto t=wire::controlled(d,n,c);return t&&remote_offer&&remote_offer->token==*t;};
    if(valid_control(wire::Control::revoke)){
        if(probe_guest)probe_guest->fence();
        reset_observer_guest();corpse_mirror={};visual_mirror={};visual_received={};companion_scene_mirror={};companion_scene_received={};
        native_agent_roster_supported_token.reset();entity_requested=false;entity_mirror={};npc_mirror={};camera_mirror={};camera_received={};host_preview_mirror={};host_preview_received={};observer_journal_mirror={};observer_journal_received={};remote_offer.reset();last_probe_frame={};query_pending=live_confirmed=false;return true;
    }
    if(auto q=wire::queried(d,n,wire::Query::response)){
        if(!remote_offer||!(remote_offer->token==q->first))return true; // prior revoked offer
        if(!query_pending||query_number!=q->second||now-probe_queried>=probe_ttl)return false;
        last_probe_frame=probe_confirmed=now;query_pending=false;live_confirmed=true;return true;
    }
    auto f=wire::unpack(d,n);if(!f)return false;
    if(auto o=std::get_if<Offer>(&*f)){
        if(o->basis!=Basis::live_after_save)return false;
        if(!probe_guest)probe_guest.emplace(o->token.session,o->token.peer);
        if(!probe_guest->begin(*o,profile))return false;
        reset_observer_guest();corpse_mirror={};visual_mirror={};visual_received={};companion_scene_mirror={};companion_scene_received={};
        native_agent_roster_supported_token.reset();entity_requested=false;entity_mirror={};npc_mirror={};camera_mirror={};camera_received={};host_preview_mirror={};host_preview_received={};observer_journal_mirror={};observer_journal_received={};remote_offer=*o;last_probe_frame=now;query_pending=live_confirmed=false;return true;
    }
    if(auto row=std::get_if<Piece>(&*f)){
        if(!probe_guest||!remote_offer||!probe_guest->receive(*row))return false;
        last_probe_frame=now;return true;
    }
    return false;
}
void flush_probes(Clock::time_point now){
    using namespace bootstrap;
    if(!probe_host)return;
    // Also cover ENet's pre-CONNECT partial handshakes when poll returned
    // no event. The native owner is observed only after this cleanup.
    discard_sleep_handshakes(now);
    for(auto it=probes.begin();it!=probes.end();){
        auto curr=it++;auto* peer=curr->first;auto& m=curr->second;
        if(now-m.started>=std::chrono::milliseconds(pending_ms)&&
           (!m.native_guest_capable||!m.offered||!m.control||m.control->native_guest.role.retired||
            !probe_host->managed_observation_open(*m.offered,millis(m.started),millis(now)))){drop_probe(peer);continue;}
        expire_observer_actions(peer,m,now);
        flush_observer(peer,m,now);
        flush_native_guest_actor(peer,m,now);
        // Own action receipts and quest replies precede optional speech or
        // scene rows. They use the reserved ordered-control quota below.
        flush_native_guest_action(peer,m,now);
        flush_native_guest_dialogue(peer,m,now);
        flush_native_party_sleep(peer,m,now);
        if(!m.requested||travel_frozen||ground_blocked||!sent_ready)continue;
        auto writable=[&]{return probe_scene_room(peer);};
        if(!writable())continue;
        if(!m.offered){
            auto o=probe_host->offer(m.id,*m.requested,millis(now));if(!o)continue;
            if(!send_bytes(peer,wire::pack(*o))){drop_probe(peer);continue;}
            m.offered=o->token;
            if(m.control_capability)m.control_offer=*o;
        }
        bool failed=false;
        for(unsigned i=0;i<8&&writable();++i){
            auto row=probe_host->next(m.id);if(!row)break;
            if(!send_bytes(peer,wire::pack(*row))){failed=true;break;}
        }
        if(failed){drop_probe(peer);continue;}
        // A managed reader must see canonical quest progress before another
        // moving preview consumes the last bulk slot. The journal cursor is
        // still paced and bounded; older observer ordering stays unchanged.
        const bool managed=m.control&&m.control->native_guest.role.source&&!m.control->native_guest.role.retired;
        // Complete membership is a small atomic reliable image, sent only
        // for its own negotiated reader. Reserve enough bulk capacity for
        // that packet instead of letting smaller poses consume each opening.
        bool reserve_roster=false;
        if(writable()&&!flush_native_agent_roster(peer,m,now,reserve_roster)){drop_probe(peer);continue;}
        if(reserve_roster)continue;
        if(managed&&writable()&&!flush_observer_journal(peer,m,now)){drop_probe(peer);continue;}
        // Each stream uses its original scope/expiry/cadence and immutable
        // page cursor. Under WAN pressure fixed presentation order would
        // let frequently updated camera/NPC pages consume every newly
        // available slot before names, ground, weather or NPC attention.
        auto flush_scene=[&](std::size_t slot){
            switch(static_cast<probe_scene_schedule::Stream>(slot)){
            case probe_scene_schedule::Stream::entity:return flush_entity(peer,m);
            case probe_scene_schedule::Stream::camera:return flush_camera(peer,m,now);
            case probe_scene_schedule::Stream::host_preview:return flush_host_preview(peer,m,now);
            case probe_scene_schedule::Stream::observer_journal:return managed||flush_observer_journal(peer,m,now);
            case probe_scene_schedule::Stream::companion:return flush_companion_scene(peer,m,now);
            case probe_scene_schedule::Stream::visual:return flush_visual_overlay(peer,m,now);
            case probe_scene_schedule::Stream::corpse:return flush_corpse_scene(peer,m,now);
            case probe_scene_schedule::Stream::npc:return flush_npc(peer,m,now);
            case probe_scene_schedule::Stream::identity:return flush_native_npc_identity(peer,m,now);
            case probe_scene_schedule::Stream::ground:return flush_native_ground_scene(peer,m,now);
            case probe_scene_schedule::Stream::atmosphere:return flush_native_atmosphere(peer,m,now);
            case probe_scene_schedule::Stream::combat:return flush_native_combat(peer,m,now);
            case probe_scene_schedule::Stream::perception:return flush_native_npc_perception(peer,m,now);
            case probe_scene_schedule::Stream::world_props:return flush_native_world_props(peer,m,now);
            case probe_scene_schedule::Stream::quest_markers:return flush_native_quest_markers(peer,m,now);
            case probe_scene_schedule::Stream::player_names:return flush_native_player_names(peer,m,now);
            case probe_scene_schedule::Stream::end:break;
            }
            return false;
        };
        if(m.native_guest_capable){
            if(!m.presentation.run(writable,flush_scene))drop_probe(peer);
        }else{
            // Old peers keep their exact pre-OV order and channel zero.
            for(std::size_t slot=0;slot<probe_scene_schedule::count&&writable();++slot){
                if(!flush_scene(slot)){drop_probe(peer);break;}
            }
        }

    }
}
