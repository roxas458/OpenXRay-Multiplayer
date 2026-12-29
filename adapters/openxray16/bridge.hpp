#pragma once
#include "oxrmp/native_world_props.hpp"
#include "oxrmp/resident_links.hpp"
#include "oxrmp/resident_control.hpp"
#include "oxrmp/observer_control.hpp"
#include "oxrmp/observer_scene.hpp"
#include "oxrmp/observer_action.hpp"
#include <functional>
#include "oxrmp/companion_input.hpp"
#include <cstdint>
#include <vector>
#include <array>
#include "oxrmp/protocol.hpp"
#include "oxrmp/party_profile.hpp"
#include "oxrmp/companion.hpp"
#include "oxrmp/npc_scene.hpp"
#include "oxrmp/visual_overlay.hpp"
#include "oxrmp/native_combat.hpp"
#include "oxrmp/native_npc_perception.hpp"
#include "oxrmp/native_npc_identity.hpp"
#include "oxrmp/corpse_pose.hpp"
#include "oxrmp/remote_native_scene.hpp"
namespace oxrmp::native {
using Logger=void(*)(const char*);
void tick(Logger,const char* level,const float* position,const float* look,float body_x,float body_z,Motion motion,Direction direction,bool moving,const char* model,const Equipment& equipment,float health,const LoadoutDetail& detail={},const party_profile::World& world={}) noexcept;
struct RemoteView {
    std::uint64_t id;
    std::array<float,3> position,look;
    bool moving;
    float body_yaw;
    Motion motion;
    Direction direction;
    std::uint64_t appearance;
    Equipment equipment;
    std::uint16_t health;
    Action action;
    double pose_age_s=10.;
    LoadoutDetail detail{};
};
std::vector<RemoteView> visible();
std::uint64_t connection_epoch() noexcept;
// Native owner-private campaign epoch reservation; no peer-provided value.
bool connection_present() noexcept;
void require_host_connection_epoch(bool) noexcept;
bool prepare_host_connection_epoch(std::uint64_t next) noexcept;
bool witness_initial_host_connection_epoch(std::uint64_t actual) noexcept;
// Called only from the game owner thread by the trusted local level catalog.
bool is_host() noexcept;
resident::Links resident_links() noexcept;
// Local laboratory only. The actual host body owner must validate the engine
// and apply collision before reporting feedback. No stock actor is moved here.
std::optional<companion_input::Move> resident_control(const resident::ControlLease&);
bool resident_control_active(const resident::ControlLease&);
bool resident_stop_control(const resident::ControlLease&);
bool resident_feedback(const resident::ControlLease&,const companion_input::BodyPose&);
std::optional<companion_input::BodyPose> resident_control_view();
// Separate live Offer-bound serverless observer bodies. Never game roster IDs.
observer_control::Links observer_control_links();
std::optional<companion_input::Move> observer_control(const observer_control::Lease&);
bool observer_control_active(const observer_control::Lease&);
std::string native_managed_player_name(const observer_control::Lease&);
bool observer_stop_control(const observer_control::Lease&);
bool observer_feedback(const observer_control::Lease&,const companion_input::BodyPose&,std::int16_t pitch);
void publish_observer_scene(const std::vector<observer_scene::Observation>&);
// Only a host local same-PC profile can witness the candidate member; owner
// callbacks still revalidate body/contact/inventory and never trust peer data.
std::optional<personal::Binding> observer_action_binding(const observer_control::Lease&);
bool handle_observer_action(const observer_control::Lease&,const std::function<observer_action::Outcome(const personal::Binding&,observer_action::Kind)>&);
bool companion_member_matches(const companion::Lease&,std::uint64_t actual_peer,const companion::Evidence&,const personal::Binding&);
companion::Authority companion_authority() noexcept; // owner thread, never serialized
bool session_ready() noexcept;
bool shared_campaign() noexcept;
const std::string& campaign_manifest() noexcept;
bool register_world_object(std::uint64_t,ObjectKind,const std::array<std::int32_t,3>&,bool open=false,bool locked=false,bool requestable=true);
bool observe_world_object(std::uint64_t,bool open,bool locked);
std::optional<WorldObject> world_object(std::uint64_t);
bool request_world(std::uint64_t,ObjectAction);
bool observe_contents(std::uint64_t,const std::vector<SectionCount>&);
std::optional<ContentsSnapshot> container_contents(std::uint64_t);
bool native_inventory_enabled() noexcept;
void note_ownership(std::uint16_t local) noexcept;
void retire_native_item(std::uint16_t local) noexcept;
std::vector<std::uint16_t> native_item_candidates();
void observe_native_item(std::uint16_t local,std::uint64_t identity,std::uint64_t section,NativeLocation,std::uint16_t condition,const std::array<std::int32_t,3>& position);
std::vector<NativeItem> native_item_snapshots();
std::optional<NativeItem> native_item(std::uint64_t token);
// Bounded, read-only host campaign snapshots. No native object IDs on the wire.
std::uint64_t campaign_level() noexcept;
bool publish_agent_scan(bool complete,agent_roster::List rows);
bool capture_checkpoint_native_scene() noexcept;
void publish_checkpoint_native_scene(bool complete,const std::map<std::uint64_t,std::uint64_t>& models,
    const std::optional<npc_scene::HostActor>& host,const std::vector<visual_overlay::Row>& actions={},
    const remote_live_scene::NativeDeathSamples& dying={},const corpse_pose::Rows& corpses={},
        const party_gait::HostAnimation& host_animation={},const party_gadget::Host& host_gadgets={},
        const native_npc_identity::Communities& communities={});
bool capture_checkpoint_native_death() noexcept;
std::vector<corpse_pose::Position> checkpoint_native_death_interests();
bool capture_checkpoint_native_scene_details() noexcept;
std::vector<corpse_pose::Position> checkpoint_native_scene_interests();
bool capture_npc_models() noexcept;
void publish_npc_models(const std::map<std::uint64_t,std::uint64_t>& models);
void publish_npc_camera(std::optional<npc_scene::Camera>);
bool capture_npc_host() noexcept;
void publish_npc_host(std::optional<npc_scene::HostActor>);
bool capture_visual_overlay() noexcept;
void publish_visual_overlay(std::vector<visual_overlay::Row>);
bool capture_native_npc_perception() noexcept;
void publish_native_npc_perception(std::uint32_t world,const native_npc_perception::HostRows&);
bool capture_native_combat() noexcept;
void publish_native_managed_combat(const std::vector<native_combat::ManagedSample>&);
bool capture_native_combat_shots() noexcept;
bool record_native_combat_shot(std::uint32_t world,const native_combat::Row& actual);
bool capture_corpse_scene() noexcept;
std::vector<corpse_pose::Position> corpse_scene_interests();
void publish_corpse_scene(corpse_pose::Rows);
bool capture_checkpoint_native_artifacts() noexcept;
std::vector<corpse_pose::Position> checkpoint_native_artifact_interests();
void publish_checkpoint_native_artifacts(bool complete,const native_world_props::Rows&,const native_world_props::VisibleIds&);
bool capture_native_world_props() noexcept;
std::vector<corpse_pose::Position> world_props_interests();
void publish_native_world_props(bool complete,native_world_props::Rows rows,native_world_props::VisibleIds visible);
bool agent_scan_verified();
bool observe_agent(const AgentState& state);
bool observe_quest(const QuestState& state);
bool observe_journal(JournalBook);
JournalPtr journal();
std::vector<AgentState> agent_snapshots();
std::vector<AgentState> agent_presentations();
std::vector<QuestState> quest_snapshots();
void stop() noexcept;
}
