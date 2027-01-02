// Dedicated authenticated checkpoint-only mode. No ordinary OX/OB
// dispatch, Ready, gameplay authority, filename or native load command.
bool checkpoint_only=false;
ENetHost* checkpoint_listener=nullptr;
std::optional<checkpoint_vpn::Binding> checkpoint_vpn_scope;
Clock::time_point checkpoint_vpn_checked{};
bool checkpoint_vpn_current(Clock::time_point now)noexcept{
    try{
    if(!checkpoint_vpn_scope)return true;
    if(checkpoint_vpn_checked!=Clock::time_point{}&&now>=checkpoint_vpn_checked&&
       now-checkpoint_vpn_checked<std::chrono::seconds(1))return true;
    if(!checkpoint_vpn::current(*checkpoint_vpn_scope))return false;
    if(server){
        // Losing one guest's route must not remove the other owners.
        for(auto it=checkpoint_peers.begin();it!=checkpoint_peers.end();){
            auto* peer=it++->first;
            if(!checkpoint_vpn::peer_allowed(*checkpoint_vpn_scope,peer->address.host))checkpoint_drop(peer);
        }
    }else if(!remote||!checkpoint_vpn::peer_allowed(*checkpoint_vpn_scope,remote->address.host))return false;
    checkpoint_vpn_checked=now;return true;
    }catch(...){return false;}
}
struct CheckpointAttachment{
    lifetime::Mark owner;Profile target;bootstrap::BaselineId base;party_profile::Guid campaign;std::uint32_t generation{};
    std::thread::id thread;
};
std::optional<CheckpointAttachment> checkpoint_attachment;
static bool checkpoint_same_profile(const Profile& a,const Profile& b)noexcept{
    return a.game==b.game&&a.protocol==b.protocol&&a.adapter==b.adapter&&a.manifest==b.manifest;
}
std::uint64_t checkpoint_session{},checkpoint_serial{};
struct CheckpointSource{
    Profile target;party_profile::Guid campaign;bootstrap::BaselineId base;
    checkpoint_transfer::Digest digest,content;std::shared_ptr<const Bytes> bytes;lifetime::Mark native;
};
std::optional<CheckpointSource> checkpoint_source;
std::optional<bootstrap::BaselineId> checkpoint_last_base;
std::vector<remote_member_auth::CredentialPtr> checkpoint_approved;
enum class CheckpointNativePhase{idle,requested,approved,awaiting_ack,acknowledged,confirming,active};
struct CheckpointNativeOwner{
    CheckpointNativePhase phase=CheckpointNativePhase::idle;
    std::uint64_t request_serial{};
    lifetime::Mark owner;std::optional<lifetime::Owner> pending;
    Clock::time_point changed{},heartbeat{};
    std::shared_ptr<checkpoint_transfer::LiveProof> proof;
    bool current(Clock::time_point now)const noexcept{
        namespace ct=checkpoint_transfer;
        if(phase==CheckpointNativePhase::idle)return true;
        if(!request_serial||changed==Clock::time_point{}||now<changed)return false;
        if(phase==CheckpointNativePhase::active)return owner.alive()&&proof&&proof->live();
        // Host pending approval has a distinct long UI budget. Once a local
        // native owner is bound, the short ACK/confirmation budget applies.
        if(phase!=CheckpointNativePhase::requested&&!owner.alive())return false;
        return now-changed<(phase==CheckpointNativePhase::requested?ct::native_request_timeout:ct::idle_timeout);
    }
};
enum class CheckpointLoadPhase{idle,requested,grant_pending,granted,loading,resuming,awaiting_ack,finished};
struct CheckpointLoadOwner{
    CheckpointLoadPhase phase=CheckpointLoadPhase::idle;
    std::uint64_t serial{};
    lifetime::Mark route,install;
    std::optional<lifetime::Owner> reservation;
    Clock::time_point deadline{},challenge_deadline{};
    Bytes challenge;
    bool held()const noexcept{return phase==CheckpointLoadPhase::loading||phase==CheckpointLoadPhase::resuming||phase==CheckpointLoadPhase::awaiting_ack;}
    bool reserved()const noexcept{return phase!=CheckpointLoadPhase::idle&&phase!=CheckpointLoadPhase::finished;}
    bool exposed()const noexcept{return phase==CheckpointLoadPhase::granted||held();}
    bool current(Clock::time_point now,bool guest)const noexcept{
        namespace ct=checkpoint_transfer;
        if(phase==CheckpointLoadPhase::idle)return true;
        if(guest&&(!route.alive()||((phase==CheckpointLoadPhase::resuming||phase==CheckpointLoadPhase::finished)&&!install.alive())))return false;
        if(phase==CheckpointLoadPhase::finished)return true;
        if(!serial||now>=deadline||deadline-now>ct::native_load_timeout)return false;
        return (phase!=CheckpointLoadPhase::resuming&&phase!=CheckpointLoadPhase::awaiting_ack)||(challenge_deadline!=Clock::time_point{}&&now<challenge_deadline);
    }
};
// Only an authenticated, already completed checkpoint peer in its exact
// one-shot reservation can hold ENet through a synchronous native loader.
// Once that reservation ends, restore the pinned defaults immediately.
static void checkpoint_load_timeout(ENetPeer* peer,bool reserved)noexcept{
    if(!peer)return;
    const auto ms=static_cast<enet_uint32>(std::chrono::duration_cast<std::chrono::milliseconds>(checkpoint_transfer::native_load_timeout).count());
    if(reserved)enet_peer_timeout(peer,ENET_PEER_TIMEOUT_LIMIT,ms,ms);
    else enet_peer_timeout(peer,0,0,0);
}
struct CheckpointMotionHostLane{
    observer_control::Lease lease;personal::Binding member;
    native_guest_role::HostSource role;native_solved_body::HostSource body;
    native_guest_role::Scope scope;native_guest_role::Solved solved;
    native_solved_body::Sample sample;
    Clock::time_point verified_at{},step_at{},sent_at{},ack_at{};
    struct Issued{native_guest_role::Frame frame;Clock::time_point at;};
    std::array<std::optional<Issued>,remote_native_motion::active_feedback_receipts> issued{};
    std::optional<Issued> acknowledged;
    remote_native_motion::ConfirmedAcks confirmed_acks{}; // actual fresh ACKs, same role and original issue/arrival stamps
    std::uint32_t feedback_sequence{},first_issued_sequence{};std::uint64_t continuity_step{};
    std::optional<native_guest_role::Scope> continuity_scope;
    native_guest_motion::Buffer motion;
    bool retired{};
    bool current(Clock::time_point now)const noexcept{
        return !retired&&lease.alive()&&role.alive()&&body.alive()&&now>=verified_at&&now>=step_at&&
            now-verified_at<remote_native_motion::source_ttl&&now-step_at<remote_native_motion::source_ttl;
    }
};
#include "checkpoint_native_inventory_state.inc"
#include "checkpoint_native_bag_state.inc"
#include "checkpoint_native_gift_state.inc"
#include "checkpoint_native_dialogue_state.inc"
#include "checkpoint_native_load_vote_state.inc"
#include "checkpoint_native_sleep_state.inc"
struct CheckpointMotionPeer{
    std::optional<bootstrap::Token> subscribed;
    checkpoint_read_schedule::Rotation read_schedule;
    std::uint64_t journal_read_serial{},marker_read_serial{};
    std::optional<native_guest_role::Frame> journal_subscription;JournalStream journal_cursor;
    observer_journal::Supersession journal_supersession;std::uint32_t journal_sequence{};Clock::time_point journal_pulse{};
    bool journal_room_blocked{};
    std::optional<native_guest_role::Frame> marker_subscription;std::uint32_t marker_sequence{};
    Clock::time_point marker_sent{};bool marker_available{};JournalPtr marker_book;
    struct Watch{std::uint64_t request{},sequence{},publication{};std::size_t offset{};bool joined{};
        std::optional<remote_dialogue_watch::Key> key;
        std::optional<remote_dialogue_watch::Conversation> pending,sent;Clock::time_point at{};} watch;

    CheckpointLoadVotePeer load_vote;CheckpointSleepPeer sleep;
    std::uint64_t received_reliable{},received_wish{},sent_reliable{};
    std::optional<CheckpointMotionHostLane> lane;
    std::optional<native_guest_role::Frame> scene_subscription;
    std::optional<native_guest_role::Frame> artifact_subscription;
    std::uint64_t artifact_sequence{},artifact_request_serial{};
    std::optional<native_guest_role::Frame> weather_subscription;
    std::uint64_t weather_sequence{},weather_request_serial{};std::uint32_t weather_revision{};bool weather_stage_protocol{},weather_av_protocol{};
    std::uint32_t scene_sequence{};std::uint64_t scene_request_serial{};Clock::time_point scene_sent{};bool scene_complete{};
    std::optional<native_guest_role::Frame> detail_subscription;
    bool death_first{true};std::uint32_t detail_near_sequence{};
    std::uint64_t detail_request_serial{};std::uint32_t detail_sequence{};std::size_t detail_next_page{1};
    std::optional<native_guest_role::Frame> death_subscription;
    std::uint64_t death_request_serial{};std::uint32_t death_sequence{};
    std::optional<native_player_names::Frame> party_subscription;
    std::uint64_t party_request_serial{};std::uint32_t party_sequence{};Clock::time_point party_sent{};
    bool party_complete{};std::vector<std::pair<std::uint64_t,std::uint64_t>> party_membership;


};
struct CheckpointMotionGuest{
    bootstrap::Offer admitted;native_guest_role::LocalSource owner;native_guest_role::Scope local_scope;
    Clock::time_point started{},received{},ack_at{},wish_at{};
    std::uint64_t sent_reliable{},sent_wish{},received_reliable{};
    std::uint32_t wish_ordinal{},continuity_sequence{};std::uint64_t continuity_role{},continuity_step{};
    std::optional<remote_native_motion::Feedback> feedback,acknowledged;
    native_solved_body::Mirror mirror;
    std::uint64_t journal_read_serial{},marker_read_serial{};Clock::time_point journal_requested_at{},marker_requested_at{};bool marker_displayable{};
    std::optional<native_guest_role::Frame> journal_subscription,journal_last_ack;observer_journal::Mirror journal_mirror;Clock::time_point journal_received{};
    std::optional<native_guest_role::Frame> marker_subscription;native_quest_markers::Mirror marker_mirror;std::uint32_t marker_received_serial{};
    struct Watch{std::uint64_t request{},received{};bool joined{},skipping{};remote_dialogue_watch::Mirror mirror;} watch;

    std::optional<native_guest_role::Frame> scene_subscription;remote_live_scene::Mirror scene_mirror;
    std::optional<native_guest_role::Frame> artifact_subscription;remote_artifacts::Mirror artifact_mirror;
    std::uint64_t artifact_request_serial{};Clock::time_point artifact_requested_at{};
    std::optional<native_guest_role::Frame> weather_subscription;remote_live_weather::Mirror weather_mirror;
    std::uint64_t weather_request_serial{};Clock::time_point weather_requested_at{};
    std::uint64_t scene_request_serial{};Clock::time_point scene_requested_at{};
    std::optional<native_guest_role::Frame> detail_subscription;
    std::uint64_t detail_request_serial{};Clock::time_point detail_requested_at{};
    remote_live_scene::detail::Mirror detail_mirror;
    std::optional<native_guest_role::Frame> death_subscription;
    std::uint64_t death_request_serial{};Clock::time_point death_requested_at{};
    remote_live_scene::death::Mirror death_mirror;
    std::optional<native_player_names::Frame> party_subscription;
    std::uint64_t party_request_serial{};Clock::time_point party_requested_at{};
    remote_live_scene::party::Mirror party_mirror;

    CheckpointInventoryGuest inventory;CheckpointBagGuest bag_edition;CheckpointGiftGuest gift;CheckpointDialogueGuest dialogue;CheckpointLoadVoteGuest load_vote;CheckpointSleepGuest sleep;
    bool current(Clock::time_point now)const noexcept{
        if(!owner.alive()||now<started)return false;
        return feedback?now>=received&&now-received<remote_native_motion::source_ttl:now-started<remote_native_motion::subscribe_timeout;
    }
};
enum class CheckpointContextPhase{idle,requested,grant_pending,reserved,holding,resuming,awaiting_ack,awaiting_feedback,finished};
struct CheckpointContextHold{
    CheckpointContextPhase phase=CheckpointContextPhase::idle;
    std::optional<native_guest_role::Scope> original;
    std::optional<checkpoint_native_role_wire::Context> setup;
    std::uint64_t serial{};std::uint32_t discarded_actor{},discarded_game{},discarded_pending{},feedback_floor{};bool feedback_seen{};
    lifetime::Mark scene;std::optional<lifetime::Owner> reservation;
    Clock::time_point deadline{},challenge_deadline{};Bytes challenge,response;
    bool held()const noexcept{return phase==CheckpointContextPhase::holding||phase==CheckpointContextPhase::resuming||phase==CheckpointContextPhase::awaiting_ack;}
    bool reserved()const noexcept{return phase!=CheckpointContextPhase::idle&&phase!=CheckpointContextPhase::finished;}
    bool exposed()const noexcept{return phase==CheckpointContextPhase::reserved||held();}
    bool retaining()const noexcept{return exposed()||phase==CheckpointContextPhase::awaiting_feedback;}
    bool current(Clock::time_point now,bool guest)const noexcept{
        namespace ct=checkpoint_transfer;
        if(!reserved())return true;
        if(!serial||!original||now>=deadline||deadline-now>ct::native_context_timeout||
           (guest&&(!scene.alive()||!reservation||!setup)))return false;
        return (phase!=CheckpointContextPhase::resuming&&phase!=CheckpointContextPhase::awaiting_ack&&
                phase!=CheckpointContextPhase::awaiting_feedback)||(challenge_deadline!=Clock::time_point{}&&now<challenge_deadline);
    }
};
static void checkpoint_context_timeout(ENetPeer* peer,bool reserved)noexcept{
    if(!peer)return;
    const auto ms=static_cast<enet_uint32>(std::chrono::duration_cast<std::chrono::milliseconds>(checkpoint_transfer::native_context_timeout).count());
    if(reserved)enet_peer_timeout(peer,ENET_PEER_TIMEOUT_LIMIT,ms,ms);
    else enet_peer_timeout(peer,0,0,0);
}
struct CheckpointLateFirstHost{
    checkpoint_native_role_wire::LateFirst notice;lifetime::Mark trial;Clock::time_point deadline{};bool sent{},acknowledged{};
};
struct CheckpointLateFirstGuest{
    checkpoint_native_role_wire::LateFirst notice;Clock::time_point deadline{};bool acknowledged{};
};
struct CheckpointTimedActorContext{checkpoint_native_role_wire::Context frame;Clock::time_point at;};
struct CheckpointTimedSolved{native_solved_body::Frame frame;Clock::time_point at;};
struct CheckpointTimedRole{native_guest_role::Frame frame;Clock::time_point at;};
struct CheckpointActorStage{
    std::uint64_t grant{};
    std::optional<native_guest_actor::Source> source;
    std::optional<native_guest_actor::Observation> actual;
    std::optional<native_guest_actor::GameClock> clock;
    Clock::time_point verified_at{},sent_at{},solved_at{},role_at{},role_sent_at{},ack_at{},step_at{};
    std::optional<CheckpointTimedActorContext> context;
    std::array<std::optional<CheckpointTimedActorContext>,remote_native_motion::pending_context_receipts> contexts{};
    std::optional<native_guest_role::Scope> requested;
    std::optional<native_solved_body::HostSource> solved_source;
    std::optional<native_solved_body::NativeSample> solved_sample;
    std::optional<CheckpointTimedSolved> solved_sent;
    std::optional<native_guest_role::HostSource> role_source;
    std::optional<native_guest_role::Solved> role_sample;
    std::optional<CheckpointTimedRole> role_sent,acknowledged;
    std::array<std::optional<CheckpointTimedRole>,3> issued{};
    bool retired{};
};
struct CheckpointGuestActor{
    std::optional<CheckpointTimedActorContext> context;
    std::array<std::optional<CheckpointTimedActorContext>,16> contexts{};
    std::optional<native_guest_role::LocalSource> local;
    std::optional<native_guest_role::Scope> requested;
    native_solved_body::Mirror mirror;
    std::optional<CheckpointTimedSolved> solved;
    std::array<std::optional<CheckpointTimedSolved>,16> solved_rows{};
    std::optional<CheckpointTimedRole> role;
    std::optional<CheckpointTimedSolved> role_body;
    std::optional<native_guest_role::Frame> ack_role;std::optional<native_solved_body::Frame> ack_body;
    std::uint32_t ack{};
};
struct CheckpointPendingLink{
    bootstrap::Host host;bootstrap::Offer offer;lifetime::Mark writer;
    Clock::time_point prepared{};std::optional<bootstrap::Piece> piece;
    std::optional<observer_control::Lease> armed;
    bool offer_sent{},observed{},confirmed{};
    struct Issued{checkpoint_transfer::PendingFeedback frame;Clock::time_point at;};
    std::array<std::optional<Issued>,remote_native_motion::pending_context_receipts> feedback{};
    std::optional<Issued> acknowledged;
    std::uint32_t sequence{},seen_ack{},answer_ms{};Clock::time_point feedback_at{},ack_at{};
    CheckpointActorStage actor;
};
struct CheckpointGuestLink{
    bootstrap::Offer offer;bootstrap::Guest observer;
    bool ack_sent{},confirmed{};
    std::optional<checkpoint_transfer::PendingFeedback> feedback;Clock::time_point feedback_at{};
};
struct CheckpointPeer{
    lifetime::Owner link;
    Clock::time_point started{},activity{},pulse{};
    checkpoint_transfer::Phase phase=checkpoint_transfer::Phase::waiting;
    std::optional<checkpoint_transfer::Selection> selected;
    std::unique_ptr<remote_member_auth::Host> auth;
    std::unique_ptr<remote_member_auth::pairing::Exchange> pairing;
    std::uint64_t pairing_id{};
    std::optional<checkpoint_vpn::PairingRoute> pairing_route;
    std::optional<personal::Guid> pairing_member;
    std::uint64_t serial{},offset{},received_serial{};bool confirmed{};
    CheckpointNativeOwner native;CheckpointLoadOwner load;CheckpointMotionPeer control;CheckpointInventoryPeer inventory;CheckpointBagPeer bag_edition;CheckpointGiftPeer gift;CheckpointDialoguePeer dialogue;CheckpointContextHold context_hold;
    std::optional<CheckpointPendingLink> pending_link;std::optional<CheckpointLateFirstHost> late_first;
};
std::map<ENetPeer*,CheckpointPeer> checkpoint_peers;
// At most three new crypto attempts per source address and six per ten
// seconds on this listener; three guests on one test PC may join together.
std::deque<std::pair<std::uint32_t,Clock::time_point>> checkpoint_pair_attempts;
std::optional<CheckpointHostSleep> checkpoint_sleep;std::uint64_t checkpoint_sleep_last_ticket{};
std::optional<CheckpointHostLoadVote> checkpoint_load_vote;std::uint64_t checkpoint_load_vote_last_ticket{};
std::uint32_t checkpoint_dialogue_event_sequence{};std::deque<native_guest_dialogue::Event> checkpoint_dialogue_host_events;
// Actual native census + animation source from the current host owner frame.
struct CheckpointSceneCycles {
    std::uint32_t world{};Clock::time_point at{};native_npc_perception::HostRows rows;
};
CheckpointSceneCycles checkpoint_scene_cycles;
std::map<std::uint64_t,std::uint64_t> checkpoint_scene_models;
std::uint32_t checkpoint_scene_model_world{};Clock::time_point checkpoint_scene_model_at{};
checkpoint_transfer::ClientHello checkpoint_local;
std::optional<checkpoint_transfer::Selection> checkpoint_selected;
std::unique_ptr<remote_member_auth::Guest> checkpoint_guest_auth;
std::unique_ptr<remote_member_auth::pairing::Exchange> checkpoint_guest_pairing;
remote_member_auth::CredentialPtr checkpoint_pairing_credential;
std::optional<checkpoint_vpn::PairingRoute> checkpoint_guest_pair_route;
remote_member_auth::CredentialPtr checkpoint_guest_credential;
std::optional<lifetime::Owner> checkpoint_link;
checkpoint_transfer::Phase checkpoint_phase=checkpoint_transfer::Phase::waiting;
Clock::time_point checkpoint_activity{};
std::uint64_t checkpoint_received_serial{},checkpoint_received_bytes{},checkpoint_sent_serial{};
CheckpointNativeOwner checkpoint_native;CheckpointLoadOwner checkpoint_load;CheckpointContextHold checkpoint_context_hold;
std::optional<CheckpointMotionGuest> checkpoint_motion_guest;
std::optional<CheckpointGuestLink> checkpoint_guest_link;
CheckpointGuestActor checkpoint_guest_actor;std::optional<CheckpointLateFirstGuest> checkpoint_late_first_guest;
std::shared_ptr<Bytes> checkpoint_receiving;
checkpoint_digest::Sha256 checkpoint_receive_hash;
std::uint64_t checkpoint_receive_receipt=14695981039346656037ull;
std::shared_ptr<const Bytes> checkpoint_image;
std::shared_ptr<checkpoint_transfer::LiveProof> checkpoint_live;
bool checkpoint_attached_current()const noexcept{
    if(!checkpoint_listener||!checkpoint_attachment||checkpoint_only||!host||!server||relay||
       !local_control_address||self!=1||!session||!sent_ready||!ground_open()||travel_frozen||dialogue_blocked)return false;
    const auto& a=*checkpoint_attachment;
    if(!a.owner.alive()||a.thread!=std::this_thread::get_id()||a.generation!=ground_generation||
       !checkpoint_same_profile(a.target,profile))return false;
    // The launcherless Shared Campaign host is an ordinary Session. Its
    // independent native writer/epoch owner supplies the exact attachment
    // scope; do not activate any legacy drop-in observer capability.
    if(!dropin)return !probe_host;
    // The old optional native probe path has a stricter already-published
    // stock snapshot. Never weaken it to the ordinary writer-only condition.
    return probe_host&&entity_base&&a.base==*entity_base&&a.campaign==entity_campaign;
}
bool checkpoint_server_active()const noexcept{return host&&server&&(checkpoint_only||checkpoint_attached_current());}
ENetHost* checkpoint_socket()const noexcept{return checkpoint_only?host:checkpoint_listener;}
bool checkpoint_source_current()const noexcept{
    if(!checkpoint_server_active()||!checkpoint_source||!checkpoint_source->native.alive()||!checkpoint_source->bytes)return false;
    return checkpoint_only||(checkpoint_source->base==checkpoint_attachment->base&&
        checkpoint_source->campaign==checkpoint_attachment->campaign&&checkpoint_same_profile(checkpoint_source->target,checkpoint_attachment->target));
}
void checkpoint_revoke()noexcept{
    if(checkpoint_sleep_active())(void)checkpoint_sleep_cancel(checkpoint_sleep->ticket);
    if(checkpoint_load_vote&&checkpoint_load_vote->ballot.blocked())(void)checkpoint_load_vote->ballot.cancel(checkpoint_load_vote->ballot.ticket());
    for(auto& row:checkpoint_peers)enet_peer_disconnect_now(row.first,0);
    checkpoint_peers.clear();checkpoint_source.reset();checkpoint_dialogue_host_events.clear();checkpoint_dialogue_event_sequence=0;
    checkpoint_scene_cycles={};checkpoint_scene_models.clear();
    checkpoint_scene_model_world=0;checkpoint_scene_model_at={};
}
void checkpoint_stop_attached()noexcept{
    if(!checkpoint_listener)return;
    checkpoint_revoke();enet_host_destroy(checkpoint_listener);checkpoint_listener=nullptr;
    checkpoint_attachment.reset();checkpoint_vpn_scope.reset();checkpoint_vpn_checked={};checkpoint_last_base.reset();checkpoint_approved.clear();checkpoint_pair_attempts.clear();checkpoint_session=checkpoint_serial=0;
}
void checkpoint_drop(ENetPeer* peer){
    checkpoint_peers.erase(peer);enet_peer_disconnect_now(peer,0);checkpoint_load_vote_refresh(Clock::now());checkpoint_sleep_refresh(Clock::now());
}
bool checkpoint_client_current(Clock::time_point now)const noexcept{
    namespace ct=checkpoint_transfer;
    if(server||!checkpoint_link||!checkpoint_link->mark().alive()||now<started||
       (now-started>=ct::hard_timeout&&!checkpoint_native_guest_continuation(now))||
       checkpoint_activity==Clock::time_point{}||now<checkpoint_activity||
       !checkpoint_native.current(now)||!checkpoint_load.current(now,true)||!checkpoint_context_hold.current(now,true)||!checkpoint_motion_guest_open(now)||!checkpoint_guest_actor_open(now)||!checkpoint_late_first_guest_open(now)||
       (checkpoint_native.phase!=CheckpointNativePhase::idle&&!checkpoint_native.owner.alive()))return false;
    if(checkpoint_phase==ct::Phase::complete){
        // A held loading reservation is NOT a fresh Completed. It only
        // keeps this dedicated transport around for the exact post-load proof.
        if(checkpoint_load.held())return checkpoint_load.reservation&&checkpoint_load.reservation->mark().alive();
        if(checkpoint_context_hold.held())return checkpoint_context_hold.reservation&&checkpoint_context_hold.reservation->mark().alive();
        return checkpoint_live&&checkpoint_live->live();
    }
    const auto age=now-checkpoint_activity;
    // The title may need a bounded asynchronous target-level scan or local
    // invitation import before it explicitly authorizes authentication.
    return checkpoint_phase==ct::Phase::selected?age<ct::selected_timeout:age<ct::idle_timeout;
}
static remote_member_auth::Scope checkpoint_scope(const checkpoint_transfer::Selection& selected){
    return {selected.offer,checkpoint_transfer::auth_content(selected)};
}
static bool checkpoint_binding(const personal::Binding& b,const bootstrap::Offer& o){
    return b.manifest()==o.target.manifest&&b.campaign()==o.campaign&&b.player()!=b.campaign()&&b.player()!=personal::Guid{};
}
const remote_member_auth::Grant* checkpoint_host_grant(const CheckpointPeer& row)const{
    return row.auth&&row.selected&&checkpoint_source_current()?
        row.auth->grant(checkpoint_scope(*row.selected),row.link.mark()):nullptr;
}
const remote_member_auth::Grant* checkpoint_guest_grant()const{
    return checkpoint_guest_auth&&checkpoint_selected&&checkpoint_link?
        checkpoint_guest_auth->grant(checkpoint_scope(*checkpoint_selected),checkpoint_link->mark()):nullptr;
}
bool checkpoint_motion_guest_open(Clock::time_point now)const noexcept{
    return !checkpoint_motion_guest||(checkpoint_motion_guest->current(now)&&checkpoint_link&&
        checkpoint_motion_guest->owner.socket.same(checkpoint_link->mark())&&
        checkpoint_motion_guest->owner.scene.same(checkpoint_native.owner)&&
        checkpoint_native.phase==CheckpointNativePhase::active);
}
// The generic 20-minute limit bounds checkpoint readers and pending native
// setup, not an already admitted real long-running campaign. Only the exact
// independently installed, currently acknowledged native movement role on the
// original authenticated immutable checkpoint link qualifies. This is purely
// a time-budget exception: receipt, local resource marks, OR/actor freshness,
// credential, source and socket fences continue to run on every poll.
bool checkpoint_native_guest_continuation(Clock::time_point now)const noexcept{
    namespace ct=checkpoint_transfer;namespace rm=remote_native_motion;namespace nr=native_guest_role;
    try{
        const auto& native=checkpoint_native;const auto& actor=checkpoint_guest_actor;
        if(!checkpoint_only||server||!remote||remote->host!=host||remote->state!=ENET_PEER_STATE_CONNECTED||
           checkpoint_phase!=ct::Phase::complete||native.phase!=CheckpointNativePhase::active||!native.current(now)||
           !checkpoint_selected||!checkpoint_guest_link||!checkpoint_guest_link->confirmed||!checkpoint_link||
           !checkpoint_live||!checkpoint_live->live()||!checkpoint_motion_guest||!checkpoint_motion_guest_open(now)||
           !checkpoint_guest_actor_open(now)||!actor.local||!actor.ack_role||!actor.ack_body)return false;
        const auto* grant=checkpoint_guest_grant();const auto& control=*checkpoint_motion_guest;
        if(!grant||!control.owner.same(*actor.local)||!bootstrap::same(control.admitted,checkpoint_guest_link->offer)||
           !rm::matched_offer(checkpoint_selected->offer,control.admitted)||!control.acknowledged||!control.feedback||
           now<control.ack_at||now-control.ack_at>=rm::source_ttl)return false;
        const auto& ack=*control.acknowledged;const auto& live=*control.feedback;
        return rm::valid(ack)&&rm::valid(live)&&nr::follows(actor.ack_role->scope,ack.grant.scope)&&
            nr::follows(ack.grant.scope,live.grant.scope)&&ack.grant.scope.identity.member==grant->binding().player()&&
            ack.grant.solved.role==actor.ack_role->solved.role&&ack.grant.solved.role==live.grant.solved.role&&
            ack.grant.sequence<=live.grant.sequence&&ack.grant.solved.step<=live.grant.solved.step;
    }catch(...){return false;}
}
bool checkpoint_pending_link_open(const CheckpointPeer& row,Clock::time_point now)const noexcept{
    if(!row.pending_link)return true;
    const auto& pending=*row.pending_link;
    if(!checkpoint_attached_current()||!checkpoint_source_current()||!pending.writer.same(checkpoint_source->native)||
       !row.selected||!row.native.current(now)||row.native.phase==CheckpointNativePhase::idle||
       !remote_native_motion::matched_offer(row.selected->offer,pending.offer)||now<pending.prepared)return false;
    if(!pending.armed)return now-pending.prepared<std::chrono::milliseconds(bootstrap::pending_ms);
    const auto& lease=*pending.armed;
    return lease.alive()&&lease.control_lifetime().same(row.link.mark())&&lease.world()==ground_generation&&
        bootstrap::same(lease.offer(),pending.offer);
}
bool checkpoint_guest_actor_open(Clock::time_point now)const noexcept{
    const auto& guest=checkpoint_guest_actor;
    if(checkpoint_context_hold.held())return checkpoint_context_hold.current(now,true)&&!guest.local&&!guest.requested&&
        checkpoint_native.phase==CheckpointNativePhase::requested&&checkpoint_context_hold.scene.same(checkpoint_native.owner);
    const auto fresh=[&](Clock::time_point at){return now>=at&&now-at<remote_native_motion::source_ttl;};
    if(guest.context&&(!fresh(guest.context->at)||!checkpoint_native.owner.alive()))return false;
    if(guest.local&&(!guest.local->alive()||!checkpoint_link||!guest.local->socket.same(checkpoint_link->mark())||
        !guest.local->scene.same(checkpoint_native.owner)))return false;
    // The local actual OR installation is a separate, newer receipt.
    // Do not demand redundant pre-admission OT role/body traffic forever,
    // but do not switch on a subscription or a merely received feedback.
    if(checkpoint_motion_guest&&checkpoint_motion_guest->acknowledged){
        namespace rm=remote_native_motion;namespace rw=checkpoint_native_role_wire;
        const auto& c=*checkpoint_motion_guest;const auto& ack=*c.acknowledged;
        if(!checkpoint_motion_guest_open(now)||!checkpoint_native.current(now)||!checkpoint_live||!checkpoint_live->live()||
           !checkpoint_selected||!checkpoint_guest_link||!checkpoint_guest_link->confirmed||!guest.local||!guest.context||
           !c.owner.same(*guest.local)||!guest.ack_role||!guest.ack_body||!c.feedback||
           !bootstrap::same(c.admitted,checkpoint_guest_link->offer)||!rm::matched_offer(checkpoint_selected->offer,c.admitted)||
           !rm::installed_role_fresh({*guest.ack_role,*guest.ack_body},ack,*c.feedback,now,c.ack_at,c.received))return false;
        // Exact fresh paired native descriptor/clock for the already
        // installed body's ordinal. Merely receiving OR cannot bootstrap
        // or substitute a different actor, member, or body.
        for(const auto& context:guest.contexts)if(context&&fresh(context->at)){
            const auto scope=rw::scope(context->frame);
            if(scope&&native_guest_motion::exact_scope(*scope,ack.grant.scope)&&
               native_solved_body::matches(rw::actor(context->frame),rw::game(context->frame),ack.body))return true;
        }
        return false;
    }
    if(guest.role&&(!fresh(guest.role->at)||!guest.role_body||!fresh(guest.role_body->at)))return false;
    return true;
}
bool checkpoint_actor_row_open(const CheckpointPeer& row,Clock::time_point now)const noexcept{
    if(!row.pending_link)return true;
    const auto& actor=row.pending_link->actor;
    if(actor.retired)return false;
    const auto fresh=[&](Clock::time_point at){return now>=at&&now-at<remote_native_motion::source_ttl;};
    if(actor.source&&(!actor.source->alive()||!fresh(actor.verified_at)))return false;
    if(actor.solved_source&&(!actor.solved_source->alive()||!fresh(actor.solved_at)))return false;
    if(actor.role_source&&(!actor.role_source->alive()||!fresh(actor.role_at)||!fresh(actor.step_at)))return false;
    return true;
}
CheckpointPeer* checkpoint_remote_peer(const observer_control::Lease& lease){
    for(auto& row:checkpoint_peers)if(row.second.pending_link&&row.second.pending_link->armed&&
        row.second.pending_link->armed->same_lifetime(lease))return &row.second;
    return nullptr;
}
const CheckpointPeer* checkpoint_remote_peer(const observer_control::Lease& lease)const{
    for(const auto& row:checkpoint_peers)if(row.second.pending_link&&row.second.pending_link->armed&&
        row.second.pending_link->armed->same_lifetime(lease))return &row.second;
    return nullptr;
}
ENetPeer* checkpoint_remote_socket(const observer_control::Lease& lease)const{
    for(const auto& row:checkpoint_peers)if(row.second.pending_link&&row.second.pending_link->armed&&
        row.second.pending_link->armed->same_lifetime(lease))return row.first;
    return nullptr;
}
bool checkpoint_actor_eligible(const CheckpointPeer& row,const observer_control::Lease& lease,const personal::Binding* expected,
        Clock::time_point now)const{
    if(!row.pending_link||!row.pending_link->armed||!row.pending_link->armed->same_lifetime(lease)||
       !row.pending_link->confirmed||!lease.alive()||!checkpoint_pending_link_open(row,now)||!checkpoint_actor_row_open(row,now))return false;
    const auto* grant=checkpoint_host_grant(row);if(!grant||!observer_action::matches(grant->binding(),lease.offer())||
       (expected&&!observer_action::same(*expected,grant->binding())))return false;
    const auto& actor=row.pending_link->actor;
    // Before the first real native Evidence, require a fresh actual
    // acknowledged stationary Book seed. Once bound, never re-open it.
    if(!actor.source){
        const auto& pending=*row.pending_link;
        return row.native.phase==CheckpointNativePhase::requested&&pending.acknowledged&&now>=pending.ack_at&&
            now-pending.ack_at<remote_native_motion::pending_ack_ttl&&now>=pending.acknowledged->at&&
            now-pending.acknowledged->at<remote_native_motion::pending_ack_ttl;
    }
    return true;
}
std::optional<native_guest_role::Scope> checkpoint_actor_scope(const CheckpointPeer& row,Clock::time_point now)const{
    if(!row.pending_link||!row.pending_link->actor.context||!checkpoint_actor_row_open(row,now))return {};
    const auto& context=*row.pending_link->actor.context;
    return now>=context.at&&now-context.at<remote_native_motion::source_ttl?checkpoint_native_role_wire::scope(context.frame):std::nullopt;
}
bool checkpoint_late_first_host_open(const CheckpointPeer& row,Clock::time_point now)const{
    namespace ct=checkpoint_transfer;namespace nm=native_guest_motion;namespace nr=native_guest_role;
    if(!row.late_first)return true;
    const auto& state=*row.late_first;
    if(!state.trial.alive()||now>=state.deadline||state.deadline-now>ct::native_late_first_timeout||
       row.native.phase!=CheckpointNativePhase::requested||row.native.request_serial!=state.notice.request||!row.selected||
       state.notice.minimum_generation<=row.selected->offer.base.generation||!row.pending_link||!row.pending_link->armed||
       !checkpoint_actor_eligible(row,*row.pending_link->armed,nullptr,now))return false;
    const auto& actor=row.pending_link->actor;const auto current=checkpoint_actor_scope(row,now);
    return actor.source&&actor.actual&&actor.clock&&actor.requested&&!actor.solved_source&&!actor.role_source&&
        nm::exact_scope(*actor.requested,state.notice.scope)&&current&&nr::follows(state.notice.scope,*current);
}
bool checkpoint_late_first_guest_matches(const checkpoint_native_role_wire::LateFirst& notice,Clock::time_point now)const{
    namespace nm=native_guest_motion;namespace nr=native_guest_role;namespace rw=checkpoint_native_role_wire;
    const auto& actor=checkpoint_guest_actor;
    if(checkpoint_native.phase!=CheckpointNativePhase::requested||checkpoint_native.request_serial!=notice.request||
       !checkpoint_selected||!checkpoint_guest_link||!checkpoint_guest_link->confirmed||!checkpoint_link||
       notice.minimum_generation<=checkpoint_selected->offer.base.generation||!actor.local||!actor.local->alive()||
       !actor.local->scene.same(checkpoint_native.owner)||!actor.local->socket.same(checkpoint_link->mark())||
       !actor.requested||!nm::exact_scope(*actor.requested,notice.scope)||!actor.context||actor.solved||actor.role||
       !checkpoint_guest_actor_open(now))return false;
    const auto current=rw::scope(actor.context->frame);return current&&nr::follows(notice.scope,*current);
}
bool checkpoint_late_first_guest_open(Clock::time_point now)const noexcept{
    try{if(!checkpoint_late_first_guest)return true;const auto& state=*checkpoint_late_first_guest;
        return now<state.deadline&&state.deadline-now<=checkpoint_transfer::native_late_first_timeout&&checkpoint_late_first_guest_matches(state.notice,now);
    }catch(...){return false;}
}
const CheckpointTimedActorContext* checkpoint_guest_context(const native_guest_role::Scope& expected,Clock::time_point now)const{
    namespace nm=native_guest_motion;
    if(checkpoint_context_hold.held()||!checkpoint_guest_actor_open(now))return nullptr;
    for(const auto& candidate:checkpoint_guest_actor.contexts)if(candidate&&now>=candidate->at&&now-candidate->at<remote_native_motion::source_ttl){
        const auto scope=checkpoint_native_role_wire::scope(candidate->frame);
        if(scope&&nm::exact_scope(*scope,expected))return &*candidate;
    }
    return nullptr;
}
bool checkpoint_motion_host_open(const CheckpointPeer& row,Clock::time_point now)const noexcept{
    if(!row.control.lane)return true;
    const auto& lane=*row.control.lane;
    return checkpoint_attached_current()&&checkpoint_source_current()&&row.native.phase==CheckpointNativePhase::active&&
        row.native.current(now)&&lane.current(now)&&row.link.mark().same(lane.lease.control_lifetime())&&
        lane.role.role_lifetime_matches(row.native.owner)&&lane.body.role_lifetime_matches(row.native.owner)&&
        lane.lease.world()==ground_generation&&row.selected&&remote_native_motion::matched_offer(row.selected->offer,lane.lease.offer());
}
#include "checkpoint_native_inventory_impl.inc"
#include "checkpoint_native_bag_impl.inc"
#include "checkpoint_native_dialogue_impl.inc"
#include "checkpoint_native_journal_impl.inc"
#include "checkpoint_native_markers_impl.inc"
#include "checkpoint_dialogue_watch_impl.inc"
#include "checkpoint_native_load_vote_impl.inc"
#include "checkpoint_native_gift_impl.inc"
#include "checkpoint_native_sleep_impl.inc"
bool checkpoint_native_host_continuation(const ENetPeer* peer,const CheckpointPeer& row,Clock::time_point now)const noexcept{
    namespace ct=checkpoint_transfer;namespace rm=remote_native_motion;namespace nr=native_guest_role;
    try{
        if(!peer||peer->host!=checkpoint_listener||peer->state!=ENET_PEER_STATE_CONNECTED||
           row.phase!=ct::Phase::complete||!row.confirmed||row.native.phase!=CheckpointNativePhase::active||
           !row.pending_link||!row.pending_link->armed||!row.control.lane||!row.control.subscribed||
           !checkpoint_motion_host_open(row,now)||!checkpoint_pending_link_open(row,now)||!checkpoint_actor_row_open(row,now))return false;
        const auto& lane=*row.control.lane;const auto& lease=*row.pending_link->armed;const auto& actor=row.pending_link->actor;
        if(!lane.lease.same_lifetime(lease)||!(*row.control.subscribed==lease.offer().token)||
           !checkpoint_actor_eligible(row,lease,&lane.member,now)||!actor.role_source||!actor.solved_source||!actor.role_sample||
           !actor.role_source->same(lane.role)||!actor.solved_source->same(lane.body)||!lane.acknowledged)return false;
        const auto current=checkpoint_actor_scope(row,now);const auto& ack=lane.acknowledged->frame;
        // The 20-minute reader deadline must not introduce a new abrupt
        // 750ms disconnect rule for an already active native participant.
        // Retain ONLY its last real host-confirmed exact OR within the
        // existing short signed native proof window; current local native
        // role/body/source/marks above are mandatory. The ordinary input,
        // inventory/dialogue/vote/display predicates below still demand
        // fresh 750ms receipts. This check never changes either clock.
        const auto& confirmed=lane.confirmed_acks[ack.sequence%lane.confirmed_acks.size()];
        return confirmed&&rm::retain_confirmed_transport(*confirmed,ack,lane.acknowledged->at,lane.ack_at,now)&&
            current&&nr::valid(ack)&&nr::follows(ack.scope,*current)&&nr::follows(ack.scope,lane.scope)&&
            ack.solved.role==lane.solved.role&&ack.solved.role==actor.role_sample->role&&ack.solved.step<=lane.solved.step&&
            ack.solved.step<=actor.role_sample->step;
    }catch(...){return false;}
}
bool checkpoint_motion_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_native_motion::Frame frame){
    namespace rm=remote_native_motion;namespace ra=remote_member_auth;
    if(!peer)return false;
    const auto payload=rm::wire::payload(frame);if(payload.empty())return false;
    const auto channel=rm::channel(frame.op);
    const bool wish=frame.op==rm::Op::wish;
    static_assert(sizeof(ENetProtocolHeader)+sizeof(ENetProtocolSendFragment)+sizeof(enet_uint32)<=64,
        "OR MTU reserve must include the worst ENet header and checksum");
    static_assert(rm::wire::limit+64<=ENET_PROTOCOL_MINIMUM_MTU,"validated OR wishes fit even the minimum MTU");
    if(channel>=peer->channelCount)return false;
    if(wish?(peer->mtu<=64||payload.size()+32>peer->mtu-64u||
       enet_list_size(&peer->outgoingCommands)>=24):!bulk_room(peer,payload.size()+32,ReliableUse::native_proof))return false;
    const auto tag=grant.sign(rm::host_to_guest(frame.op)?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        frame.serial,payload.data(),payload.size());
    if(!tag)return false;frame.tag=*tag;
    const auto bytes=rm::wire::encode(frame);if(bytes.empty())return false;
    if(!wish)return send_bytes(peer,bytes,channel);
    // OR wishes are disposable even after ENet's unreliable sequence
    // counter reaches 0xffff. Unsequenced avoids the automatic reliable
    // promotion; a strict MTU cap also excludes reliable fragmentation.
    // The host's signed outer serial and exact admitted input proof still
    // determine freshness/order, never the outer ENet arrival order.
    auto* packet=enet_packet_create(bytes.data(),bytes.size(),ENET_PACKET_FLAG_UNSEQUENCED);
    if(!packet)return false;
    if(enet_peer_send(peer,static_cast<enet_uint8>(channel),packet)!=0){enet_packet_destroy(packet);return false;}
    return true;
}
bool checkpoint_motion_publish_verified(ENetPeer* peer,CheckpointPeer& row,const observer_control::Lease& lease,
        const personal::Binding& member,const native_guest_role::HostSource& role,const native_solved_body::HostSource& body,
        const native_guest_role::Solved& actual,const native_solved_body::Sample& observed,Clock::time_point now){
    namespace rm=remote_native_motion;namespace nr=native_guest_role;namespace ns=native_solved_body;
    if(!peer||peer->host!=checkpoint_listener||peer->state!=ENET_PEER_STATE_CONNECTED||!row.selected||
       row.native.phase!=CheckpointNativePhase::active||!row.native.current(now)||
       !checkpoint_actor_eligible(row,lease,&member,now)||!row.pending_link||
       !role.role_lifetime_matches(row.native.owner)||!body.role_lifetime_matches(row.native.owner)||
       !body.native(role.native_source())||!row.control.subscribed||!(*row.control.subscribed==lease.offer().token))return false;
    auto& transport=row.control;const auto& pre=row.pending_link->actor;
    if(!pre.source||!pre.requested||!pre.role_source||!pre.role_source->same(role)||!pre.solved_source||!pre.solved_source->same(body)||
       !pre.role_sample||!(*pre.role_sample==actual)||!pre.solved_sent||!pre.role_sent||!pre.acknowledged||
       now<pre.solved_sent->at||now-pre.solved_sent->at>=rm::source_ttl||
       !(actual==pre.solved_sent->frame.solved)||!pre.solved_sent->frame.sample||!nr::follows(*pre.requested,pre.solved_sent->frame.scope))return false;
    // The actual previously published native solver readback is anchored to
    // this exact actor+game context. Never use the original join's scope
    // with an unrelated newer physical sample.
    const auto actual_scope=pre.solved_sent->frame.scope;
    auto sample=observed;if(!sample.path_distance)sample.psy_health_bits.reset();
    if(!(sample==*pre.solved_sent->frame.sample))return false;
    for(const auto& local:probes)if(local.second.control){
        const auto& c=*local.second.control;const auto& r=c.native_guest.role;
        if(c.lease.control_lifetime().same(lease.control_lifetime())||c.lease.body_lifetime().same(lease.body_lifetime())||
           (r.source&&r.source->alive()&&(r.source->overlaps_native_role(role)||(r.solved&&r.solved->role==actual.role))))return false;
    }
    for(const auto& other:checkpoint_peers)if(other.first!=peer&&other.second.control.lane){
        const auto& lane=*other.second.control.lane;
        if(lane.lease.alive()&&(lane.role.overlaps_native_role(role)||lane.solved.role==actual.role||
           lane.lease.body_lifetime().same(lease.body_lifetime())||observer_action::same(lane.member,member)))return false;
    }
    if(!transport.lane){
        transport.lane.emplace(CheckpointMotionHostLane{lease,member,role,body,actual_scope,actual,sample,now,now});
        auto& lane=*transport.lane;
        lane.feedback_sequence=(std::max)({pre.role_sent->frame.sequence,pre.solved_sent->frame.sequence,pre.acknowledged->frame.sequence});
        lane.continuity_step=pre.role_sent->frame.solved.step;lane.continuity_scope=pre.role_sent->frame.scope;
    }else{
        auto& lane=*transport.lane;
        if(!lane.lease.same_lifetime(lease)||!lane.role.same(role)||!lane.body.same(body)||!nr::follows(lane.scope,actual_scope)||
           actual.role!=lane.solved.role||actual.step<lane.solved.step||
           (actual.step==lane.solved.step&&!(lane.sample==sample))||
           (actual.step>lane.solved.step&&(sample.body_step<lane.sample.body_step||sample.elapsed_seconds<=lane.sample.elapsed_seconds||
             !ns::follows_path(lane.sample,sample)))){
            lane.retired=true;lane.motion.retire();return false;
        }
        if(actual.step>lane.solved.step)lane.step_at=now;
        lane.scope=actual_scope;lane.solved=actual;lane.sample=sample;lane.verified_at=now;
    }
    auto& lane=*transport.lane;
    if(!checkpoint_motion_host_open(row,now))return false;
    if(native_party_sleep_active()){lane.motion.suspend_through(lane.feedback_sequence);return true;}
    if(lane.sent_at!=Clock::time_point{}&&now-lane.sent_at<rm::active_feedback_period)return true;
    if(lane.sent_at!=Clock::time_point{}){
        const auto& last=lane.issued[lane.feedback_sequence%lane.issued.size()];
        if(!last||last->frame.solved.step>=lane.solved.step)return true;
    }else if(!lane.continuity_scope||lane.solved.step<=lane.continuity_step||
        lane.scope.actor_sequence<=lane.continuity_scope->actor_sequence||!nr::follows(*lane.continuity_scope,lane.scope))return true;
    if(lane.feedback_sequence==UINT32_MAX||transport.sent_reliable==UINT64_MAX)return false;
    const nr::Frame grant_frame{nr::Op::grant,lane.scope,lane.feedback_sequence+1,lane.solved};
    ns::Frame solved_frame{ns::Op::snapshot,lane.scope,grant_frame.sequence,lane.solved,lane.sample};
    solved_frame.psyche_protocol=solved_frame.sample->path_distance.has_value();
    if(!solved_frame.psyche_protocol)solved_frame.sample->psy_health_bits.reset();
    const auto* grant=checkpoint_host_grant(row);if(!grant)return false;
    rm::Frame packet{rm::Op::feedback,row.selected->offer.token,lane.scope.token,row.native.request_serial,transport.sent_reliable+1};
    packet.feedback=rm::Feedback{grant_frame,solved_frame};
    if(!checkpoint_motion_send(peer,*grant,std::move(packet)))return false;
    ++transport.sent_reliable;lane.feedback_sequence=grant_frame.sequence;lane.sent_at=now;
    if(!lane.first_issued_sequence)lane.first_issued_sequence=grant_frame.sequence;
    lane.issued[grant_frame.sequence%lane.issued.size()]=CheckpointMotionHostLane::Issued{grant_frame,now};
    return true;
}
bool checkpoint_motion_verify(const remote_member_auth::Grant& grant,const remote_native_motion::Frame& frame,bool host_side)const{
    namespace rm=remote_native_motion;namespace ra=remote_member_auth;
    if(rm::host_to_guest(frame.op)==host_side)return false;
    const auto payload=rm::wire::payload(frame);
    return !payload.empty()&&grant.verify(host_side?ra::Direction::guest_to_host:ra::Direction::host_to_guest,
        frame.serial,payload.data(),payload.size(),frame.tag);
}
bool checkpoint_motion_host_frame(CheckpointPeer& row,const remote_native_motion::Frame& frame,Clock::time_point now){
    namespace rm=remote_native_motion;namespace nr=native_guest_role;namespace nm=native_guest_motion;
    if(!checkpoint_attached_current()||!checkpoint_motion_host_open(row,now)||!row.selected||
       row.phase!=checkpoint_transfer::Phase::complete||row.native.phase!=CheckpointNativePhase::active||
       !row.native.current(now)||!(frame.checkpoint==row.selected->offer.token)||frame.request!=row.native.request_serial)return false;
    const auto* grant=checkpoint_host_grant(row);if(!grant||!checkpoint_motion_verify(*grant,frame,true))return false;
    auto& transport=row.control;
    if(frame.op==rm::Op::wish){
        // Channel two is disposable. Only monotonically new actual signed
        // wishes can reach the already admitted role's ordinary Buffer.
        if(frame.serial<=transport.received_wish)return true;
        transport.received_wish=frame.serial;
        if(!transport.lane||!transport.subscribed||!(frame.native==*transport.subscribed))return false;
        auto& lane=*transport.lane;const auto& input=*frame.wish;
        if(!observer_action::same(lane.member,grant->binding())||!nr::follows(input.scope,lane.scope)||
           input.solved.role!=lane.solved.role)return false;
        if(native_party_sleep_active()||checkpoint_load_vote_blocks(row)||checkpoint_sleep_blocks(row)){lane.motion.suspend_through(lane.feedback_sequence);return true;}
        const auto received=nm::millis(now);
        if(lane.acknowledged&&rm::ack_fresh(now,lane.acknowledged->at,lane.ack_at)&&
           rm::confirmed_wish(lane.confirmed_acks,input,now)){
            // Channel 0 may already have confirmed a newer same-role body.
            // Preserve a still-current exact preceding ACK across channels,
            // without renewing its original issue or host receipt time.
            (void)lane.motion.push(input,received);return true;
        }
        const auto floor=lane.acknowledged?lane.acknowledged->frame.sequence:0;
        if(input.ack_sequence<=floor)return true;
        for(const auto& issued:lane.issued)if(issued&&now>=issued->at&&now-issued->at<rm::source_ttl&&
            nm::exact_ack(input,issued->frame)){
            (void)lane.motion.stage_before_ack(input,issued->frame,floor,received);break;
        }
        return true;
    }
    if(transport.received_reliable==UINT64_MAX||frame.serial!=transport.received_reliable+1)return false;
    if(frame.op==rm::Op::subscribe){
        // This is a read-only exact token intent. Never constructs a
        // Lease, native body or permission; only actual local proof may bind.
        if(transport.subscribed||transport.lane)return false;
        transport.subscribed=frame.native;
    }else if(frame.op==rm::Op::ack){
        if(!transport.lane||!transport.subscribed||!(frame.native==*transport.subscribed))return false;
        auto& lane=*transport.lane;const auto& ack=*frame.ack;
        if(!observer_action::same(lane.member,grant->binding()))return false;
        const auto confirmed=lane.acknowledged?lane.acknowledged->frame.sequence:0;
        const auto decision=rm::classify_ack(ack,lane.scope,lane.solved,lane.first_issued_sequence,lane.feedback_sequence,confirmed,lane.issued,now);
        if(decision.kind==rm::AckDisposition::invalid)return false;
        if(decision.kind==rm::AckDisposition::fresh){
            const auto& issued=lane.issued[decision.slot];lane.acknowledged=*issued;lane.ack_at=now;
            lane.confirmed_acks[ack.sequence%lane.confirmed_acks.size()]=rm::ConfirmedAck{ack,issued->at,now};
            (void)lane.motion.confirm_ack(ack,nm::millis(now));
        }
        // Stale genuine same-role ACK: consume this ordered reliable serial
        // only. A later exact fresh issue can recover without a disconnect;
        // the old sample never refreshes proof or releases staged input.
    }else return false;
    transport.received_reliable=frame.serial;return true;
}
bool checkpoint_motion_guest_frame(const remote_native_motion::Frame& frame,Clock::time_point now){
    namespace rm=remote_native_motion;namespace nr=native_guest_role;
    if(!checkpoint_motion_guest||!checkpoint_motion_guest_open(now)||!checkpoint_selected||
       checkpoint_native.phase!=CheckpointNativePhase::active||!checkpoint_native.current(now)||
       frame.op!=rm::Op::feedback||frame.request!=checkpoint_native.request_serial||
       !(frame.checkpoint==checkpoint_selected->offer.token))return false;
    const auto* grant=checkpoint_guest_grant();if(!grant||!checkpoint_motion_verify(*grant,frame,false))return false;
    auto& local=*checkpoint_motion_guest;
    if(!(frame.native==local.admitted.token)||local.received_reliable==UINT64_MAX||frame.serial!=local.received_reliable+1)return false;
    const auto& incoming=*frame.feedback;
    if(incoming.grant.scope.identity.member!=grant->binding().player()||!nr::follows(local.local_scope,incoming.grant.scope)||
       (!local.feedback&&(incoming.grant.sequence<=local.continuity_sequence||incoming.grant.solved.role!=local.continuity_role||
          incoming.grant.solved.step<=local.continuity_step||incoming.grant.scope.actor_sequence<=local.local_scope.actor_sequence))||
       (local.feedback&&(!nr::follows(local.feedback->grant.scope,incoming.grant.scope)||
           incoming.grant.sequence<=local.feedback->grant.sequence||incoming.grant.solved.role!=local.feedback->grant.solved.role))||
       !local.mirror.apply(incoming.grant.scope,incoming.body))return false;
    local.feedback=incoming;local.received=now;local.received_reliable=frame.serial;return true;
}
bool service_checkpoint_motion(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace rm=remote_native_motion;
    const auto frame=rm::wire::decode(d,n);
    if(!frame||event.channelID!=rm::channel(frame->op))return false;
    if(server){
        const auto found=checkpoint_peers.find(event.peer);
        return found!=checkpoint_peers.end()&&checkpoint_motion_host_frame(found->second,*frame,Clock::now());
    }
    return event.peer==remote&&checkpoint_motion_guest_frame(*frame,Clock::now());
}
bool checkpoint_peer_address(const ENetPeer* peer)const{
    if(!peer)return false;
    if(checkpoint_vpn_scope)return checkpoint_vpn::current(*checkpoint_vpn_scope)&&checkpoint_vpn::peer_allowed(*checkpoint_vpn_scope,peer->address.host);
    char address[16]{};
    return enet_address_get_host_ip(&peer->address,address,sizeof address)==0&&checkpoint_local_ipv4(address);
}
std::optional<checkpoint_vpn::PairingRoute> checkpoint_pair_route(const ENetPeer* peer)const noexcept{
    if(!peer||peer->host!=checkpoint_socket()||peer->state!=ENET_PEER_STATE_CONNECTED)return {};
    if(checkpoint_vpn_scope){
        const auto& b=*checkpoint_vpn_scope;
        if(!checkpoint_vpn::current(b)||!checkpoint_vpn::peer_allowed(b,peer->address.host))return {};
        return checkpoint_vpn::PairingRoute{b.local,ENET_NET_TO_HOST_32(peer->address.host),b.index,8,b.luid};
    }
    return checkpoint_vpn::pairing_route(peer->host->address.host,peer->address.host);
}
bool checkpoint_same_pair_route(const ENetPeer* peer,const std::optional<checkpoint_vpn::PairingRoute>& before)const noexcept{
    const auto actual=checkpoint_pair_route(peer);return actual&&before&&actual->same(*before);
}
bool checkpoint_allow_pair_attempt(const ENetPeer* peer,Clock::time_point now){
    if(!peer)return false;
    while(!checkpoint_pair_attempts.empty()&&now>=checkpoint_pair_attempts.front().second&&
          now-checkpoint_pair_attempts.front().second>=std::chrono::seconds(10))checkpoint_pair_attempts.pop_front();
    if(checkpoint_pair_attempts.size()>=6)return false;
    unsigned count=0;for(const auto& row:checkpoint_pair_attempts)if(row.first==peer->address.host)++count;
    if(count>=3)return false;
    checkpoint_pair_attempts.emplace_back(peer->address.host,now);return true;
}
// Enqueue the very same canonical bytes that were signed. Nothing advances
// if admission, signing, or ENet enqueue fails.
bool checkpoint_send_ready(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,
        Bytes body,bool& sent){
    namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;
    if(body.empty())return false;
    const auto tag=grant.sign(ra::Direction::host_to_guest,row.serial+1,body.data(),body.size());
    if(!tag||!ct::wire::append_tag(body,*tag)||!send_bytes(peer,body))return false;
    ++row.serial;row.activity=Clock::now();sent=true;return true;
}
bool checkpoint_signed_send(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,
        checkpoint_transfer::Op op,const Bytes& bytes,bool& sent){
    namespace ct=checkpoint_transfer;sent=false;
    if(!row.selected||row.serial==UINT64_MAX)return false;
    ct::Data frame{op,row.selected->offer.token,row.serial+1,row.offset,bytes};
    auto body=ct::wire::payload(frame);if(body.empty())return false;
    // Only the exact small OT receipt/heartbeat messages can use the proof
    // reserve. A bulk immutable or native observation image cannot spend it.
    const bool receipt=op==ct::Op::pulse||op==ct::Op::native_approved||op==ct::Op::native_confirmed||
        op==ct::Op::load_granted||op==ct::Op::load_rechecked||op==ct::Op::native_context_reserved||
        op==ct::Op::native_context_rechecked||op==ct::Op::native_link_confirmed;
    if(!bulk_room(peer,body.size()+32,receipt?ReliableUse::native_proof:ReliableUse::mixed_gameplay))return true;
    return checkpoint_send_ready(peer,row,grant,std::move(body),sent);
}
bool checkpoint_signed_chunk(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,
        const Bytes& image,std::size_t size,bool& sent){
    namespace ct=checkpoint_transfer;sent=false;
    if(row.phase!=ct::Phase::receiving||!row.selected||row.serial==UINT64_MAX||!ct::valid_chunk_size(row.offset,size)||
       row.offset>=image.size()||size>image.size()-row.offset)return false;
    // A throttled peer retries on future polls, without repeatedly copying a
    // chunk that cannot yet fit in the reserved, MTU-aware reliable span.
    if(!bulk_room(peer,ct::wire::signed_header+size+32,ReliableUse::isolated_checkpoint_image))return true;
    auto body=ct::wire::chunk_payload(row.selected->offer.token,row.serial+1,row.offset,
        image.data()+static_cast<std::size_t>(row.offset),size);
    return checkpoint_send_ready(peer,row,grant,std::move(body),sent);
}
bool checkpoint_signed_receive(const checkpoint_transfer::Data& frame,const remote_member_auth::Grant& grant,
        remote_member_auth::Direction direction)const{
    const auto body=checkpoint_transfer::wire::payload(frame);
    return !body.empty()&&grant.verify(direction,frame.serial,body.data(),body.size(),frame.tag);
}
bool checkpoint_select(ENetPeer* peer,CheckpointPeer& row,const checkpoint_transfer::ClientHello& hello){
    namespace ct=checkpoint_transfer;
    if(row.selected||!checkpoint_source_current()||!ct::world_matches(hello.world,checkpoint_source->target)||
       checkpoint_serial>=UINT64_MAX-1)return false;
    const auto& src=*checkpoint_source;const auto ordinal=++checkpoint_serial;
    bootstrap::Offer offer{{checkpoint_session,src.base.epoch,ordinal+1,ordinal},src.target,src.base,
        0,0,src.base.receipt,src.campaign,bootstrap::Basis::checkpoint_bound};
    ct::Selection selection{offer,src.digest,src.content};
    if(!ct::valid(selection)||!send_bytes(peer,ct::wire::selection(selection)))return false;
    row.selected=std::move(selection);row.phase=ct::Phase::selected;row.activity=Clock::now();return true;
}
bool checkpoint_host_frame(ENetPeer* peer,CheckpointPeer& row,const std::uint8_t* d,std::size_t n){
    namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;const auto now=ct::now_ms();
    if(!checkpoint_source_current()||!row.native.current(Clock::now())||!row.load.current(Clock::now(),false)||!row.context_hold.current(Clock::now(),false)||
       !checkpoint_pending_link_open(row,Clock::now())||!checkpoint_actor_row_open(row,Clock::now()))return false;
    if(auto hello=ct::wire::hello(d,n))return checkpoint_select(peer,row,*hello);
    if(!row.selected)return false;
    if(ra::pairing::wire::prefix(d,n)){
        // Exactly one bounded attempt on this selected private socket.
        // Peer messages neither select a stable member nor open any grant.
        const auto packet=ra::pairing::wire::decode(d,n);const auto route=checkpoint_pair_route(peer);
        if(!packet||!(packet->token==row.selected->offer.token)||row.phase!=ct::Phase::selected||
           row.auth||row.pairing_member||!route||!checkpoint_attached_current())return false;
        if(packet->op==ra::pairing::Op::request&&!row.pairing&&!row.pairing_id){
            if(!checkpoint_allow_pair_attempt(peer,Clock::now()))return false;
            const auto challenge=ra::fresh_challenge();if(!challenge)return false;
            std::uint64_t id{};for(unsigned i=0;i<8;++i)id=(id<<8)|(*challenge)[i];
            if(!id)return false;
            for(const auto& current:checkpoint_peers)if(current.second.pairing_id==id)return false;
            row.pairing=std::make_unique<ra::pairing::Exchange>(ra::Role::host,checkpoint_scope(*row.selected),row.selected->digest,row.link.mark(),now);
            const auto response=row.pairing->challenge(*packet,now);
            if(!response||!send_bytes(peer,ra::pairing::wire::encode(*response)))return false;
            row.pairing_id=id;row.pairing_route=route;return true;
        }
        if(packet->op==ra::pairing::Op::ready&&row.pairing&&row.pairing_route&&route->same(*row.pairing_route))return row.pairing->accept_ready(*packet,now);
        return false;
    }
    if(ra::wire::prefix(d,n)){
        const auto frame=ra::wire::decode(d,n);if(!frame||!(frame->token==row.selected->offer.token))return false;
        if(frame->op==ra::Op::hello&&!row.auth&&row.phase==ct::Phase::selected){
            if(row.pairing&&(!row.pairing_member||*row.pairing_member!=frame->member||
               !checkpoint_same_pair_route(peer,row.pairing_route)))return false;
            ra::CredentialPtr chosen;
            for(const auto& local:checkpoint_approved)if(local&&local->binding().player()==frame->member&&
               checkpoint_binding(local->binding(),row.selected->offer)){
                if(chosen)return false;chosen=local;
            }
            if(!chosen)return false; // no peer-selected credential lookup or enrollment
            row.auth=std::make_unique<ra::Host>(chosen,checkpoint_scope(*row.selected),row.link.mark(),true,now);
            const auto response=row.auth->challenge(*frame,now);
            if(!response||!send_bytes(peer,ra::wire::encode(*response)))return false;
            row.activity=Clock::now();return true;
        }
        if(frame->op==ra::Op::response&&row.auth&&row.phase==ct::Phase::selected){
            const auto response=row.auth->confirm(*frame,now);
            const auto* grant=checkpoint_host_grant(row);if(!response||!grant)return false;
            // Another authenticated socket already owns this stable member.
            // An unproved claim never reserves a credential or displaces it.
            for(const auto& other:checkpoint_peers)if(other.first!=peer){
                const auto* existing=checkpoint_host_grant(other.second);
                if(existing&&existing->binding().player()==grant->binding().player())return false;
            }
            if(!reserve_checkpoint_member(grant->binding(),row.link.mark())||!send_bytes(peer,ra::wire::encode(*response)))return false;
            row.phase=ct::Phase::authenticated;row.activity=Clock::now();return true;
        }
        return false;
    }
    const auto frame=ct::wire::decode(d,n);const auto* grant=checkpoint_host_grant(row);
    if(!frame||!grant||row.received_serial==UINT64_MAX||frame->serial!=row.received_serial+1||
       !(frame->token==row.selected->offer.token)||frame->offset!=row.selected->offer.base.byte_count||
       !checkpoint_signed_receive(*frame,*grant,ra::Direction::guest_to_host))return false;
    const auto at=Clock::now();auto& native=row.native;auto& load=row.load;
    if(frame->op==ct::Op::complete){
        if(row.phase!=ct::Phase::verified||frame->serial!=1)return false;
        row.phase=ct::Phase::complete;
    }else{
        // The completed checkpoint alone never starts this transition.
        // Authenticated member claims still require exact local approval.
        if(row.phase!=ct::Phase::complete||!row.confirmed||!native.current(at)||!load.current(at,false))return false;
        if(frame->op==ct::Op::load_reserve){
            if(native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::idle)return false;
            load.serial=frame->serial;load.deadline=at+ct::native_load_timeout;load.phase=CheckpointLoadPhase::grant_pending;
        }else if(frame->op==ct::Op::load_started){
            if(native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::granted)return false;
            load.phase=CheckpointLoadPhase::loading; // no more ordinary freshness pulses in this hold
        }else if(frame->op==ct::Op::load_resume){
            const auto challenge=ct::load_challenge(frame->bytes);
            if(native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::loading||
               !challenge||challenge->reservation!=load.serial||!load.challenge.empty())return false;
            load.challenge=frame->bytes;load.challenge_deadline=std::min(load.deadline,at+ct::native_load_challenge_timeout);
            load.phase=CheckpointLoadPhase::resuming;
        }else if(frame->op==ct::Op::load_recheck_ack){
            if(native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::awaiting_ack||
               load.challenge.empty()||frame->bytes!=load.challenge)return false;
            load.phase=CheckpointLoadPhase::finished;load.challenge.clear();checkpoint_load_timeout(peer,false);
        }else if(frame->op==ct::Op::native_request){
            if(native.phase!=CheckpointNativePhase::idle||load.reserved())return false;
            native.pending.emplace();native.phase=CheckpointNativePhase::requested;native.request_serial=frame->serial;native.changed=at;
        }else if(frame->op==ct::Op::native_link_ack){
            if(native.phase!=CheckpointNativePhase::requested||!row.pending_link)return false;
            auto& pending=*row.pending_link;
            const auto typed=bootstrap::wire::unpack(frame->bytes.data(),frame->bytes.size());
            const auto* ack=typed?std::get_if<bootstrap::Ack>(&*typed):nullptr;
            if(!ack||pending.observed||!pending.offer_sent||!pending.host.emitted(pending.offer.token)||pending.piece||
               !bootstrap::same(ack->offer,pending.offer)||ack->checksum!=pending.offer.checksum)return false;
            pending.observed=true; // integrity of live snapshot, not native install or Ready
        }else if(frame->op==ct::Op::native_pending_feedback_ack){
            const auto ack=ct::pending_feedback(frame->bytes);
            if(!ack||!row.pending_link||!row.pending_link->armed||!row.pending_link->confirmed)return false;
            auto& pending=*row.pending_link;
            if(!(ack->live==pending.offer.token)||ack->request!=native.request_serial||ack->sequence>pending.sequence||
               ack->sequence<=pending.seen_ack)return false;
            pending.seen_ack=ack->sequence;
            for(const auto& issued:pending.feedback)if(issued&&issued->frame.sequence==ack->sequence&&at>=issued->at)
                pending.answer_ms=static_cast<std::uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(at-issued->at).count());
            // Delayed signed receipts after actual role transition are
            // consumed, never renewed or interpreted as native input.
            auto& setup=row.context_hold;
            if(native.phase==CheckpointNativePhase::requested&&!setup.held()){
                for(const auto& issued:pending.feedback)if(issued&&ct::same(issued->frame,*ack)&&
                    at>=issued->at&&at-issued->at<remote_native_motion::pending_ack_ttl){
                    // A resumed setup retains the real already-bound owner
                    // until a NEW stationary collision witness is observed.
                    // An old ACK cannot end retention or renew anything.
                    if(setup.phase==CheckpointContextPhase::awaiting_feedback&&ack->sequence<=setup.feedback_floor)break;
                    pending.acknowledged=*issued;pending.ack_at=at;
                    if(setup.phase==CheckpointContextPhase::awaiting_feedback)setup.phase=CheckpointContextPhase::finished;
                    break;
                }
            }
        }else if(frame->op==ct::Op::native_context_reserve||frame->op==ct::Op::native_context_started||
                  frame->op==ct::Op::native_context_resume||frame->op==ct::Op::native_context_seen){
            namespace rw=checkpoint_native_role_wire;namespace nm=native_guest_motion;
            auto& hold=row.context_hold;
            if(native.phase!=CheckpointNativePhase::requested||!row.pending_link||!row.pending_link->armed||
               !checkpoint_actor_eligible(row,*row.pending_link->armed,nullptr,at)||row.pending_link->actor.requested)return false;
            auto& actor=row.pending_link->actor;
            if(frame->op==ct::Op::native_context_reserve){
                const auto original=rw::held_scope(frame->bytes);
                if(!original||hold.phase!=CheckpointContextPhase::idle||!actor.source)return false;
                bool issued=false;
                for(const auto& context:actor.contexts)if(context&&at>=context->at&&at-context->at<remote_native_motion::source_ttl){
                    const auto scope=rw::scope(context->frame);if(scope&&nm::exact_scope(*scope,*original)){issued=true;break;}
                }
                if(!issued)return false;
                hold.original=*original;hold.serial=frame->serial;
                hold.deadline=std::min(at+ct::native_context_timeout,native.changed+ct::native_request_timeout);
                hold.phase=CheckpointContextPhase::grant_pending;
            }else if(frame->op==ct::Op::native_context_started){
                const auto original=rw::held_scope(frame->bytes);
                if(!original||hold.phase!=CheckpointContextPhase::reserved||!hold.original||!nm::exact_scope(*hold.original,*original))return false;
                hold.phase=CheckpointContextPhase::holding;
            }else if(frame->op==ct::Op::native_context_resume){
                const auto resumed=rw::refresh(frame->bytes,false);
                if(!resumed||hold.phase!=CheckpointContextPhase::holding||!hold.original||!hold.challenge.empty()||
                   resumed->reservation!=hold.serial||!nm::exact_scope(*hold.original,resumed->original))return false;
                hold.challenge=frame->bytes;hold.challenge_deadline=std::min(hold.deadline,at+ct::native_load_challenge_timeout);
                hold.phase=CheckpointContextPhase::resuming;
            }else{
                if(hold.phase!=CheckpointContextPhase::awaiting_ack||hold.response.empty()||frame->bytes!=hold.response||
                   row.pending_link->sequence==UINT32_MAX)return false;
                // The actual new descriptor pair is now acknowledged. Its
                // dormant native owner still needs a newly observed local
                // stationary Book collision receipt before normal role
                // preparation. Do NOT fall back to the expired pre-hold ACK.
                auto& pending=*row.pending_link;hold.feedback_floor=pending.sequence;
                pending.acknowledged.reset();pending.ack_at={};
                hold.phase=CheckpointContextPhase::awaiting_feedback;hold.challenge.clear();hold.response.clear();checkpoint_context_timeout(peer,false);
            }
        }else if(frame->op==ct::Op::native_late_first_ack){
            // Exact unpredictable nonce echo on this original signed pending
            // role interest only. No native role, enrollment or new source.
            if(!row.late_first||!row.late_first->sent||row.late_first->acknowledged||
               !checkpoint_late_first_host_open(row,at)||checkpoint_native_role_wire::late_first_bytes(row.late_first->notice)!=frame->bytes)return false;
            row.late_first->acknowledged=true;
        }else if(frame->op==ct::Op::native_role_interest){
            namespace nr=native_guest_role;namespace nm=native_guest_motion;
            const auto interested=nr::wire::decode(frame->bytes.data(),frame->bytes.size());
            if(!interested||native.phase!=CheckpointNativePhase::requested||row.context_hold.reserved()||!row.pending_link||!row.pending_link->armed||
               !checkpoint_actor_eligible(row,*row.pending_link->armed,nullptr,at))return false;
            auto& stage=row.pending_link->actor;
            if(stage.requested||!stage.source)return false;
            const auto current=checkpoint_actor_scope(row,at);if(!current||!stage.context||!nr::follows(interested->scope,*current))return false;
            bool issued=false;
            // A genuine first read-only intent can be delayed by upstream
            // reliable retransmission at 180--200ms RTT. Verify the exact
            // originally issued scope under the existing generic proof age,
            // AND the separately fresh live owner context. Never turn its
            // old descriptor into a fresh solved sample, grant or role ACK.
            for(const auto& context:stage.contexts)if(context){
                const auto scope=checkpoint_native_role_wire::scope(context->frame);
                if(scope&&nm::exact_scope(*scope,interested->scope)&&
                   remote_native_motion::pending_role_interest(*interested,*scope,context->at,*current,stage.context->at,at)){
                    issued=true;break;
                }
            }
            if(!issued)return false;
            stage.requested=interested->scope; // actual local request, not a role grant
        }else if(frame->op==ct::Op::native_role_seen){
            namespace nr=native_guest_role;namespace nm=native_guest_motion;
            const auto ack=nr::wire::decode(frame->bytes.data(),frame->bytes.size());
            if(!ack||!row.pending_link||!row.pending_link->armed||!row.pending_link->actor.role_source||
               !checkpoint_actor_eligible(row,*row.pending_link->armed,nullptr,at))return false;
            auto& stage=row.pending_link->actor;const auto current=checkpoint_actor_scope(row,at);
            if(!current||!stage.role_sent||!nr::follows(ack->scope,*current)||ack->solved.role!=stage.role_sent->frame.solved.role||
               ack->sequence>stage.role_sent->frame.sequence)return false;
            if(!stage.acknowledged||ack->sequence>stage.acknowledged->frame.sequence){
                for(const auto& issued:stage.issued)if(issued&&at>=issued->at&&at-issued->at<remote_native_motion::source_ttl&&
                    ack->sequence==issued->frame.sequence&&ack->solved==issued->frame.solved&&nm::exact_scope(ack->scope,issued->frame.scope)){
                    stage.acknowledged=*issued;stage.ack_at=at;break;
                }
            }
        }else if(frame->op==ct::Op::native_ack){
            if(native.phase!=CheckpointNativePhase::awaiting_ack||!native.owner.alive())return false;
            native.phase=CheckpointNativePhase::acknowledged;native.changed=at;
        }else if(frame->op==ct::Op::native_keepalive){
            if((native.phase!=CheckpointNativePhase::confirming&&native.phase!=CheckpointNativePhase::active)||
               !native.owner.alive()||!native.proof)return false;
            if(native.phase==CheckpointNativePhase::active&&!native.proof->live())return false;
            if(native.phase==CheckpointNativePhase::confirming){
                native.phase=CheckpointNativePhase::active;native.changed=at;
            }
            native.proof->at.store(now,std::memory_order_release);
        }else return false;
    }
    row.received_serial=frame->serial;row.activity=at;return true;
}
bool checkpoint_guest_signed_send(checkpoint_transfer::Op op,const remote_member_auth::Grant& grant,const Bytes& payload={}){
    namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;
    if(!checkpoint_selected||!checkpoint_image||checkpoint_sent_serial==UINT64_MAX)return false;
    ct::Data frame{op,checkpoint_selected->offer.token,checkpoint_sent_serial+1,checkpoint_selected->offer.base.byte_count,payload};
    const auto body=ct::wire::payload(frame);
    // Guest OT traffic is a typed admission/acknowledgment/hold sequence,
    // never a bulk image. Make small signed replies survive a busy OV/OR
    // channel while preserving exact serials and all proof deadlines.
    if(body.empty()||!bulk_room(remote,body.size()+32,ReliableUse::native_proof))return false;
    const auto tag=grant.sign(ra::Direction::guest_to_host,frame.serial,body.data(),body.size());
    if(!tag)return false;frame.tag=*tag;
    if(!send_bytes(remote,ct::wire::encode(frame)))return false;
    ++checkpoint_sent_serial;return true;
}
// ENet owns d for this synchronous dispatch. Authenticate its exact OT1
// signed prefix and consume the borrowed chunk before the packet is freed.
bool checkpoint_guest_chunk(const std::uint8_t* d,std::size_t n){
    namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;
    const auto frame=ct::wire::chunk_view(d,n);const auto* grant=checkpoint_guest_grant();
    if(!frame||!grant||!checkpoint_selected||checkpoint_phase!=ct::Phase::receiving||!checkpoint_receiving||
       !(frame->token==checkpoint_selected->offer.token)||checkpoint_received_serial==UINT64_MAX||
       frame->serial!=checkpoint_received_serial+1||frame->offset!=checkpoint_received_bytes)return false;
    const auto total=checkpoint_selected->offer.base.byte_count;
    if(checkpoint_received_bytes>=total)return false;
    const auto expected=std::min<std::uint64_t>(ct::chunk_bytes,total-checkpoint_received_bytes);
    if(frame->size!=expected||!grant->verify(ra::Direction::host_to_guest,frame->serial,d,n-frame->tag.size(),frame->tag))return false;
    if(!checkpoint_receive_hash.update(frame->bytes,frame->size))return false;
    const auto* last=frame->bytes+frame->size;
    for(auto byte=frame->bytes;byte!=last;++byte){checkpoint_receive_receipt^=*byte;checkpoint_receive_receipt*=1099511628211ull;}
    checkpoint_receiving->insert(checkpoint_receiving->end(),frame->bytes,last);
    checkpoint_received_bytes+=expected;checkpoint_received_serial=frame->serial;checkpoint_activity=Clock::now();return true;
}
bool checkpoint_guest_frame(const std::uint8_t* d,std::size_t n){
    namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;const auto now=ct::now_ms();
    if(auto selection=ct::wire::selection(d,n)){
        if(checkpoint_phase!=ct::Phase::waiting||checkpoint_selected||!ct::world_matches(checkpoint_local.world,selection->offer.target))return false;
        // Only presented metadata. The title must perform exact mounted
        // content verification and explicit local invitation/credential
        // selection before authorize_checkpoint_transfer may send a proof.
        checkpoint_selected=std::move(*selection);checkpoint_phase=ct::Phase::selected;checkpoint_activity=Clock::now();return true;
    }
    if(!checkpoint_selected)return false;
    if(ra::pairing::wire::prefix(d,n)){
        const auto packet=ra::pairing::wire::decode(d,n);
        if(!packet||!checkpoint_guest_pairing||checkpoint_guest_auth||checkpoint_pairing_credential||
           checkpoint_phase!=ct::Phase::selected||!checkpoint_same_pair_route(remote,checkpoint_guest_pair_route))return false;
        if(packet->op==ra::pairing::Op::challenge){
            const auto ready=checkpoint_guest_pairing->ready(*packet,now);
            return ready&&send_bytes(remote,ra::pairing::wire::encode(*ready));
        }
        if(packet->op==ra::pairing::Op::approve){
            checkpoint_pairing_credential=checkpoint_guest_pairing->accepted(*packet,now);
            return bool(checkpoint_pairing_credential);
        }
        return false;
    }
    if(!checkpoint_guest_auth)return false;
    if(ra::wire::prefix(d,n)){
        const auto frame=ra::wire::decode(d,n);if(!frame||checkpoint_phase!=ct::Phase::selected)return false;
        if(frame->op==ra::Op::challenge){
            const auto response=checkpoint_guest_auth->answer(*frame,now);
            if(!response||!send_bytes(remote,ra::wire::encode(*response)))return false;
            checkpoint_activity=Clock::now();return true;
        }
        if(frame->op==ra::Op::finish&&checkpoint_guest_auth->finish(*frame,now)&&checkpoint_guest_grant()){
            checkpoint_phase=ct::Phase::authenticated;checkpoint_activity=Clock::now();return true;
        }return false;
    }
    if(ct::wire::prefix(d,n)&&d[3]==std::uint8_t(ct::Op::chunk))return checkpoint_guest_chunk(d,n);
    const auto frame=ct::wire::decode(d,n);const auto* grant=checkpoint_guest_grant();
    if(!frame||!grant||!(frame->token==checkpoint_selected->offer.token)||
       checkpoint_received_serial==UINT64_MAX||frame->serial!=checkpoint_received_serial+1||
       !checkpoint_signed_receive(*frame,*grant,ra::Direction::host_to_guest))return false;
    const auto total=checkpoint_selected->offer.base.byte_count;
    if(frame->op==ct::Op::begin){
        if(checkpoint_phase!=ct::Phase::authenticated||frame->offset||!checkpoint_size::valid_image(total))return false;
        checkpoint_receiving=std::make_shared<Bytes>();checkpoint_receiving->reserve(static_cast<std::size_t>(total));
        checkpoint_phase=ct::Phase::receiving;
    }else if(frame->op==ct::Op::end){
        if(checkpoint_phase!=ct::Phase::receiving||!checkpoint_receiving||frame->offset!=total||checkpoint_received_bytes!=total||
           checkpoint_receiving->size()!=total||!ct::valid_header(*checkpoint_receiving)||
           checkpoint_receive_receipt!=checkpoint_selected->offer.base.receipt||
           checkpoint_receive_hash.finish()!=checkpoint_selected->digest)return false;
        checkpoint_image=std::move(checkpoint_receiving); // immutable only after actual full image verification
        ct::Data complete{ct::Op::complete,checkpoint_selected->offer.token,1,total};
        const auto body=ct::wire::payload(complete);
        const auto tag=grant->sign(ra::Direction::guest_to_host,complete.serial,body.data(),body.size());
        if(!tag)return false;complete.tag=*tag;
        if(!send_bytes(remote,ct::wire::encode(complete)))return false;
        checkpoint_sent_serial=complete.serial;
        checkpoint_phase=ct::Phase::verified; // wait exact authenticated host confirmation
    }else if(frame->op==ct::Op::confirmed){
        if(checkpoint_phase!=ct::Phase::verified||!checkpoint_image||frame->offset!=total)return false;
        checkpoint_live=std::make_shared<ct::LiveProof>();checkpoint_live->at.store(now,std::memory_order_release);
        checkpoint_phase=ct::Phase::complete;
    }else if(frame->op==ct::Op::pulse){
        if(checkpoint_phase!=ct::Phase::complete||frame->offset!=total)return false;
        if(checkpoint_load.held()||checkpoint_context_hold.held()){
            // A valid ordered pre-stall pulse can cross the start request.
            // Consume its signed sequence for continuity, NEVER its age.
            if(!checkpoint_load.current(Clock::now(),true)||!checkpoint_context_hold.current(Clock::now(),true)||checkpoint_live)return false;
        }else{
            if(!checkpoint_live||!checkpoint_live->live())return false;
            if(checkpoint_native.phase==CheckpointNativePhase::active){
                if(!checkpoint_native.current(Clock::now()))return false;
                checkpoint_native.proof->at.store(now,std::memory_order_release);
            }
            checkpoint_live->at.store(now,std::memory_order_release);
        }
    }else if(frame->op==ct::Op::load_granted){
        auto& load=checkpoint_load;
        if(checkpoint_phase!=ct::Phase::complete||!checkpoint_live||!checkpoint_live->live()||
           checkpoint_native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::requested||
           !load.current(Clock::now(),true)||!load.reservation||frame->offset!=total)return false;
        load.phase=CheckpointLoadPhase::granted;checkpoint_load_timeout(remote,true);
    }else if(frame->op==ct::Op::load_rechecked){
        auto& load=checkpoint_load;
        if(checkpoint_phase!=ct::Phase::complete||checkpoint_live||
           checkpoint_native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::resuming||
           !load.current(Clock::now(),true)||!load.reservation||frame->offset!=total||
           load.challenge.empty()||frame->bytes!=load.challenge||
           !checkpoint_guest_signed_send(ct::Op::load_recheck_ack,*grant,load.challenge))return false;
        // The host did not know this CNG nonce before the actual post-load
        // local owner existed. Only its exact signed echo creates NEW proof.
        checkpoint_live=std::make_shared<ct::LiveProof>();checkpoint_live->at.store(now,std::memory_order_release);
        load.phase=CheckpointLoadPhase::finished;load.reservation.reset();load.challenge.clear();
        checkpoint_load_timeout(remote,false);
    }else if(frame->op==ct::Op::native_link_offer||frame->op==ct::Op::native_link_piece||frame->op==ct::Op::native_link_confirmed){
        if(checkpoint_phase!=ct::Phase::complete||!checkpoint_live||!checkpoint_live->live()||
           checkpoint_native.phase!=CheckpointNativePhase::requested||!checkpoint_native.owner.alive()||frame->offset!=total)return false;
        const auto typed=bootstrap::wire::unpack(frame->bytes.data(),frame->bytes.size());if(!typed)return false;
        if(frame->op==ct::Op::native_link_offer){
            const auto* offered=std::get_if<bootstrap::Offer>(&*typed);
            if(!offered||checkpoint_guest_link||!remote_native_motion::matched_offer(checkpoint_selected->offer,*offered))return false;
            bootstrap::Guest stage(offered->token.session,offered->token.peer);
            if(!stage.begin(*offered,checkpoint_selected->offer.target))return false;
            checkpoint_guest_link.emplace(CheckpointGuestLink{*offered,std::move(stage)});
        }else if(frame->op==ct::Op::native_link_piece){
            const auto* piece=std::get_if<bootstrap::Piece>(&*typed);
            if(!piece||!checkpoint_guest_link||checkpoint_guest_link->ack_sent||!checkpoint_guest_link->observer.receive(*piece))return false;
            if(checkpoint_guest_link->observer.complete()){
                const auto& offer=checkpoint_guest_link->offer;
                // This is only an authenticated read-only observation receipt;
                // bootstrap::Guest::install and Host::accept are not called.
                const auto ack=bootstrap::wire::pack(bootstrap::Ack{offer,offer.checksum});
                if(!checkpoint_guest_signed_send(ct::Op::native_link_ack,*grant,ack))return false;
                checkpoint_guest_link->ack_sent=true;
            }
        }else{
            const auto* offered=std::get_if<bootstrap::Offer>(&*typed);
            if(!offered||!checkpoint_guest_link||!checkpoint_guest_link->observer.complete()||
               !checkpoint_guest_link->ack_sent||checkpoint_guest_link->confirmed||!bootstrap::same(*offered,checkpoint_guest_link->offer))return false;
            checkpoint_guest_link->confirmed=true;
        }
    }else if(frame->op==ct::Op::native_pending_feedback){
        const auto feedback=ct::pending_feedback(frame->bytes);
        if(!feedback||checkpoint_phase!=ct::Phase::complete||
           checkpoint_native.phase!=CheckpointNativePhase::requested||!checkpoint_native.owner.alive()||
           !checkpoint_guest_link||!checkpoint_guest_link->confirmed||!checkpoint_guest_link->observer.complete()||
           !(feedback->live==checkpoint_guest_link->offer.token)||feedback->request!=checkpoint_native.request_serial||
           (checkpoint_guest_link->feedback&&feedback->sequence<=checkpoint_guest_link->feedback->sequence)||frame->offset!=total)return false;
        if(checkpoint_context_hold.held()){
            // A signed stationary pre-stall sample can cross the begin.
            // Consume only its ordinal; do not ACK or refresh that receipt.
            if(checkpoint_live||feedback->sequence<=checkpoint_context_hold.discarded_pending)return false;
            checkpoint_context_hold.discarded_pending=feedback->sequence;
        }else{
            if(!checkpoint_live||!checkpoint_live->live()||feedback->sequence<=checkpoint_context_hold.discarded_pending)return false;
            // Exact signed observation ACK; no body creation, CLevel mutation,
            // native install or input permission. Only echo the host's sample.
            if(!checkpoint_guest_signed_send(ct::Op::native_pending_feedback_ack,*grant,frame->bytes))return false;
            checkpoint_guest_link->feedback=*feedback;checkpoint_guest_link->feedback_at=Clock::now();
            // The post-nonce packet is strictly newer than every discarded
            // pre-hold stationary sample. Its signed ACK is queued before
            // any subsequent role intent on this same reliable channel.
            if(checkpoint_context_hold.phase==CheckpointContextPhase::finished&&checkpoint_context_hold.serial)
                checkpoint_context_hold.feedback_seen=true;
        }
    }else if(frame->op==ct::Op::native_context_reserved||frame->op==ct::Op::native_context_rechecked){
        namespace rw=checkpoint_native_role_wire;namespace nm=native_guest_motion;namespace ng=native_guest_actor;
        auto& hold=checkpoint_context_hold;auto& local=checkpoint_guest_actor;const auto at=Clock::now();
        if(checkpoint_phase!=ct::Phase::complete||checkpoint_native.phase!=CheckpointNativePhase::requested||
           !checkpoint_native.owner.alive()||!checkpoint_guest_link||!checkpoint_guest_link->confirmed||
           !hold.current(at,true)||!hold.original||!hold.setup||local.local||local.requested||frame->offset!=total)return false;
        if(frame->op==ct::Op::native_context_reserved){
            const auto original=rw::held_scope(frame->bytes);
            if(!original||hold.phase!=CheckpointContextPhase::requested||!checkpoint_live||!checkpoint_live->live()||
               !checkpoint_guest_actor_open(at)||!nm::exact_scope(*hold.original,*original))return false;
            hold.phase=CheckpointContextPhase::reserved;checkpoint_context_timeout(remote,true);
        }else{
            const auto refreshed=rw::refresh(frame->bytes,true);const auto original=rw::refresh(hold.challenge,false);
            if(!refreshed||!original||!refreshed->context||hold.phase!=CheckpointContextPhase::resuming||checkpoint_live||
               refreshed->reservation!=hold.serial||refreshed->nonce!=original->nonce||
               !nm::exact_scope(refreshed->original,*hold.original)||
               refreshed->context->actor.sequence<=hold.discarded_actor||refreshed->context->game.sequence<=hold.discarded_game||
               !ng::same_identity(*hold.setup->actor.row,*refreshed->context->actor.row)||
               !ng::follows(*hold.setup->game.clock,*refreshed->context->game.clock))return false;
            if(!checkpoint_guest_signed_send(ct::Op::native_context_seen,*grant,frame->bytes))return false;
            // Only a freshly challenged ACTUAL native owner pair can
            // restart generic and descriptor freshness. Old copied proofs
            // and discarded pre-stall actor frames remain invalid.
            checkpoint_live=std::make_shared<ct::LiveProof>();checkpoint_live->at.store(now,std::memory_order_release);
            local.contexts={};local.context=CheckpointTimedActorContext{*refreshed->context,at};
            local.contexts[refreshed->context->actor.sequence%local.contexts.size()]=local.context;
            hold.phase=CheckpointContextPhase::finished;hold.reservation.reset();hold.setup.reset();hold.challenge.clear();
            checkpoint_context_timeout(remote,false);
        }
    }else if(frame->op==ct::Op::native_late_first_notice){
        const auto notice=checkpoint_native_role_wire::late_first(frame->bytes);const auto at=Clock::now();
        if(!notice||checkpoint_late_first_guest||checkpoint_phase!=ct::Phase::complete||!checkpoint_live||!checkpoint_live->live()||
           checkpoint_context_hold.reserved()||!checkpoint_late_first_guest_matches(*notice,at)||notice->scope.identity.member!=grant->binding().player()||frame->offset!=total)return false;
        const auto deadline=(std::min)(at+ct::native_late_first_timeout,checkpoint_native.changed+ct::native_request_timeout);
        if(at>=deadline)return false;
        // Local actual prepared owner must explicitly retain/acknowledge this
        // notice before the host may proceed. Poll alone sends no ACK.
        checkpoint_late_first_guest.emplace(CheckpointLateFirstGuest{*notice,deadline,false});
    }else if(frame->op==ct::Op::native_actor_context||frame->op==ct::Op::native_solved_context||frame->op==ct::Op::native_role_grant){
        namespace ng=native_guest_actor;namespace nr=native_guest_role;namespace ns=native_solved_body;
        namespace nm=native_guest_motion;namespace rw=checkpoint_native_role_wire;
        if(checkpoint_late_first_guest&&frame->op!=ct::Op::native_actor_context)return false; // no old-source solved/role promotion
        auto& local=checkpoint_guest_actor;const auto at=Clock::now();
        if(checkpoint_phase!=ct::Phase::complete||checkpoint_native.phase==CheckpointNativePhase::idle||!checkpoint_native.owner.alive()||
           !checkpoint_guest_link||!checkpoint_guest_link->confirmed||!checkpoint_guest_actor_open(at)||frame->offset!=total)return false;
        if(checkpoint_context_hold.held()){
            auto& hold=checkpoint_context_hold;
            const auto discarded=rw::decode(frame->bytes);
            if(frame->op!=ct::Op::native_actor_context||!discarded||checkpoint_live||!hold.setup||
               !ng::same_identity(*hold.setup->actor.row,*discarded->actor.row)||hold.setup->actor.grant!=discarded->actor.grant||
               discarded->actor.sequence<=hold.discarded_actor||discarded->game.sequence<=hold.discarded_game)return false;
            hold.discarded_actor=discarded->actor.sequence;hold.discarded_game=discarded->game.sequence;
            // These are ordered authenticated PRE-stall observations. No
            // ordinary actor/clock timestamp or setup pair is refreshed.
        }else if(!checkpoint_live||!checkpoint_live->live())return false;
        else if(frame->op==ct::Op::native_actor_context){
            const auto context=rw::decode(frame->bytes);
            if(!context||!(context->actor.token==checkpoint_guest_link->offer.token)||
               context->actor.row->member!=grant->binding().player())return false;
            if(local.context){
                const auto& prior=local.context->frame;
                if(!ng::same_identity(*prior.actor.row,*context->actor.row)||prior.actor.grant!=context->actor.grant||
                   context->actor.sequence<=prior.actor.sequence||context->game.sequence<=prior.game.sequence||
                   !ng::follows(*prior.game.clock,*context->game.clock))return false;
            }
            local.context=CheckpointTimedActorContext{*context,at};
            local.contexts[context->actor.sequence%local.contexts.size()]=local.context;
        }else if(frame->op==ct::Op::native_solved_context){
            const auto solved=ns::wire::decode(frame->bytes.data(),frame->bytes.size());
            if(!solved||!local.local||!local.requested||!nr::follows(*local.requested,solved->scope))return false;
            const auto* context=checkpoint_guest_context(solved->scope,at);
            if(!context||!ns::matches(rw::actor(context->frame),rw::game(context->frame),*solved)||
               !local.mirror.apply(solved->scope,*solved))return false;
            local.solved=CheckpointTimedSolved{*solved,at};
            local.solved_rows[solved->sequence%local.solved_rows.size()]=local.solved;
        }else{
            const auto role=nr::wire::decode(frame->bytes.data(),frame->bytes.size());
            if(!role||!local.local||!local.requested||!nr::follows(*local.requested,role->scope)||
               (local.role&&(role->sequence<=local.role->frame.sequence||
                 !nr::follows(local.role->frame.scope,role->scope)||role->solved.role!=local.role->frame.solved.role)))return false;
            const auto* context=checkpoint_guest_context(role->scope,at);if(!context)return false;
            std::optional<CheckpointTimedSolved> matched;
            for(const auto& solved:local.solved_rows)if(solved&&at>=solved->at&&at-solved->at<remote_native_motion::source_ttl&&
                nm::exact_scope(solved->frame.scope,role->scope)&&solved->frame.solved==role->solved){
                if(matched)return false;matched=solved;
            }
            if(!matched)return false;
            local.role=CheckpointTimedRole{*role,at};local.role_body=*matched;
        }
    }else if(frame->op==ct::Op::native_approved||frame->op==ct::Op::native_confirmed){
        auto& native=checkpoint_native;const auto at=Clock::now();
        if(checkpoint_phase!=ct::Phase::complete||!checkpoint_live||!checkpoint_live->live()||
           frame->offset!=total||!native.current(at)||!native.owner.alive())return false;
        if(frame->op==ct::Op::native_approved){
            if(native.phase!=CheckpointNativePhase::requested||
               !checkpoint_guest_signed_send(ct::Op::native_ack,*grant))return false;
            native.phase=CheckpointNativePhase::acknowledged;native.changed=at;
        }else{
            if(native.phase!=CheckpointNativePhase::acknowledged||native.proof)return false;
            native.proof=std::make_shared<ct::LiveProof>();
            if(!checkpoint_guest_signed_send(ct::Op::native_keepalive,*grant))return false;
            native.proof->at.store(now,std::memory_order_release);
            native.phase=CheckpointNativePhase::active;native.changed=native.heartbeat=at;
        }
    }else return false;
    checkpoint_received_serial=frame->serial;checkpoint_activity=Clock::now();return true;
}
#include "checkpoint_native_scene_impl.inc"
#include "checkpoint_native_weather_impl.inc"
#include "checkpoint_native_artifacts_impl.inc"
#include "checkpoint_native_scene_detail_impl.inc"
#include "checkpoint_native_scene_death_impl.inc"
#include "checkpoint_native_party_impl.inc"
// Check the old host row before dispatching queued packets, not only
// after they have had a chance to refresh activity/proof in the receive
// handlers. This uses precisely the same expiry rules as outgoing flush;
// it does not mint a new lease from a stalled host poll.
bool checkpoint_host_row_current(const ENetPeer* peer,const CheckpointPeer& row,Clock::time_point now)const{
    namespace ct=checkpoint_transfer;
    if(!peer||peer->host!=checkpoint_socket()||!checkpoint_source_current()||!row.link.mark().alive())return false;
    const auto allowed=row.phase==ct::Phase::selected&&!row.auth?ct::selected_timeout:ct::idle_timeout;
    if(now<row.started||(now-row.started>=ct::hard_timeout&&!checkpoint_native_host_continuation(peer,row,now))||now<row.activity||
       (!row.load.reserved()&&!row.context_hold.reserved()&&now-row.activity>=allowed)||!row.load.current(now,false)||
       !row.context_hold.current(now,false)||!checkpoint_late_first_host_open(row,now)||
       !row.native.current(now)||!checkpoint_motion_host_open(row,now)||!checkpoint_pending_link_open(row,now)||
       !checkpoint_actor_row_open(row,now)||peer->state!=ENET_PEER_STATE_CONNECTED)return false;
    if(row.pairing&&!row.pairing_member&&!row.pairing->live(ct::now_ms()))return false;
    return true;
}
// Release expired socket/member claims before ENet processes a fresh
// connection. The attached campaign socket and its row map have exactly
// three slots; free an expired slot before a valid reconnect is rejected. No
// live row is ever replaced based on the new peer's unproved identity.
void checkpoint_reap_expired_host_rows(Clock::time_point now){
    for(auto it=checkpoint_peers.begin();it!=checkpoint_peers.end();){
        auto current=it++;auto* peer=current->first;
        if(!checkpoint_host_row_current(peer,current->second,now))checkpoint_drop(peer);
    }
}
bool service_checkpoint_transfer(const ENetEvent& e){
    namespace ct=checkpoint_transfer;
    try{
        // A primary loopback ENetPeer is never a checkpoint peer, even if
        // its packet has a matching magic. The attached host has its own
        // actual ENetHost and only this dedicated dispatcher may read it.
        if(!e.peer||e.peer->host!=checkpoint_socket()){
            if(e.type==ENET_EVENT_TYPE_RECEIVE&&e.packet)enet_packet_destroy(e.packet);
            return false;
        }
        if(e.type==ENET_EVENT_TYPE_CONNECT){
            if(server){
                if(checkpoint_sleep_active()){enet_peer_disconnect_now(e.peer,0);return true;}
                if(checkpoint_load_vote){checkpoint_load_vote->ballot.expire(Clock::now());
                    if(checkpoint_load_vote->ballot.blocked()){enet_peer_disconnect_now(e.peer,0);return true;}}
                if(e.data!=ct::capability||e.peer->channelCount!=ct::channel_count||!checkpoint_peer_address(e.peer)||!checkpoint_source_current()||
                   checkpoint_peers.size()>=bootstrap::max_managed_guests){checkpoint_drop(e.peer);return true;}
                auto& row=checkpoint_peers[e.peer];row.started=row.activity=Clock::now();return true;
            }
            return e.peer==remote&&e.peer->channelCount==ct::channel_count&&send_bytes(remote,ct::wire::hello(checkpoint_local));
        }
        if(e.type==ENET_EVENT_TYPE_DISCONNECT){
            if(!server)return false;
            checkpoint_peers.erase(e.peer);checkpoint_load_vote_refresh(Clock::now());checkpoint_sleep_refresh(Clock::now());return true;
        }
        if(e.type!=ENET_EVENT_TYPE_RECEIVE)return true;
        std::unique_ptr<ENetPacket,decltype(&enet_packet_destroy)> packet(e.packet,&enet_packet_destroy);
        if(!packet||packet->dataLength>ct::packet_limit){
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(server){
            const auto found=checkpoint_peers.find(e.peer);
            if(found==checkpoint_peers.end()||!checkpoint_host_row_current(e.peer,found->second,Clock::now())){
                checkpoint_drop(e.peer);return true;
            }
        }
        if(remote_native_motion::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_motion(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_live_scene::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_native_scene(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_live_scene::detail::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_native_scene_detail(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_live_scene::death::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_native_scene_death(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_live_scene::party::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_native_party(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_native_gift::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_gift(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_native_bag::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_bag(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_native_inventory::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_inventory(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_dialogue_watch::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_dialogue_watch(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_native_markers::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_markers(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_native_journal::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_journal(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_native_sleep::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_sleep(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_native_load_vote::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_load_vote(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_native_dialogue::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_dialogue(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_artifacts::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_artifacts(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(remote_live_weather::wire::prefix(packet->data,packet->dataLength)){
            if(service_checkpoint_native_weather(e,packet->data,packet->dataLength))return true;
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(e.channelID!=0){if(server){checkpoint_drop(e.peer);return true;}return false;}
        if(server){
            const auto it=checkpoint_peers.find(e.peer);
            if(it==checkpoint_peers.end()||!checkpoint_host_frame(e.peer,it->second,packet->data,packet->dataLength))checkpoint_drop(e.peer);
            return true;
        }
        return e.peer==remote&&checkpoint_guest_frame(packet->data,packet->dataLength);
    }catch(...){if(server){checkpoint_drop(e.peer);return true;}return false;}
}
bool flush_checkpoint_pending_link(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant){
    namespace ct=checkpoint_transfer;
    if(!row.pending_link)return true;
    auto& pending=*row.pending_link;bool sent=false;
    if(!pending.offer_sent){
        if(!checkpoint_signed_send(peer,row,grant,ct::Op::native_link_offer,bootstrap::wire::pack(pending.offer),sent))return false;
        if(!sent)return true;pending.offer_sent=true;
    }
    // Preserve the actual immutable piece when reliable backpressure blocks
    // it. Host::next must not be called a second time until the prior send.
    for(unsigned budget=0;budget<4&&!pending.observed;++budget){
        if(!pending.piece)pending.piece=pending.host.next(pending.offer.token.peer);
        if(!pending.piece)break;
        if(!checkpoint_signed_send(peer,row,grant,ct::Op::native_link_piece,bootstrap::wire::pack(*pending.piece),sent))return false;
        if(!sent)return true;pending.piece.reset();
    }
    if(pending.observed&&!pending.confirmed){
        if(!checkpoint_signed_send(peer,row,grant,ct::Op::native_link_confirmed,bootstrap::wire::pack(pending.offer),sent))return false;
        if(sent)pending.confirmed=true;
    }
    return true;
}
void flush_checkpoint_transfer(Clock::time_point now){
    namespace ct=checkpoint_transfer;
    if(!checkpoint_source_current()){checkpoint_revoke();return;}
    checkpoint_load_vote_refresh(now);checkpoint_sleep_refresh(now);
    for(auto it=checkpoint_peers.begin();it!=checkpoint_peers.end();){
        auto current=it++;auto* peer=current->first;auto& row=current->second;
        try{
            if(!checkpoint_host_row_current(peer,row,now)){checkpoint_drop(peer);continue;}
            if(row.phase==ct::Phase::waiting||row.phase==ct::Phase::selected)continue;
            const auto* grant=checkpoint_host_grant(row);if(!grant){checkpoint_drop(peer);continue;}
            bool sent=false;
            if(row.phase==ct::Phase::authenticated){
                if(!checkpoint_signed_send(peer,row,*grant,ct::Op::begin,{},sent)){checkpoint_drop(peer);continue;}
                if(!sent)continue;row.phase=ct::Phase::receiving;
            }
            if(row.phase==ct::Phase::receiving){
                const auto& image=*checkpoint_source->bytes;
                bool failed=false;
                // Even a very fast LAN never queues an entire save. Both
                // the per-poll work and actual ENet reliable span are bounded.
                for(unsigned budget=0;budget<6&&row.offset<image.size();++budget){
                    if(!checkpoint_source_current()){failed=true;break;}
                    const auto size=std::min(ct::chunk_bytes,image.size()-static_cast<std::size_t>(row.offset));
                    if(!checkpoint_signed_chunk(peer,row,*grant,image,size,sent)){failed=true;break;}
                    if(!sent)break;row.offset+=size;
                }
                if(failed){checkpoint_drop(peer);continue;}
                if(row.offset==image.size()){
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::end,{},sent)){checkpoint_drop(peer);continue;}
                    if(sent)row.phase=ct::Phase::verified;
                }
            }
            if(row.phase==ct::Phase::complete&&!row.load.held()&&!row.context_hold.held()&&(!row.confirmed||now>=row.pulse+std::chrono::milliseconds(500))){
                if(!checkpoint_signed_send(peer,row,*grant,row.confirmed?ct::Op::pulse:ct::Op::confirmed,{},sent)){checkpoint_drop(peer);continue;}
                if(sent){row.confirmed=true;row.pulse=Clock::now();}
            }
            auto& native=row.native;
            if(row.phase==ct::Phase::complete&&row.confirmed){
                if(!flush_checkpoint_pending_link(peer,row,*grant)){checkpoint_drop(peer);continue;}
                if(!flush_checkpoint_load_vote(peer,row,*grant,now)){checkpoint_drop(peer);continue;}
                if(!flush_checkpoint_sleep(peer,row,*grant,now)){checkpoint_drop(peer);continue;}
                if(!flush_checkpoint_inventory(peer,row,*grant,now)){checkpoint_drop(peer);continue;}
                if(!flush_checkpoint_bag(peer,row,*grant,now)){checkpoint_drop(peer);continue;}
                if(!flush_checkpoint_gift(peer,row,*grant,now)){checkpoint_drop(peer);continue;}
                if(!flush_checkpoint_dialogue(peer,row,*grant,now)){checkpoint_drop(peer);continue;}
                auto& hold=row.context_hold;
                if(hold.phase==CheckpointContextPhase::grant_pending){
                    if(!hold.original||!checkpoint_signed_send(peer,row,*grant,ct::Op::native_context_reserved,
                        checkpoint_native_role_wire::scope_bytes(*hold.original),sent)){checkpoint_drop(peer);continue;}
                    if(sent){hold.phase=CheckpointContextPhase::reserved;checkpoint_context_timeout(peer,true);}
                }
                auto& load=row.load;
                if(load.phase==CheckpointLoadPhase::grant_pending){
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::load_granted,{},sent)){checkpoint_drop(peer);continue;}
                    if(sent){load.phase=CheckpointLoadPhase::granted;checkpoint_load_timeout(peer,true);}
                }else if(load.phase==CheckpointLoadPhase::resuming){
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::load_rechecked,load.challenge,sent)){checkpoint_drop(peer);continue;}
                    // Preserve only this reserved ENet timeout until the
                    // authenticated guest proves it consumed the fresh echo.
                    if(sent)load.phase=CheckpointLoadPhase::awaiting_ack;
                }
                if(native.phase==CheckpointNativePhase::approved){
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::native_approved,{},sent)){checkpoint_drop(peer);continue;}
                    if(sent){native.phase=CheckpointNativePhase::awaiting_ack;native.changed=Clock::now();}
                }else if(native.phase==CheckpointNativePhase::acknowledged){
                    if(!native.proof)native.proof=std::make_shared<ct::LiveProof>();
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::native_confirmed,{},sent)){checkpoint_drop(peer);continue;}
                    if(sent){native.phase=CheckpointNativePhase::confirming;native.changed=Clock::now();}
                    // Only the guest's first authenticated heartbeat makes
                    // the matched host receipt usable, not this outbound send.
                }
                // Keep all action receipts and lifecycle controls ahead of
                // optional ordered publications. A per-member blocked page
                // keeps its turn across RTT/queue drains, without moving a
                // journal cursor or sending a marker for an incomplete book.
                namespace cr=checkpoint_read_schedule;
                if(!row.control.read_schedule.run([&](cr::Stream stream){
                    bool blocked=false,ok=false;std::uint64_t before{},after{};
                    switch(stream){
                        case cr::Stream::journal:
                            before=row.control.journal_sequence;
                            ok=flush_checkpoint_journal(peer,row,*grant,now,blocked);
                            after=row.control.journal_sequence;break;
                        case cr::Stream::markers:
                            before=row.control.marker_sequence;
                            ok=flush_checkpoint_markers(peer,row,*grant,now,blocked);
                            after=row.control.marker_sequence;break;
                        case cr::Stream::watch:
                            before=row.control.watch.sequence;
                            ok=flush_checkpoint_dialogue_watch(peer,row,*grant,now,blocked);
                            after=row.control.watch.sequence;break;
                        default:return cr::Step::error;
                    }
                    if(!ok)return cr::Step::error;
                    if(after!=before)return cr::Step::queued;
                    return blocked?cr::Step::blocked:cr::Step::idle;
                })){checkpoint_drop(peer);continue;}
            }
        }catch(...){checkpoint_drop(peer);}
    }
}
bool flush_checkpoint_native_guest(Clock::time_point now){
    namespace ct=checkpoint_transfer;
    auto& native=checkpoint_native;
    if(native.phase!=CheckpointNativePhase::active)return true;
    if(!native.current(now)||!native.owner.alive())return false;
    if(now<native.heartbeat+std::chrono::milliseconds(500))return true;
    const auto* grant=checkpoint_guest_grant();if(!grant)return false;
    if(!bulk_room(remote,ct::wire::signed_header+32,ReliableUse::native_proof))return true;
    if(!checkpoint_guest_signed_send(ct::Op::native_keepalive,*grant))return false;
    native.heartbeat=Clock::now();return true;
}
void poll_attached_checkpoint_transfer()noexcept{
    if(!checkpoint_listener)return;
    if(!checkpoint_attached_current()){checkpoint_stop_attached();return;}
    try{
        if(!checkpoint_vpn_current(Clock::now())){checkpoint_stop_attached();return;}
        checkpoint_reap_expired_host_rows(Clock::now());
        ENetEvent event{};
        for(unsigned budget=0;budget<32;++budget){
            const auto rc=enet_host_service(checkpoint_listener,&event,0);
            if(rc<0){checkpoint_stop_attached();return;}
            if(!rc)break;
            if(!service_checkpoint_transfer(event)){checkpoint_stop_attached();return;}
        }
        if(!checkpoint_attached_current()){checkpoint_stop_attached();return;}
        flush_checkpoint_transfer(Clock::now());enet_host_flush(checkpoint_listener);
    }catch(...){checkpoint_stop_attached();}
}
