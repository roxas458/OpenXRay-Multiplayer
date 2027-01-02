#pragma once
#include "oxrmp/resident_links.hpp"
#include "oxrmp/protocol.hpp"
#include "oxrmp/dropin_bootstrap.hpp"
#include "oxrmp/checkpoint_transfer.hpp"
#include "oxrmp/remote_native_motion.hpp"
#include "oxrmp/remote_native_scene.hpp"
#include "oxrmp/remote_live_weather.hpp"
#include "oxrmp/remote_artifact_projection.hpp"
#include "oxrmp/remote_native_scene_detail.hpp"
#include "oxrmp/remote_native_scene_death.hpp"
#include "oxrmp/remote_native_party.hpp"
#include "oxrmp/remote_member_auth.hpp"
#include "oxrmp/observer_control.hpp"
#include "oxrmp/observer_scene.hpp"
#include "oxrmp/visual_overlay.hpp"
#include "oxrmp/corpse_pose.hpp"
#include "oxrmp/observer_action.hpp"
#include "oxrmp/native_guest_actor.hpp"
#include "oxrmp/native_guest_game.hpp"
#include "oxrmp/native_guest_role.hpp"
#include "oxrmp/native_solved_body.hpp"
#include "oxrmp/native_guest_motion_input.hpp"
#include "oxrmp/native_guest_dialogue.hpp"
#include "oxrmp/remote_native_dialogue.hpp"
#include "oxrmp/remote_native_journal.hpp"
#include "oxrmp/remote_native_markers.hpp"
#include "oxrmp/remote_dialogue_watch.hpp"
#define OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT 1
#define OXRMP_CHECKPOINT_NATIVE_MARKERS_PRESENT 1
#define OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT 1
#include "oxrmp/remote_native_load_vote.hpp"
#define OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT 1
#include "oxrmp/remote_native_sleep.hpp"
#define OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT 1
#define OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT 1
#define OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT 1
#include "oxrmp/native_guest_action.hpp"
#include "oxrmp/remote_native_inventory.hpp"
#include "oxrmp/remote_native_bag.hpp"
#include "oxrmp/remote_bag_action.hpp"
#include "oxrmp/remote_native_held_hud.hpp"
#include "oxrmp/remote_native_gift.hpp"
#include "oxrmp/native_npc_identity.hpp"
#include "oxrmp/native_agent_roster.hpp"
#include "oxrmp/native_world_props.hpp"
#include "oxrmp/native_npc_perception.hpp"
#include "oxrmp/native_quest_markers.hpp"
#include "oxrmp/native_player_names.hpp"
#include "oxrmp/native_party_sleep.hpp"
#include "oxrmp/native_ground_scene.hpp"
#include "oxrmp/native_atmosphere.hpp"
#include "oxrmp/native_combat.hpp"
#include <functional>
#include "oxrmp/entity_probe.hpp"
#include "oxrmp/npc_scene.hpp"
#include "oxrmp/local_lifetime.hpp"
#include "oxrmp/companion.hpp"
#include "oxrmp/companion_input.hpp"
#include "oxrmp/resident_control.hpp"
#include <memory>
namespace oxrmp {
// Single owner thread only. Experimental private LAN transport; no Internet exposure.
bool local_ipv4(const char* address);
// Only the dedicated authenticated checkpoint campaign supports a verified
// Windows VPN overlay. General relay/Free Play keeps local_ipv4 unchanged.
// Syntax for editable menu drafts only; not a transport authorization.
bool checkpoint_ipv4_candidate(const char* address);
bool checkpoint_host_ipv4(const char* address);
bool checkpoint_guest_ipv4(const char* address);
class Endpoint {
public:
    Endpoint();
    ~Endpoint();
    Endpoint(const Endpoint&)=delete;
    Endpoint& operator=(const Endpoint&)=delete;
    bool listen(std::uint16_t port, const Profile&, const char* address="127.0.0.1");
    bool connect(std::uint16_t port, const Profile&, const char* address="127.0.0.1");
    // Native menu host's sole local story writer: exact ephemeral loopback,
    // with no incoming ordinary members. Guests use its attached service.
    bool listen_native_menu_control(std::uint16_t public_port,const Profile&);
    std::uint16_t native_menu_control_port()const noexcept;
    // Explicit, loopback-only noncampaign relay. It has no local gameplay
    // member, host avatar or world authority; clients use ordinary Free Play.
    bool listen_freeplay_relay(std::uint16_t port,const Profile&);
    bool relay_listening() const noexcept;
    std::size_t relay_peer_count() const noexcept;
    // Explicit, loopback-only experiment. A probe is NOT an admitted player.
    bool listen_dropin(std::uint16_t port,const Profile&,std::uint64_t unique_session,const char* ip="127.0.0.1");
    bool connect_dropin(std::uint16_t port,const Profile& installed,const char* ip="127.0.0.1",bool observe_scene=false,bool control_observer=false,bool action_observer=false,bool visual_observer=false,bool native_actor_observer=false,bool corpse_observer=false);
    // Dedicated authenticated checkpoint-only socket. No ordinary
    // membership, Ready, observer/actor role or gameplay dispatch. The
    // installed title supplies actual world+mounted digest before seeing
    // the host's map, manifest or checkpoint selection.
    bool listen_checkpoint_transfer(std::uint16_t port,const Profile&,std::uint64_t session,const char* ip,
        const std::vector<remote_member_auth::CredentialPtr>& approved,bool consent);
    bool connect_checkpoint_transfer(std::uint16_t port,const char* ip,const party_profile::World& local_world,bool consent);
    // Secondary, exact-address checkpoint listener owned by the established
    // real native host Endpoint. Same native baseline, separate packet mode.
    // These functions never create another Session, Ready, Probe or role.
#define OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT 1
    bool attach_checkpoint_transfer_listener(std::uint16_t port,const Profile& target,party_profile::Guid campaign,
        const bootstrap::BaselineId& exact_native_base,std::uint64_t session,const char* ip,
        const std::vector<remote_member_auth::CredentialPtr>& approved,lifetime::Mark host_owner,bool consent);
    bool attached_checkpoint_transfer_listener(const lifetime::Mark& host_owner)const noexcept;
    // Explicit owner-local approval of one additional free stable member.
    // Does not renew an offer, rotate a credential, touch a live role or
    // alter a Session. The current native writer/attached listener own it.
    bool append_attached_checkpoint_member(const lifetime::Mark& host_owner,const lifetime::Mark& native_source,
        const remote_member_auth::CredentialPtr& approved,bool consent,std::uint64_t pending_pair=0)noexcept;

    bool pump_attached_checkpoint_transfer_listener(const lifetime::Mark& host_owner)noexcept; // secondary only; safe same-thread paused menu
    std::size_t attached_checkpoint_transfer_peer_count(const lifetime::Mark& host_owner)const noexcept; // authenticated readers, not players
    std::size_t attached_checkpoint_native_active_count(const lifetime::Mark& host_owner)const noexcept; // exact active native roles
    bool publish_attached_checkpoint_transfer(const lifetime::Mark& host_owner,const Profile& target,
        party_profile::Guid campaign,const bootstrap::BaselineId&,const checkpoint_transfer::Digest& mounted_content,
        std::shared_ptr<const Bytes> immutable_image,lifetime::Mark native_source);
    bool stop_attached_checkpoint_transfer_listener(const lifetime::Mark& host_owner)noexcept;
    // Presented map/manifest is untrusted until mutual authentication.
    // Caller observes the actual installed target-level mounted content
    // and imports an explicitly approved local credential outside poll.
    std::optional<checkpoint_transfer::Selection> checkpoint_transfer_selection()const;
    bool authorize_checkpoint_transfer(const checkpoint_transfer::Selection&,
        const checkpoint_transfer::Digest& independently_observed_local_content,const remote_member_auth::CredentialPtr&,bool consent);
    // Explicit no-entry-code pairing. Read-only negotiation is never a
    // checkpoint Grant; approval provisions one existing unexported host
    // credential to the exact compared peer, then normal OM auth runs.
    bool begin_checkpoint_ip_pairing(const checkpoint_transfer::Selection&,const checkpoint_transfer::Digest&,bool consent);
    std::string checkpoint_ip_pairing_code()const;
    remote_member_auth::CredentialPtr checkpoint_ip_pairing_credential()const;
    std::vector<remote_member_auth::PairingRequest> pending_checkpoint_ip_pairings(const lifetime::Mark&)const;
    bool approve_checkpoint_ip_pairing(const lifetime::Mark&,std::uint64_t id,const remote_member_auth::CredentialPtr&,bool consent)noexcept;
    bool decline_checkpoint_ip_pairing(const lifetime::Mark&,std::uint64_t id,bool consent)noexcept;
    bool publish_checkpoint_transfer(const Profile& target,party_profile::Guid campaign,const bootstrap::BaselineId&,
        const checkpoint_transfer::Digest& mounted_content,std::shared_ptr<const Bytes> immutable_image,lifetime::Mark native_source);
    void fence_checkpoint_transfer();
    checkpoint_transfer::Progress checkpoint_transfer_progress()const noexcept;
    std::optional<bootstrap::Offer> checkpoint_transfer_offer()const;
    std::optional<checkpoint_transfer::Completed> received_checkpoint_transfer()const;
    bool persist_checkpoint_transfer_member(bool locally_confirmed);
    // Private LAN native handoff handshake remains checkpoint-only. The menu
    // must supply an actual independently acquired native static scene mark,
    // never a copied file receipt. Host approval must be an exact local
    // member owner mark, independent of source pin and socket lifetime.
#define OXRMP_CHECKPOINT_NATIVE_HANDOFF_PRESENT 1
#define OXRMP_CHECKPOINT_NATIVE_LOAD_PRESENT 1
    bool reserve_checkpoint_native_load(const checkpoint_transfer::Completed&,lifetime::Mark route_owner,bool consent);
    std::optional<checkpoint_transfer::LoadReservation> checkpoint_native_load_reservation()const;
    bool begin_checkpoint_native_load(const checkpoint_transfer::LoadReservation&,bool consent);
    bool resume_checkpoint_native_load(const checkpoint_transfer::LoadReservation&,lifetime::Mark actual_install,bool consent);
    bool prepare_checkpoint_native_guest(const checkpoint_transfer::Completed&,lifetime::Mark private_install,bool consent);
    std::vector<checkpoint_transfer::NativeRequest> checkpoint_native_guest_requests()const;
    bool approve_checkpoint_native_guest(const checkpoint_transfer::NativeRequest&,lifetime::Mark host_native_owner,bool consent);
    std::optional<checkpoint_transfer::NativeReceipt> checkpoint_native_guest_receipt()const;
    std::vector<checkpoint_transfer::NativeReceipt> checkpoint_native_host_receipts()const;
#define OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT 1
#define OXRMP_CHECKPOINT_NATIVE_PENDING_PRESENT 1
    bool prepare_checkpoint_native_link(const checkpoint_transfer::NativeRequest&,const lifetime::Mark& writer_source,bool consent);
    observer_control::Links checkpoint_native_pending_links()const;
    bool arm_checkpoint_native_pending_control(const checkpoint_transfer::NativeRequest&,const observer_control::Lease&,const lifetime::Mark& writer_source,bool consent);
    bool checkpoint_native_pending_control_current(const checkpoint_transfer::NativeRequest&,const observer_control::Lease&,const lifetime::Mark& writer_source)const noexcept;
    std::optional<personal::Binding> checkpoint_native_member_binding(const observer_control::Lease&,const lifetime::Mark& writer_source)const noexcept;
    std::optional<bootstrap::Offer> checkpoint_native_live_offer()const; // authenticated complete observation, not native install
#define OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT 1
    bool publish_checkpoint_native_pending_feedback(const checkpoint_transfer::NativeRequest&,const observer_control::Lease&,
        const lifetime::Mark& writer_source,const companion_input::BodyPose&,std::int16_t pitch);
    bool checkpoint_native_pending_feedback_current(const checkpoint_transfer::NativeRequest&,const observer_control::Lease&,
        const lifetime::Mark& writer_source,const companion_input::BodyPose&,std::int16_t pitch)const noexcept;
    std::optional<checkpoint_transfer::PendingFeedback> checkpoint_native_pending_feedback_view()const;
    // Join diagnostics only: message ordinals and a delay, never identity or pose.
    struct PendingAckStatus{std::uint32_t sent{},answered{},accepted{},answer_ms{};};
    PendingAckStatus checkpoint_native_pending_ack_status(const observer_control::Lease&)const noexcept;
#define OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT 1
#define OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT 1
    bool reserve_checkpoint_native_context(const lifetime::Mark& scene,bool consent);
    std::optional<checkpoint_transfer::ContextReservation> checkpoint_native_context_reservation()const;
    bool begin_checkpoint_native_context(const checkpoint_transfer::ContextReservation&,bool consent);
    bool resume_checkpoint_native_context(const checkpoint_transfer::ContextReservation&,bool consent);
    bool checkpoint_native_context_hold_current(const observer_control::Lease&,const lifetime::Mark& writer_source)const noexcept;
    bool checkpoint_native_context_feedback_due(const observer_control::Lease&,const lifetime::Mark& writer_source)const noexcept;
#define OXRMP_CHECKPOINT_NATIVE_LATE_FIRST_PRESENT 1
    bool request_checkpoint_native_late_first(const checkpoint_transfer::NativeRequest&,const observer_control::Lease&,
        const native_guest_role::Scope&,const lifetime::Mark& actual_trial,std::uint32_t minimum_generation);
    bool checkpoint_native_late_first_ready(const checkpoint_transfer::NativeRequest&,const observer_control::Lease&,
        const native_guest_role::Scope&,const lifetime::Mark& actual_trial,std::uint32_t minimum_generation)const noexcept;
    std::optional<checkpoint_transfer::LateFirstNotice> checkpoint_native_late_first_view(const native_guest_role::LocalSource&)const;
    bool acknowledge_checkpoint_native_late_first(const native_guest_role::LocalSource&,const checkpoint_transfer::LateFirstNotice&);
    lifetime::Mark checkpoint_native_live_link_lifetime()const noexcept;
    std::optional<native_guest_actor::View> checkpoint_native_actor_view()const;
    std::optional<native_guest_actor::GameView> checkpoint_native_game_view()const;
    std::optional<native_guest_actor::View> checkpoint_native_actor_view(const native_guest_role::Scope&)const;
    std::optional<native_guest_actor::GameView> checkpoint_native_game_view(const native_guest_role::Scope&)const;
    // Classification only: never treats a legacy observer as a checkpoint role,
    // and never grants interaction rights. Query the fresh role separately.
    bool owns_checkpoint_native_lease(const observer_control::Lease& lease)const noexcept {return is_checkpoint_native_lease(lease);}
    bool request_checkpoint_native_role(const native_guest_role::LocalSource&);
    std::optional<native_guest_role::Frame> checkpoint_native_role_view(const native_guest_role::LocalSource&)const;
    std::optional<native_solved_body::Frame> checkpoint_native_solved_body_view(const native_guest_role::LocalSource&)const;
    bool acknowledge_checkpoint_native_role(const native_guest_role::LocalSource&,const native_guest_role::Frame&,const native_solved_body::Frame&);
#define OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT 1
    bool publish_checkpoint_native_motion(const checkpoint_transfer::NativeReceipt&,const native_guest_role::HostEvidence&,
        const native_solved_body::HostEvidence&);
    bool bind_checkpoint_native_motion_guest(const checkpoint_transfer::NativeReceipt&,const bootstrap::Offer& admitted,
        const native_guest_role::LocalSource&,const native_guest_role::Scope& local_role);
    std::optional<remote_native_motion::Feedback> checkpoint_native_motion_view(const native_guest_role::LocalSource&)const;
    bool acknowledge_checkpoint_native_motion(const native_guest_role::LocalSource&,const remote_native_motion::Feedback& installed);
    bool submit_checkpoint_native_motion(const native_guest_role::LocalSource&,const native_guest_motion::Wish&);
#define OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT 1
    // Exact authenticated owner-frame callbacks only. No ordinary Probe
    // alias, generic stock packet or pre-role state can stamp this lane.
    bool stamp_checkpoint_native_inventory_host(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&,const native_guest_action::Outcome& actual_idle,std::uint64_t box_edition=0);
    bool handle_checkpoint_native_inventory(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&,
        const std::function<native_guest_action::Outcome(const native_guest_action::Accepted&)>&);
    bool complete_checkpoint_native_inventory(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&,const native_guest_action::Outcome&);
    bool enable_checkpoint_native_dialogue_host(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&);
    std::optional<native_guest_dialogue::Outcome> checkpoint_native_dialogue_current(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&)const;
    bool handle_checkpoint_native_dialogue(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&,
        const std::function<native_guest_dialogue::Outcome(const native_guest_dialogue::Accepted&)>&);
    std::optional<native_guest_dialogue::Request> checkpoint_native_dialogue_deferred(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&)const;
    bool checkpoint_native_dialogue_retained(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&,const native_guest_dialogue::Request&)const;
    bool complete_checkpoint_native_dialogue(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&,
        const native_guest_dialogue::Request&,const native_guest_dialogue::Outcome&);
    bool subscribe_checkpoint_native_dialogue(const checkpoint_transfer::NativeReceipt&,const native_guest_role::LocalSource&);
    std::optional<native_guest_dialogue::Outcome> checkpoint_native_dialogue_view(const checkpoint_transfer::NativeReceipt&,const native_guest_role::LocalSource&)const;
    bool submit_checkpoint_native_dialogue(const checkpoint_transfer::NativeReceipt&,const native_guest_role::LocalSource&,
        native_guest_dialogue::Verb,std::uint64_t token,std::uint8_t row);
    std::vector<native_guest_dialogue::Event> take_checkpoint_native_dialogue_events(const checkpoint_transfer::NativeReceipt&,const native_guest_role::LocalSource&);
    std::vector<native_guest_dialogue::Event> take_checkpoint_native_dialogue_host_events();
    std::string checkpoint_dialogue_speaker_name(const native_guest_dialogue::Event&)const;
    void observe_checkpoint_host_dialogue(const DialogueOffer&)noexcept;
    void end_checkpoint_host_dialogue_watch()noexcept;
    std::optional<remote_dialogue_watch::Conversation> checkpoint_host_dialogue_watch(const std::optional<remote_dialogue_watch::Key>&)const;
    bool set_checkpoint_native_dialogue_watch(const native_guest_role::LocalSource&,bool joined);
    std::optional<remote_dialogue_watch::Conversation> checkpoint_native_dialogue_watch(const native_guest_role::LocalSource&)const;
    bool subscribe_checkpoint_native_inventory(const native_guest_role::LocalSource&);
    std::optional<native_guest_action::Outcome> checkpoint_native_inventory_view(const native_guest_role::LocalSource&)const;
    // Fresh actual held stock item, read-only local camera presentation.
    // Read-only actual current own metabolism and held-item HUD receipt.
    std::optional<native_guest_action::Outcome> checkpoint_native_inventory_hud_view(const native_guest_role::LocalSource&)const;
    std::optional<native_guest_action::WeaponState> checkpoint_native_inventory_optic_view(const native_guest_role::LocalSource&)const;
    std::optional<remote_native_held_hud::Held> checkpoint_native_inventory_idle_hud_view(const native_guest_role::LocalSource&)const;
    bool submit_checkpoint_native_inventory(const native_guest_role::LocalSource&,native_guest_action::Verb);
#define OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT 1
    bool checkpoint_native_bag_read_pending(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&)const;
    bool stamp_checkpoint_native_bag_host(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&,
        const std::optional<remote_native_bag::Source>& actual);
    bool subscribe_checkpoint_native_bag(const native_guest_role::LocalSource&);
    std::optional<remote_native_bag::View> checkpoint_native_bag_view(const native_guest_role::LocalSource&)const;
    std::optional<remote_bag_action::Ticket> submit_checkpoint_native_bag_action(const native_guest_role::LocalSource&,const remote_bag_action::Choice&);
    std::optional<native_guest_action::Status> checkpoint_native_bag_action_status(const native_guest_role::LocalSource&,const remote_bag_action::Ticket&)const;
#define OXRMP_CHECKPOINT_NATIVE_GIFT_PRESENT 1
    bool handle_checkpoint_native_gift(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&,
        const std::function<remote_native_gift::Status(const remote_native_gift::Accepted&)>&);
    bool complete_checkpoint_native_gift(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&,remote_native_gift::Status);
    bool checkpoint_native_gift_target_clear(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&)const;
    bool revoke_checkpoint_native_gift_target_bag(const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&);
    bool submit_checkpoint_native_gift(const native_guest_role::LocalSource&,const remote_native_gift::Choice&);
    std::optional<remote_native_gift::Status> checkpoint_native_gift_view(const native_guest_role::LocalSource&)const;


#define OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT 1
    bool capture_checkpoint_native_scene()const noexcept;
    void publish_checkpoint_native_scene(bool complete,const std::map<std::uint64_t,std::uint64_t>& models,
        const std::optional<npc_scene::HostActor>& host,const std::vector<visual_overlay::Row>& actions={},
        const remote_live_scene::NativeDeathSamples& dying={},const corpse_pose::Rows& corpses={},
        const party_gait::HostAnimation& host_animation={},const party_gadget::Host& host_gadgets={},
        const native_npc_identity::Communities& communities={});
#define OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT 1
    bool capture_checkpoint_native_death()const noexcept;
    std::vector<corpse_pose::Position> checkpoint_native_death_interests()const;
#define OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT 1
    bool capture_checkpoint_native_scene_details()const noexcept;
    std::vector<corpse_pose::Position> checkpoint_native_scene_interests()const;
    void observe_checkpoint_native_npc_cycles(std::uint32_t world,const native_npc_perception::HostRows&);

#define OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT 1
    bool capture_checkpoint_native_party()const noexcept;
    // Read-only actual current attached member's stable party display slot.
    // Includes durable absent slot reservations; never compact live peers.
    std::optional<std::uint8_t> checkpoint_native_member_slot(const observer_control::Lease&,const personal::Binding&)const noexcept;
    // Optional authenticated nickname for the SAME current private display slot.
    std::string checkpoint_native_member_nickname(const observer_control::Lease&,const personal::Binding&)const;

    void publish_checkpoint_native_party(bool complete,const std::vector<remote_live_scene::party::Source>&,
        std::uint64_t actual_host_model,const std::string& actual_host_name,std::uint64_t actual_host_community=0);
    bool request_checkpoint_native_party(const native_guest_role::LocalSource&,const std::string& nickname);
    // Separately signed complete actual native party projection, never
    // conditional on unrelated NPC scene packet delivery.
    std::shared_ptr<const remote_live_scene::PartyProjection> checkpoint_native_party_view(const native_guest_role::LocalSource&)const;
    bool request_checkpoint_native_scene(const native_guest_role::LocalSource&);
    std::optional<remote_live_scene::Presentation> checkpoint_native_scene_view(const native_guest_role::LocalSource&)const;
#define OXRMP_CHECKPOINT_NATIVE_WEATHER_PRESENT 1
    bool request_checkpoint_native_journal(const native_guest_role::LocalSource&);
    JournalPtr checkpoint_native_journal_view(const native_guest_role::LocalSource&)const;
    bool request_checkpoint_native_markers(const native_guest_role::LocalSource&);
    native_quest_markers::View checkpoint_native_markers_view(const native_guest_role::LocalSource&)const;
    bool begin_checkpoint_native_load_vote(const bootstrap::BaselineId&,std::uint64_t ticket,const lifetime::Mark& pin);
    std::optional<remote_native_load_vote::State> checkpoint_native_load_vote_state(std::uint64_t ticket)const;
    bool cancel_checkpoint_native_load_vote(std::uint64_t ticket);
    bool commit_checkpoint_native_load_vote(std::uint64_t ticket);
    // Actual stock sleep coordinator only. Consent is not clock authority.
    std::optional<std::uint64_t> request_checkpoint_native_sleep(const std::vector<observer_control::Lease>&,std::uint8_t hours);
    std::optional<native_party_sleep::Vote> checkpoint_native_sleep_vote(const observer_control::Lease&,std::uint64_t ticket)const noexcept;
    bool cancel_checkpoint_native_sleep(std::uint64_t ticket)noexcept;
    bool begin_checkpoint_native_sleep(const std::vector<observer_control::Lease>&,std::uint64_t ticket);
    bool finish_checkpoint_native_sleep(const std::vector<observer_control::Lease>&,std::uint64_t ticket);
    std::optional<native_party_sleep::State> checkpoint_native_sleep_view(const native_guest_role::LocalSource&)const;
    bool answer_checkpoint_native_sleep(const native_guest_role::LocalSource&,std::uint64_t ticket,bool consent);
    bool checkpoint_native_load_vote_active()const noexcept; // local stock mutation guard, not consent or permission
    bool checkpoint_native_no_guests()const noexcept; // exact empty physical transport cohort, not a vote
    std::optional<remote_native_load_vote::State> checkpoint_native_load_vote_view(const native_guest_role::LocalSource&)const;
    bool answer_checkpoint_native_load_vote(const native_guest_role::LocalSource&,std::uint64_t ticket,bool consent);
#define OXRMP_CHECKPOINT_NATIVE_ARTIFACTS_PRESENT 1
    bool capture_checkpoint_native_artifacts()const noexcept;
    std::vector<corpse_pose::Position> checkpoint_native_artifact_interests()const;
    void publish_checkpoint_native_artifacts(bool complete,const native_world_props::Rows&,const native_world_props::VisibleIds&);
    bool request_checkpoint_native_artifacts(const native_guest_role::LocalSource&);
    native_world_props::View checkpoint_native_artifacts_view(const native_guest_role::LocalSource&)const;
    bool request_checkpoint_native_weather(const native_guest_role::LocalSource&);
    std::optional<remote_live_weather::Presentation> checkpoint_native_weather_view(const native_guest_role::LocalSource&)const;

    bool capture_npc_models() const;
    bool observe_npc_models(const std::map<std::uint64_t,std::uint64_t>& local_mesh_by_incarnation);
    npc_scene::View npc_scene_view(const bootstrap::Offer& verified) const;
    std::optional<npc_scene::TimedView> npc_scene_presentation(const bootstrap::Offer& verified) const;
    // Optional OV3 exact own native guest subscription; observation only.
    bool request_native_npc_identity(const bootstrap::Offer&,const personal::Binding&,std::uint64_t grant);
    native_npc_identity::View native_npc_identity_view(const bootstrap::Offer&)const;
    // Optional OV18 complete living/dead/retired host membership, never native AI authority.
    bool request_native_agent_roster(const bootstrap::Offer&,const personal::Binding&,std::uint64_t grant);
    bool native_agent_roster_supported(const bootstrap::Offer&)const;
    native_agent_roster::View native_agent_roster_view(const bootstrap::Offer&)const;
    // Optional OV13 actual host physical object palettes; render-only.
    bool capture_native_world_props()const;
    std::vector<corpse_pose::Position> native_world_props_interests()const;
    bool observe_native_world_props(std::uint32_t world,native_world_props::Rows rows,bool complete,native_world_props::VisibleIds visible);
    bool request_native_world_props(const bootstrap::Offer&,const personal::Binding&,std::uint64_t grant);
    native_world_props::View native_world_props_view(const bootstrap::Offer&)const;
    // OV5 optional exact own subscription. Host actual observation only.
    bool request_native_visual_scene(const bootstrap::Offer&,const personal::Binding&,std::uint64_t grant);
    std::vector<std::array<std::int32_t,3>> native_ground_interests()const;
    bool observe_native_ground_scene(const native_ground_scene::Rows&);
    native_ground_scene::View native_ground_scene_view(const bootstrap::Offer&)const;
    // Optional OV6 exact native host atmosphere observation. No zone/game mutation.
    bool request_native_atmosphere(const bootstrap::Offer&,const personal::Binding&,std::uint64_t grant);
    bool capture_native_atmosphere()const;
    bool observe_native_atmosphere(std::uint32_t world,const native_atmosphere::Sample&);
    void clear_native_shelter_contacts() noexcept;
    bool observe_native_shelter_contact(const observer_control::Lease&,const native_guest_actor::Observation&,std::uint64_t step,const ShelterGuide&,bool inside);
    std::optional<native_atmosphere::Presentation> native_atmosphere_view(const bootstrap::Offer&)const;
    bool request_native_npc_perception(const bootstrap::Offer&,const personal::Binding&,std::uint64_t grant);
    bool capture_native_npc_perception()const;
    bool observe_native_npc_perception(std::uint32_t world,const native_npc_perception::HostRows&);
    native_npc_perception::View native_npc_perception_view(const bootstrap::Offer&)const;
    native_npc_perception::View native_npc_perception_cycle_view(const bootstrap::Offer&,std::uint16_t* known_age_ms=nullptr)const;
    bool subscribe_native_quest_markers(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&);
    native_quest_markers::View native_quest_markers_view(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&)const;
    bool observe_native_quest_markers(const JournalPtr&,const std::optional<native_quest_markers::Source>&);
    // OV15 exact native display labels; visual=0 identifies the current host preview only.
    bool subscribe_native_player_names(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&,const std::string&);
    std::string native_player_name(const bootstrap::Offer&,std::uint64_t visual,std::uint64_t model)const;
    std::string native_managed_player_name(const observer_control::Lease&)const;
    std::string dialogue_speaker_name(const native_guest_dialogue::Event&)const;
    // Optional OV9 actual stock visual observation, no combat/gameplay command.
    bool request_native_combat(const bootstrap::Offer&,const personal::Binding&,std::uint64_t grant);
    bool capture_native_combat()const;
    bool publish_native_managed_combat(const std::vector<native_combat::ManagedSample>&);
    native_combat::View native_combat_view(const bootstrap::Offer&)const;
    // Owner-thread actual ordinary stock projectile creation observation.
    // This lane never creates shots, hits, or ammo/weapon ownership.
    bool capture_native_combat_shots()const;
    bool record_native_combat_shot(std::uint32_t world,const native_combat::Row& actual);
    native_combat::ShotRows native_combat_shots_view(const bootstrap::Offer&)const;
    bool observe_npc_camera(std::optional<npc_scene::Camera>);
    std::optional<npc_scene::CameraImage> npc_camera_view(const bootstrap::Offer& verified) const;
    bool capture_npc_host() const;
    bool observe_npc_host(std::optional<npc_scene::HostActor>);
    std::optional<npc_scene::HostImage> npc_host_view(const bootstrap::Offer& verified) const;
    bool capture_visual_overlay()const;
    bool publish_visual_overlay(std::vector<visual_overlay::Row>);
    std::shared_ptr<const visual_overlay::Frame> visual_overlay_view(const bootstrap::Offer& verified)const;
    bool capture_corpse_scene()const;
    std::vector<corpse_pose::Position> corpse_scene_interests()const;
    bool publish_corpse_scene(corpse_pose::Rows actual);
    std::shared_ptr<const corpse_pose::Received> corpse_scene_view(const bootstrap::Offer& verified)const;
    bool publish_dropin(const Profile& native_target,party_profile::Guid campaign,const bootstrap::BaselineId& exact_native_image);
    void fence_dropin();
    lifetime::Mark dropin_link_lifetime()const noexcept; // local pending guest socket only, not membership/ready
    // Optional single-stalker read-only stream. Host input must come from the verified native origin.
    bool observe_entity(const entity_probe::Source&,const entity_probe::Stalker&);
    bool retire_entity(const entity_probe::Source&,std::uint16_t entity,std::uint32_t ordinal);
    bool subscribe_entity(); // issued on this socket's current, live-confirmed ticket only
    std::optional<entity_probe::Frame> entity_view() const; // no native pointer, constructor or gameplay action
    std::optional<bootstrap::Offer> dropin_offer() const;
    bool dropin_snapshot_complete() const;
    // Pending, explicitly selected loopback movement/view only. Never OX
    // membership, Ready, a native stock CActor, Use or a quest/inventory grant.
    bool enable_observer_control_host();
    observer_control::Links observer_control_links() const;
    bool arm_observer_control(const observer_control::Lease&);
    bool observer_control_active(const observer_control::Lease&) const;
    std::optional<companion_input::Move> read_observer_control(const observer_control::Lease&);
    bool retire_observer_control(const observer_control::Lease&);
    bool publish_observer_feedback(const observer_control::Lease&,const companion_input::BodyPose&,std::int16_t pitch);
    bool request_observer_control(const bootstrap::Offer& verified);
    bool has_observer_control(const bootstrap::Offer& verified) const;
    bool submit_observer_control(const bootstrap::Offer& verified,const companion_input::Move&);
    std::optional<observer_control::View> observer_control_view(const bootstrap::Offer& verified) const;
    bool publish_observer_scene(const std::vector<observer_scene::Observation>& actual);
    std::optional<observer_scene::Frame> observer_scene_view(const bootstrap::Offer& verified)const;
    std::optional<observer_scene::TimedFrame> observer_scene_presentation(const bootstrap::Offer& verified)const;
    // Distinct explicitly local pairing. Host config must come from its local
    // package/profile, never from the claim. A callback runs on the owner
    // thread only, after exact pending body/offer/permit checks.
    bool enable_observer_actions_host(const personal::Binding& expected_local);
    // Explicit, complete locally provisioned party. Remote claims cannot
    // enroll a member; one contemporaneous socket/lease per binding.
    // The existing one-member entry point retains its exact semantics.
    bool enable_observer_party_actions_host(const std::vector<personal::Binding>& expected_local);
    void disable_observer_actions_host();
    std::optional<personal::Binding> observer_action_binding(const observer_control::Lease&) const;
    bool handle_observer_action(const observer_control::Lease&,const std::function<observer_action::Outcome(const personal::Binding&,observer_action::Kind)>&);
    bool request_observer_pairing(const bootstrap::Offer&,const personal::Binding& local);
    // Nonmutating retry of the SAME locally verified candidate intent only
    // after a fresh control permit; never an action, re-enrollment or Ready.
    bool retry_observer_pairing(const bootstrap::Offer&,const personal::Binding& local);
    bool observer_pairing_ready(const bootstrap::Offer&) const;
    bool submit_observer_action(const bootstrap::Offer&,observer_action::Kind);
    std::optional<observer_action::Receipt> observer_action_receipt(const bootstrap::Offer&) const;
    // Explicit NPSB recipient-only pre-admission native actor descriptor. The
    // real native Registry mints Evidence; guest cannot acknowledge an install,
    // select a registry ID, or advance to gameplay Ready.
    bool enable_native_guest_actor_host();
    void disable_native_guest_actor_host();
    // Host-only nomination for a local owner frame, not a native identity or
    // admission. Older pending modes and stale/withdrawn grants cannot stage.
    std::optional<personal::Binding> native_guest_actor_binding(const observer_control::Lease&) const;
    bool publish_guest_actor(const native_guest_actor::Evidence&);
    std::optional<native_guest_actor::View> native_guest_actor_view(const bootstrap::Offer&,const personal::Binding&,std::uint64_t expected_grant) const;
    // Optional OV2 read-only clock context on an exact own NPSB descriptor.
    // Subscription neither acknowledges a native install nor grants Ready.
    bool request_native_guest_game(const bootstrap::Offer&,const personal::Binding&,std::uint64_t expected_grant);
    std::optional<native_guest_actor::GameView> native_guest_game_view(const bootstrap::Offer&,const personal::Binding&,std::uint64_t expected_grant) const;
    // OV4 managed-role handshake. No stock client connection or gameplay Ready.
    bool enable_native_guest_role_host();
    void disable_native_guest_role_host();
    void retire_native_guest_role(const observer_control::Lease&) noexcept;
    std::optional<native_guest_role::Scope> native_guest_role_request(const observer_control::Lease&) const;
    bool publish_native_guest_role(const native_guest_role::HostEvidence&);
    // Fresh actually acknowledged host grant (not a newer in-flight frame).
    std::optional<native_guest_role::Frame> native_guest_role_current(const observer_control::Lease&) const;
    // Strict local two-player observation only: the exact ACK'd native guest
    // is the only connected/pending remote socket. No membership or grants.
    bool native_guest_only_party_member(const observer_control::Lease&) const noexcept;
    struct NativePartyMember {
        observer_control::Lease lease;
        personal::Binding binding;
        native_guest_role::Frame acknowledged;
    };
    // Exact current host+1..3 guest cohort, read only. Nullopt during any
    // pending, foreign, stale or ambiguous socket/body/role. Does not grant
    // permission for checkpoint, sleep, combat or independent inventory.
    std::optional<std::vector<NativePartyMember>> native_guest_party_members()const noexcept;
    // Attached listener, every actual authenticated active native role, no
    // pending socket or unsettled action. This read proof grants no mutation.
    std::optional<std::vector<NativePartyMember>> checkpoint_native_condition_party()const noexcept;
    // Complete actual attached native OR owners for read-only perception.
    // Inventory/dialogue admission policy is deliberately separate; this
    // provides no damage/action/save permission.
    std::optional<std::vector<NativePartyMember>> checkpoint_native_sensory_party()const noexcept;

    // Native stock host UI owner only; never invoked by ENet polling.
    std::optional<std::uint64_t> request_native_party_sleep(const std::vector<observer_control::Lease>&,std::uint8_t hours);
    bool begin_native_party_sleep(const std::vector<observer_control::Lease>&,std::uint64_t ticket);
    bool finish_native_party_sleep(const std::vector<observer_control::Lease>&,std::uint64_t ticket);
    std::optional<std::uint64_t> request_native_party_sleep(const observer_control::Lease&,std::uint8_t hours);
    std::optional<native_party_sleep::Vote> native_party_sleep_vote(const observer_control::Lease&,std::uint64_t ticket)const;
    bool begin_native_party_sleep(const observer_control::Lease&,std::uint64_t ticket);
    bool finish_native_party_sleep(const observer_control::Lease&,std::uint64_t ticket,bool committed);
    bool native_party_sleep_blocked(const observer_control::Lease&)const;
    bool subscribe_native_party_sleep(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&);
    std::optional<native_party_sleep::State> native_party_sleep_view(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&)const;
    bool answer_native_party_sleep(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&,std::uint64_t ticket,bool yes);
    bool native_party_sleep_answered()const;

    bool request_native_guest_role(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&);
    std::optional<native_guest_role::Frame> native_guest_role_view(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&)const;
    bool acknowledge_native_guest_role(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&);
    void release_native_guest_role();
    // OV8 optional actual host solver body/stance image, never role authority.
    bool request_native_solved_body(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&);
    bool publish_native_solved_body(const native_solved_body::HostEvidence&);
    std::optional<native_solved_body::Frame> native_solved_body_published(const observer_control::Lease&)const;
    std::optional<native_solved_body::Frame> native_solved_body_view(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&)const;
    bool native_solved_body_withdrawn(const native_guest_role::LocalSource& owner)const noexcept;
    // Disposable input for own acknowledged native role only; no pose, stock packet or arbitrary entity target.
    bool submit_native_guest_motion(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,
        const native_guest_role::LocalSource&,const native_guest_motion::Wish&);
    // Host owner-thread read; original local receipt time and one-shot jump retained.
    std::optional<native_guest_motion::AcceptedWish> take_native_guest_motion(const observer_control::Lease&);

    // OV7: private active managed dialogue, never pending observer actions.
    // The host owner-thread handler must independently validate actual
    // participant/contact and original quest transaction; poll never runs it.
    bool enable_native_guest_dialogue_host();
    bool subscribe_native_guest_dialogue(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&);
    bool submit_native_guest_dialogue(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&,
        native_guest_dialogue::Verb,std::uint64_t token,std::uint8_t row);
    std::optional<native_guest_dialogue::Outcome> native_guest_dialogue_view(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&)const;
    std::optional<native_guest_dialogue::Outcome> native_guest_dialogue_current(const observer_control::Lease&)const;
    bool handle_native_guest_dialogue(const observer_control::Lease&,const std::function<native_guest_dialogue::Outcome(const native_guest_dialogue::Accepted&)>&);
    // Owner-thread only: a real deferred original choice retains this exact
    // reservation until its actual native provider proves the final result.
    std::optional<native_guest_dialogue::Request> native_guest_dialogue_deferred(const observer_control::Lease&)const;
    // Wait-only exact reservation identity. May be true during an issued
    // ACK age gap on the same live role; must NOT authorize native effects.
    bool native_guest_dialogue_retained(const observer_control::Lease&,const native_guest_dialogue::Request&)const;
    bool complete_native_guest_dialogue(const observer_control::Lease&,const native_guest_dialogue::Request&,native_guest_dialogue::Outcome);
    std::vector<native_guest_dialogue::Event> take_native_guest_dialogue_events();
    std::vector<native_guest_dialogue::Event> take_native_guest_dialogue_events(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&);
    // OV11: explicit managed personal action route, only an acknowledged
    // exact current role. Actual native mutation runs on the owner thread.
    bool enable_native_guest_action_host(native_guest_action::Caps capabilities=native_guest_action::use_medkit_cap);
    bool enable_native_guest_action_readonly_host(); // exact inventory observation only in a held multi-body party
    // Exact local provider frame. Independent medicine is restricted to
    // self-use/refresh base caps; separate K/consumption stamps are required.
    // A separate closed ordinary world-supply opt-in admits only exact stamped
    // loose/box pickups and direct drops, serialized across the physical party.
    // Exact passive gear pickup, verified idle PM hand and active Echo slot
    // use their own provider proof. Gear drop, reload, fire, worn armor and
    // arbitrary object IDs remain excluded from this multi-owner lane.
    bool set_native_guest_action_host(const observer_control::Lease&,native_guest_action::Caps,bool independent_medicine=false,bool independent_ground=false);
    // Immediate lane withdrawal of all mutative authority; optional actual
    // read-only native inventory refresh. Historical ordinal receipts stay.
    bool set_native_guest_action_readonly_host(const observer_control::Lease&,bool refresh_weapon=false);
    // Experimental local native provider must renew this exact single-party role while genuinely ready.
    bool set_native_guest_combat_host(const observer_control::Lease&,bool ready,bool flight_ready=false);
    bool set_native_guest_treatment_host(const observer_control::Lease&,bool ready);
    bool set_native_guest_extended_supply_host(const observer_control::Lease&,std::uint8_t actual_recipe_mask,bool allow_drop=true);
    bool set_native_guest_consumption_host(const observer_control::Lease&,std::uint8_t actual_recipe_mask);
    bool set_native_guest_jacket_host(const observer_control::Lease&,bool actual_provider_ready);
    bool set_native_guest_expanded_boxes_host(const observer_control::Lease&,std::uint8_t actual_recipe_mask);
    bool set_native_guest_jacket_drop_host(const observer_control::Lease&,bool actual_provider_ready);
    bool set_native_guest_echo_host(const observer_control::Lease&,bool actual_provider_ready);
    bool set_native_guest_echo_drop_host(const observer_control::Lease&,bool actual_provider_ready);
    bool set_native_guest_echo_active_host(const observer_control::Lease&,bool actual_provider_ready);
    bool set_native_guest_medusa_host(const observer_control::Lease&,bool actual_provider_ready);
    bool set_native_guest_jacket_active_host(const observer_control::Lease&,bool actual_provider_ready);
    bool subscribe_native_guest_action(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&);
    bool submit_native_guest_action(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&,native_guest_action::Verb);
    std::optional<native_guest_action::Outcome> native_guest_action_view(const bootstrap::Offer&,const personal::Binding&,std::uint64_t,const native_guest_role::LocalSource&)const;
    bool handle_native_guest_action(const observer_control::Lease&,const std::function<native_guest_action::Outcome(const native_guest_action::Accepted&)>&);
    bool complete_native_guest_action(const observer_control::Lease&,native_guest_action::Outcome);
    JournalPtr dropin_journal_view(const bootstrap::Offer& verified) const; // pending, exact live verified edition only
    // Explicit, loopback-only input lab for a separately enrolled host-owned companion.
    // No production path applies one of these intents or turns a use pulse into a quest action.
    bool enable_control_host(std::uint64_t unique_session);
    bool request_control();
    bool arm_control(const companion::Lease&,const companion::Evidence&,const personal::Binding&);
    bool retire_control(const companion::Lease&);
    bool has_control() const;
    bool submit_control(const companion_input::Move&);
    bool submit_use();
    std::optional<companion_input::Intent> read_control(const companion::Lease&,const companion::Evidence&,const personal::Binding&);
    // Detached host-resident movement only; no guest position, stock actor,
    // use/quests/items, scene-spawn, or durable identity follows this lease.
    bool arm_resident_control(const resident::ControlLease&);
    bool resident_control_active(const resident::ControlLease&) const;
    std::optional<companion_input::Move> read_resident_control(const resident::ControlLease&);
    bool retire_resident_control(const resident::ControlLease&);
    bool publish_resident_feedback(const resident::ControlLease&,const companion_input::BodyPose&);
    std::optional<companion_input::BodyPose> resident_control_view() const;
    std::vector<Message> poll();
    bool ready();
    bool set_identity(const PartyIdentity&);
    std::map<std::uint64_t,PartyIdentity> identities() const;
    std::uint32_t ground_generation() const;
    bool ground_publish(const ground_loot::List&);
    std::vector<ground_loot::OwnedDrop> ground_peers() const;
    bool observe_environment(const EnvironmentState&,const remote_live_weather::HostExtras& extra={});
    std::optional<EnvironmentState> environment() const; // absent if stale, unready, or disconnected
    LinkStats link_stats() const; // Worst ready peer on host; direct server link on guest.
    bool publish(const Pose&);
    bool publish_action(const Action&);
    // Host-only registration of explicitly selected test/catalog objects.
    // Local owner-thread read-only companion-domain contract; no native spawn, item transfer or remote login.
    resident::Links resident_links() const; // game thread, exact local listener and recipient
    bool companion_configure(personal::Guid campaign,personal::Guid story_player);
    std::optional<companion::Lease> companion_enroll(std::uint64_t ready_peer,const personal::Binding&,const companion::Evidence&);
    bool companion_matches(const companion::Lease&,std::uint64_t actual_peer,const companion::Evidence&);
    bool companion_matches(const companion::Lease&,std::uint64_t actual_peer,const companion::Evidence&,const personal::Binding& expected_member);
    std::optional<companion::LabLink> companion_lab_link(std::uint64_t actual_ready_peer,const personal::Binding&);
    bool companion_lab_current(const companion::LabLink&,const personal::Binding&);
    bool register_world_object(std::uint64_t,ObjectKind,const std::array<std::int32_t,3>&,bool open=false,bool locked=false,bool requestable=true);
    bool observe_world_object(std::uint64_t,bool open,bool locked);
    bool interact(const Interaction&);
    // Explicit synthetic entries only; not connected to native inventory ownership.
    bool register_item(const ItemState&,const std::array<std::int32_t,3>& position);
    bool transfer_item(const ItemTransfer&);
    std::optional<ItemState> item_state(std::uint64_t) const;
    bool observe_contents(std::uint64_t,const std::vector<SectionCount>&);
    std::optional<ContentsSnapshot> container_contents(std::uint64_t) const;
    std::optional<WorldObject> world_object(std::uint64_t) const;
    bool observe_native_item(const NativeItem&);
    std::optional<NativeItem> native_item(std::uint64_t) const;
    std::vector<NativeItem> native_item_snapshots() const;
    // Host-only, unversioned game observations. Guests can only read the mirror.
    bool publish_agent_scan(bool complete,agent_roster::List rows);
    bool agent_scan_verified() const;
    bool observe_agent(const AgentState&);
    bool observe_quest(const QuestState&);
    bool observe_journal(JournalBook);
    // Invalidate only the host's current-world publication witness. The last
    // complete edition/revision is still available for established HUD display.
    void invalidate_journal_observation() noexcept;
    bool observe_reserve(reserve::Counts); // host read-only view, no inventory mutations
    std::optional<reserve::Counts> party_reserve() const;
    JournalPtr journal() const;
    // Read-only, fully assembled current host edition. Absence is not an empty task list.
    JournalPtr campaign_quest_baseline(const Profile& expected,std::uint32_t epoch) const;
    // Normal campaign guest socket, host acknowledged, current open epoch and
    // recent transport receive. Never a pending drop-in/observer/host mark,
    // and never native actor admission or quest execution authority.
    lifetime::Mark admitted_journal_socket(const Profile& expected,std::uint32_t epoch)const noexcept;
    std::vector<AgentState> agent_snapshots() const;
    std::vector<AgentState> agent_presentations() const; // fresh, interpolated live samples only
    std::vector<QuestState> quest_snapshots() const;
    // Offer observations have generation zero; endpoint issues visit-scoped generations.
    // Passing {} closes the offer. Only a host may publish or resolve an action.
    void flush_world_fence(); // host-only; dispatch an already sealed gate before blocking stock I/O
    void dialogue_barrier(bool blocked,bool passive_seal=false);
    bool set_dialogue_offer(const DialogueOffer&);
    // Host-only one-member visit. Other ready members get the same visit
    // generation with no options, but every accepted speech event is shared.
    bool set_dialogue_offer(const DialogueOffer&,std::uint64_t recipient);
    std::uint64_t dialogue_offer_owner() const noexcept;
    DialogueOffer dialogue_offer() const;
    bool report_dialogue(const std::string& npc,const std::string& line,const std::optional<native_guest_dialogue::Contact>& host_contact={});
    bool request_dialogue(const DialogueChoice&);
    // Invite a story NPC; only host's explicit, revalidated UI consent may open talk.
    bool invite_dialogue(std::uint64_t level,std::uint64_t npc);
    bool claim_dialogue_invite(std::uint64_t peer,std::uint32_t sequence);
    bool claim_dialogue(std::uint64_t peer,std::uint32_t sequence);
    // Revalidate an already claimed Shared Campaign action after a native precondition.
    bool confirm_dialogue_claim(std::uint64_t peer,const DialogueChoice&);
    bool resolve_dialogue(std::uint64_t peer,std::uint32_t sequence,DialogueResult,std::uint64_t task=0,const TaskCard& card={});
    bool announce_dialogue(const DialogueChoice&,const std::string& label,std::uint64_t task=0,const std::string& npc_label={},const TaskCard& card={},const std::optional<native_guest_dialogue::Contact>& host_contact={});
    // Owner-thread fence. Refuse travel while a peer is handshaking and defer new
    // connects until the source level is cancelled/closed. No protocol rejection.
    bool freeze_travel(const std::vector<std::uint64_t>& expected);
    void thaw_travel();
    std::vector<std::uint64_t> sync_members() const;
    void rescue_observe_health(std::uint16_t health);
    bool rescue_send(std::uint64_t recipient,const RescueFrame&);
    bool sync_send(std::uint64_t recipient,const SyncFrame&);
    bool handoff_send(const handoff_wire::Packet&);
    void close();
    std::uint64_t id() const;
    bool active() const;
    bool is_ready() const;
private:
    bool is_checkpoint_native_lease(const observer_control::Lease&)const noexcept;
    std::optional<personal::Binding> checkpoint_native_actor_binding(const observer_control::Lease&)const;
    bool publish_checkpoint_native_actor(const native_guest_actor::Evidence&);
    std::optional<native_guest_role::Scope> checkpoint_native_role_request(const observer_control::Lease&)const;
    bool publish_checkpoint_native_solved(const native_solved_body::HostEvidence&);
    std::optional<native_solved_body::Frame> checkpoint_native_solved_published(const observer_control::Lease&)const;
    bool publish_checkpoint_native_role(const native_guest_role::HostEvidence&);
    std::optional<native_guest_role::Frame> checkpoint_native_role_current(const observer_control::Lease&)const;
    void retire_checkpoint_native_role(const observer_control::Lease&)noexcept;
    bool publish_checkpoint_transfer_impl(const Profile&,party_profile::Guid,const bootstrap::BaselineId&,
        const checkpoint_transfer::Digest&,std::shared_ptr<const Bytes>,lifetime::Mark,const lifetime::Mark*);
    bool configure_observer_actions(const personal::Binding* expected,std::size_t count);
    bool listen_impl(std::uint16_t,const Profile&,const char*,bool relay,unsigned channels=wire_channels,bool checkpoint=false,bool native_control=false);
    bool connect_with_data(std::uint16_t,const Profile&,const char*,std::uint32_t,unsigned channels=wire_channels,bool checkpoint=false);
    bool control_alive(const companion::Evidence&)const;
    void release_transport() noexcept;
    struct Impl;
    std::unique_ptr<Impl> p_;
};
}
