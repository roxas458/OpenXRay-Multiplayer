#pragma once
#include "host_save_baseline.hpp"
#include "dropin_local_package.hpp"
#include "save_world_witness.hpp"
#include "pending_inventory_startup.hpp"
#include "managed_guest_attribution.hpp"
class NET_Packet;
namespace oxrmp::host_only_rollback {class ManagedEdge;class ManagedLife;}
namespace oxrmp::lifetime {class Mark;}
namespace oxrmp::observer_control {class Lease;}
namespace oxrmp::party_rollback {
// Distinguishes our main-thread deferred event from every ordinary/solo QuickLoad.
constexpr std::uint64_t tag=UINT64_C(0x4f58524d00000000);
// Separate owner-thread event namespace: never a rescue receipt or an ordinary load.
constexpr std::uint64_t observer_tag=UINT64_C(0x4f58524f00000000);
constexpr std::uint64_t tag_mask=UINT64_C(0xffffffff00000000);
inline bool observer_ticket(std::uint64_t t)noexcept{return (t&tag_mask)==observer_tag;}
inline bool tagged(std::uint64_t t)noexcept{return (t&tag_mask)==tag||observer_ticket(t);}
bool host_recovery_key() noexcept;
bool host_pinned_required() noexcept;
// Local stock selector, direct server path and pre-teardown QuickLoad gate.
// A true request result means the normal local command was consumed/refused.
bool manual_remote_load_requested(const char* local_slot) noexcept;
bool manual_remote_load_server_blocked() noexcept;
bool manual_remote_load_event(const char* local_slot,std::uint64_t event) noexcept;
bool manual_remote_cross_event(const char* local_slot,std::uint64_t event) noexcept;
bool manual_remote_load_stock_allowed(const char* slot,std::uint32_t sender) noexcept;
bool manual_remote_load_ignore_cancelled_reply(const char* slot) noexcept;
bool manual_remote_load_client_expected(const char* slot) noexcept;
bool manual_remote_load_cross_departing(const char* slot,const char* level,const char* options) noexcept;
bool manual_remote_load_native_allowed() noexcept;
bool host_pinned_load_input_ok() noexcept;
// Untagged local stock QuickLoad only; no network request and no new player.
void manual_load_requested(const char* local_slot) noexcept;
void manual_load_event_ended() noexcept;
// Cross-map local console request must synchronously pass the actual stock
// single-player server before the stock reconnect can carry any receipt.
std::uint64_t manual_cross_load_requested(const char* slot) noexcept;
void manual_cross_load_accepted(const char* slot,std::uint32_t sender) noexcept;
void manual_cross_load_dispatched(std::uint64_t tag) noexcept;
void manual_cross_load_departing(const char* slot,const char* level,const char* server_options) noexcept;
void manual_cross_load_cancel() noexcept;
void manual_cross_scene_birth(std::uint64_t birth) noexcept;
void manual_cross_scene_teardown(std::uint64_t birth,bool retiring) noexcept;
void manual_cross_load_returned(const void* scene) noexcept;

std::optional<personal_checkpoint_native::Capture> manual_rejoin_capture() noexcept;

// Called synchronously on the host's confirmed native edge. Does not close
// the Registry or defer a stock event while its owner frame is on the stack.
void managed_death(host_only_rollback::ManagedEdge&) noexcept;
// Exact still-owned native condition failed to produce a verifiable edge.
// This freezes only that live campaign; no fake death or automatic load.
void managed_condition_fault(std::uint64_t epoch,std::uint64_t level,std::uint32_t world,personal::Guid campaign,const party_profile::World&) noexcept;
// Actual stock receiver only, after independently verified native target and
// private weapon custody. No input packet or detached hit probe may call this.
// Already armed previous exact native common image AND immutable personal
// group only. No target/RNG, disk rehash, new enrollment or action permission.
bool managed_attribution_ready(const personal::Binding&,const observer_control::Lease&) noexcept;
std::optional<managed_guest_attribution::Attempt> managed_attribution_begin(const personal::Binding&,const observer_control::Lease&,const managed_guest_attribution::Source&,const managed_guest_attribution::Target&,float actual_before) noexcept;
std::optional<managed_guest_attribution::Receipt> managed_attribution_commit(managed_guest_attribution::Attempt&,const managed_guest_attribution::Source&,const managed_guest_attribution::Target&,float actual_after,bool actual_alive,const managed_guest_attribution::NativeDeathWitness* native_death=nullptr) noexcept;
// Only the actual paid CBulletManager flight's synchronous later impact.
// This separate lane must not reuse expired source gear custody.
std::optional<managed_guest_attribution::Attempt> managed_attribution_begin_flight(const personal::Binding&,const observer_control::Lease&,const managed_guest_attribution::Source&,const managed_guest_attribution::Target&,float actual_before) noexcept;
std::optional<managed_guest_attribution::Receipt> managed_attribution_commit_flight(managed_guest_attribution::Attempt&,const managed_guest_attribution::Source&,const managed_guest_attribution::Target&,float actual_after,bool actual_alive,const managed_guest_attribution::NativeDeathWitness* native_death=nullptr) noexcept;
void managed_attribution_fault(managed_guest_attribution::Attempt&) noexcept;
bool managed_attribution_cancel(managed_guest_attribution::Attempt&) noexcept; // only verified unused pre-mutation reservation
void managed_attribution_postcommit_fault(const managed_guest_attribution::Receipt&,const managed_guest_attribution::Source&) noexcept;
// Exact original ALife writer only; nullopt denies shared publication,
// empty bytes leave prior untouched stock save layout unchanged.
std::optional<managed_guest_attribution::Bytes> managed_attribution_for_write(const std::optional<dropin_lineage::Payload>& lineage) noexcept;
// An actual claimed local scripted effect could not be verified. Preserve
// the prior immutable shared checkpoint; never manufacture a death edge.
void managed_emission_fault(std::uint64_t epoch,std::uint64_t level,std::uint32_t world) noexcept;
// Only the confirmed stock ALife load and successful new-game hooks.
void managed_emission_native_history_loaded() noexcept;
void managed_presence(const host_only_rollback::ManagedLife&,const lifetime::Mark&) noexcept;
// Not a general re-arm API: only the immediately sealed first enrollment
// can confirm a pristine writer reservation in its unchanged native scope.
bool managed_first_enrolled(const bootstrap::BaselineId&,pending_inventory::FirstEnrollment&) noexcept;
// Exact pre-body durable gate only; unlike gameplay readiness this does not
// require a managed role ACK or admit a socket as stock Ready.
bool managed_enrollment_ready(const personal::Binding&,const observer_control::Lease&,bool pristine_first) noexcept;
// Local capture/staging interface. Only the metadata leaves this component.
bool watch_host_baseline() noexcept;
save_world_witness::Scope host_writer_scope() noexcept;
// Native owner-frame continuity only; the arrival witness independently
// verifies both actual story owner and target graph. Never a save permit.
bool arrival_owner_frame() noexcept;
// Single owner-thread snapshot for callers needing both immutable facts.
struct HostPackageProof { dropin_local::Manifest package; save_world_witness::Proof proof; };
std::optional<HostPackageProof> host_package_proof() noexcept;
// Immutable active stock source continuity during ordinary NPC dialogue; never write/admit.
// A caller already bound to a concrete protected directory may require
// that exact path in this proof; it is compared against the actual fresh
// disk resolution, never used as an alternative source.
std::optional<HostPackageProof> host_live_package_proof(const std::filesystem::path* expected_directory=nullptr) noexcept;
// Read-only idle listener retirement witness. Revalidate actual native
// owner/lineage/base immediately, but do not grant any disk or admission
// authority; the exact protected proof above remains mandatory.
bool host_live_package_memory_current(const dropin_local::Manifest&,const std::filesystem::path&) noexcept;
bool host_source_admission_idle() noexcept;
// A lost transport listener, NOT a stock write/load/travel. Capture actual
// native reader history before retiring the exact old owner, then verify the
// complete independent detached member values before reopening the same
// immutable baseline on a fresh listener. Neither call grants a role.
std::optional<pending_inventory::ReaderWorld> host_listener_outage_reader(const dropin_local::Manifest&) noexcept;
bool host_listener_reopen_current(const dropin_local::Manifest&,pending_inventory::ReaderWorld,
    const std::vector<personal::Guid>& approved) noexcept;
// Real route inverse cancelled before native callback/writer, independently
// re-proven at fresh listener open. No destination or gameplay permit.
bool host_cancelled_route_pending(const dropin_local::Manifest&) noexcept;
bool host_cancelled_route_reopen_current(const dropin_local::Manifest&,const std::vector<personal::Guid>& approved) noexcept;
void forget_cancelled_remote_route() noexcept;

std::optional<save_world_witness::Proof> host_world_proof() noexcept;
// Actual native loaded-save receipt, not a local candidate file assertion.
std::optional<pending_inventory::LoadedCheckpoint> host_loaded_checkpoint() noexcept;
// One actual local stock packet save stack: audit all remote native private
// owners before retirement and retain the independent group until publication.
bool begin_remote_stock_save(NET_Packet&,std::uint32_t sender) noexcept;
void end_remote_stock_save(NET_Packet&) noexcept;
bool stock_save_feedback(const char* exact_slot) noexcept;
bool prepare_remote_host_save(NET_Packet&) noexcept;
void try_deferred_stock_save() noexcept;
void finish_remote_host_save() noexcept;
constexpr std::uint32_t packet_writer_chunk=0x5350584fu;
std::optional<std::array<std::uint8_t,32>> packet_writer_marker() noexcept;
// Checked local owner-frame supplemental new member writer (not a packet).
void try_remote_late_enrollment() noexcept;
constexpr std::uint32_t late_writer_chunk=0x4e4c584fu;
std::optional<std::array<std::uint8_t,24>> late_writer_marker() noexcept;
void host_save_started() noexcept;
void host_save_failed() noexcept;
bool enter_rejoin_writer(const char* local_slot) noexcept;
// In-flight typed stock effects and the exact native managed life preflight
// must allow a stock write/route BEFORE the native owner can be retired.
// This is separate from the general gameplay action gate.
bool native_write_blocked() noexcept;
bool native_travel_preflight_blocked() noexcept;
// The actual local native client that controls canonical actor zero initiated this stock route.
bool stock_party_route_sender(std::uint32_t sender) noexcept;
// Read-only preflight for the actual original sleep dialog while its own
// transient sleep_active flag is necessarily present. All other native
// write/condition fences still apply. Never a stock writer authorization.
bool native_sleep_preflight_blocked() noexcept;
bool native_remote_sleep_preflight_blocked() noexcept;
// Actual public stock custody proof for a shared writer or departure.
bool native_custody_clear() noexcept;
std::optional<dropin_lineage::Payload> local_lineage_for_write(bool may_enroll) noexcept;
void local_lineage_loaded(const void* p,std::size_t n,bool exact_registry) noexcept;
void reject_native_create_fallback() noexcept;
bool reject_native_continue_fallback() noexcept;
void local_lineage_new_game() noexcept;
void local_lineage_new_game_completed() noexcept;
bool first_host_writer_entered() noexcept;
// Read-only local package owner namespace. Ordinary launcherless menu
// hosts export a real stock checkpoint without enabling local guest fixtures.
bool menu_host_package_requested() noexcept;
bool host_package_requested() noexcept;
// Exact native reader/marker continuity, not an ordinary guest admission.
bool menu_host_marked() noexcept;
// Actual native owner-frame durable session reservation for a marked campaign.
bool prepare_menu_host_epoch(const party_profile::World&,const char* level) noexcept;
void release_menu_host_epoch() noexcept;
bool requires_loaded_roster(const void*,std::size_t) noexcept;
bool preserve_marked_lineage() noexcept;
std::filesystem::path host_package_directory() noexcept;
std::optional<dropin_local::Manifest> host_local_package() noexcept;
std::optional<host_save_baseline::Metadata> host_baseline() noexcept;
void saved_bytes(const char* local_slot,bool exclusive,const std::uint32_t* header,const void* compressed,std::size_t count,
    const std::optional<host_save_baseline::SourceFacts>& baseline) noexcept;
bool authorize(const char* local_slot,std::uint64_t ticket);
party_disk::Pinned loading(const char* local_slot) noexcept;
bool recovery_image(const char* slot,const void* bytes,std::size_t n,bool tagged) noexcept;
void loaded(const char* slot,const party_disk::Pinned& bytes,bool recovery_match) noexcept;
void event_ended(std::uint64_t ticket) noexcept;
void host_save_completed();
void tick();
void reset() noexcept;
bool begin_travel(bool remote_carry=false);
bool blocks_travel() noexcept;
bool awaiting_actor() noexcept;
bool recovery_required() noexcept;
bool actions_blocked() noexcept;
bool loot_snapshot_only() noexcept;
}
