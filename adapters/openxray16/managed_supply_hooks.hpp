#pragma once
#include "managed_supply_checkpoint.hpp"
#include "managed_supply_debit.hpp"
#include "managed_world_drop.hpp"
#include "managed_pm_reload.hpp"
#include "managed_pm_hand.hpp"
#include "managed_echo_active.hpp"
#include "oxrmp/observer_control.hpp"
#include "guest_story_scope.hpp"
class CGameObject;
namespace oxrmp::managed_supply::armor_wear {class Receipt;}
namespace oxrmp::pending_inventory {
using ManagedView=std::function<std::optional<personal::State>(const guest_story::Scope*)>;
bool bind_managed_view(lifetime::Mark,const guest_story::Scope&,ManagedView) noexcept;
// Independent actual StockRuck incarnation, bound next to the exact native
// view; a different lane may never borrow this mark for retirement.
bool bind_managed_bag(lifetime::Mark owner,lifetime::Mark bag) noexcept;
// Native deferred private treatment only: exact current role and bag
// custody before its new owner-step motion publication. No nested readback
// callback, gameplay permission, new enrollment or inventory mutation.
bool managed_medicine_custody_current(const guest_story::Scope&,lifetime::Mark owner,lifetime::Mark bag) noexcept;
using ReloadOutcome=managed_supply::reload::Outcome;
using ReloadApply=std::function<ReloadOutcome(const guest_story::Scope&,const personal::State&)>;
// Exact internal host-owner provider only. No OV11 capability or input/menu
// command is advertised by its existence. Native action dispatch still needs
// a separately current authoritative role and appropriate equipment state.
bool bind_managed_reload(lifetime::Mark,ReloadApply) noexcept;
bool managed_reload_pm_available(const guest_story::Scope&) noexcept;
ReloadOutcome managed_reload_pm(const guest_story::Scope&) noexcept;
// Bound provider availability is distinct from whether a particular action
// currently has something to do (full magazine, already held, no reserve).
bool managed_reload_pm_provider_available(const guest_story::Scope&) noexcept;
using HandOutcome=managed_supply::hand::Outcome;
using HandApply=std::function<HandOutcome(const guest_story::Scope&,const personal::State&,bool equip)>;
bool bind_managed_hand(lifetime::Mark,HandApply) noexcept;
bool managed_pm_hand_provider_available(const guest_story::Scope&) noexcept;
bool managed_pm_hand_available(const guest_story::Scope&,bool equip) noexcept;
HandOutcome managed_pm_hand(const guest_story::Scope&,bool equip) noexcept;
using EchoReady=std::function<bool(const guest_story::Scope&,const personal::State&,bool)>;
bool bind_managed_echo_active(lifetime::Mark,HandApply,EchoReady) noexcept;
bool managed_echo_active_available(const guest_story::Scope&,bool) noexcept;
HandOutcome managed_echo_active(const guest_story::Scope&,bool) noexcept;
// Read-only temporary native worn checkpoint round-trip, not durable save
// approval or permission to restore/equip a decoded state.
bool audit_managed_worn_checkpoint(const guest_story::Scope&,lifetime::Mark owner,lifetime::Mark bag,
    const personal::State& passive,const personal::State& worn) noexcept;
bool managed_jacket_activation_source(const guest_story::Scope&,lifetime::Mark owner,lifetime::Mark bag,const personal::State&,bool equip) noexcept;
using JacketApply=std::function<HandOutcome()>;
bool managed_worn_pm_source(const guest_story::Scope&,lifetime::Mark owner,lifetime::Mark bag,const personal::State&) noexcept;
HandOutcome activate_managed_worn_pm(const guest_story::Scope&,lifetime::Mark owner,lifetime::Mark bag,const personal::State&,bool equip,const JacketApply&) noexcept;
HandOutcome activate_managed_jacket(const guest_story::Scope&,lifetime::Mark owner,lifetime::Mark bag,const personal::State&,bool equip,const JacketApply&) noexcept;
// Actual one-shot owned stock ConditionHit receipt on a worn native child.
bool managed_jacket_damage_source(const guest_story::Scope&,lifetime::Mark,const personal::State&) noexcept;
bool settle_managed_jacket_damage(const guest_story::Scope&,lifetime::Mark,const personal::State& before,const personal::State& after,
    managed_supply::armor_wear::Receipt&) noexcept;
// Trusted managed owner dispatch only, after uncertain FINAL local stock
// equipment readback. Never called for ACK/receipt loss or a stale request.
bool managed_equipment_postcondition_fault(const guest_story::Scope&,lifetime::Mark) noexcept;


using DebitPlan=managed_supply::debit::Plan;
using DebitRead=std::function<std::optional<DebitPlan>(const guest_story::Scope&,const personal::State&,personal::Kind,std::uint16_t)>;
using DebitApply=std::function<bool(const guest_story::Scope&,const DebitPlan&)>;
// Only a matched native owner may install this alongside the same actual
// custody view. A plan is read-only. Commit is private to the typed stock
// effect window, after the separately proved original consuming action.
bool bind_managed_debit(lifetime::Mark,DebitRead,DebitApply) noexcept;
std::optional<DebitPlan> managed_debit_plan(const guest_story::Scope&,const personal::State&,personal::Kind,std::uint16_t) noexcept;
bool managed_debit_commit(const guest_story::Scope&,const DebitPlan&) noexcept;
using WorldPromotion=managed_supply::world_drop::Promotion;
using WorldBegin=std::function<std::optional<WorldPromotion>(const guest_story::Scope&,const personal::State&,personal::Kind)>;
using WorldPoll=std::function<managed_supply::world_drop::Status(const guest_story::Scope&,const managed_supply::world_drop::Key&)>;
bool bind_managed_world_drop(lifetime::Mark,WorldBegin,WorldPoll) noexcept;
// Only the managed typed host action owner calls these with an exact current
// role/body ACK. Begin consumes at most one known medkit into the real ALife
// registry; pending MUST NOT be sent as applied or replayed as a new request.
managed_supply::world_drop::Outcome begin_managed_world_drop(const guest_story::Scope&,personal::Kind kind=personal::Kind::medkit) noexcept;
managed_supply::world_drop::Outcome poll_managed_world_drop(const guest_story::Scope&) noexcept;
bool managed_world_postcondition_fault(const guest_story::Scope&,lifetime::Mark) noexcept;
bool managed_world_drop_blocked() noexcept; // both pending world custody actions
// Exact receiver-only query, never blanket release of shared writer fences.
bool managed_discharge_custody_current(const lifetime::Mark& transaction) noexcept;
using PickupKey=managed_supply::world_pickup::Key;
using DropKey=managed_supply::world_drop::Key;
// Exact already-begun ordinary supply transfer tickets; no access to a
// different guest's journal, gear or NPC handoff. Box identity is retained.
std::optional<PickupKey> managed_guest_ground_pickup_ticket(const guest_story::Scope&,lifetime::Mark owner,lifetime::Mark bag,personal::Kind,bool box=false) noexcept;
managed_supply::world_drop::Outcome poll_managed_ground_pickup(const guest_story::Scope&,lifetime::Mark owner,const PickupKey&) noexcept;
std::optional<DropKey> managed_guest_ground_drop_ticket(const guest_story::Scope&,lifetime::Mark owner,lifetime::Mark bag,personal::Kind) noexcept;
managed_supply::world_drop::Outcome poll_managed_ground_drop(const guest_story::Scope&,lifetime::Mark owner,const DropKey&) noexcept;
bool managed_world_ordinary_drop_available(const guest_story::Scope&,personal::Kind) noexcept;
using PickupBegin=std::function<std::optional<PickupKey>(const guest_story::Scope&,const personal::State&,personal::Kind,bool box)>;
using PickupPoll=std::function<managed_supply::world_drop::Status(const guest_story::Scope&,const PickupKey&,const personal::State&)>;
bool bind_managed_world_pickup(lifetime::Mark,PickupBegin,PickupPoll) noexcept;
bool managed_world_pickup_available(const guest_story::Scope&) noexcept;
bool managed_world_jacket_available(const guest_story::Scope&) noexcept;
bool managed_world_echo_available(const guest_story::Scope&) noexcept;
bool managed_world_medusa_available(const guest_story::Scope&) noexcept;
bool managed_world_echo_drop_available(const guest_story::Scope&) noexcept;
bool managed_world_jacket_drop_available(const guest_story::Scope&) noexcept;
managed_supply::world_drop::Outcome begin_managed_world_pickup(const guest_story::Scope&,personal::Kind kind=personal::Kind::medkit) noexcept;
bool managed_world_bandage_available(const guest_story::Scope&) noexcept;
// Native provider only. Future independent typed transport must negotiate it.
bool managed_world_antirad_available(const guest_story::Scope&) noexcept;
bool managed_world_food_available(const guest_story::Scope&,personal::Kind) noexcept;
bool managed_world_box_available(const guest_story::Scope&) noexcept;
managed_supply::world_drop::Outcome begin_managed_box_pickup(const guest_story::Scope&,personal::Kind) noexcept;
using NpcHandoffReceipt=managed_supply::npc_handoff::Receipt;
using NpcHandoffOutcome=managed_supply::npc_handoff::Outcome;
using NpcHandoffPending=managed_supply::npc_handoff::Pending;
using NpcBegin=std::function<std::optional<NpcHandoffPending>(const guest_story::Scope&,CGameObject&,const DebitPlan&)>;
using NpcPoll=std::function<managed_supply::world_drop::Status(const guest_story::Scope&,CGameObject&,const managed_supply::npc_handoff::Ticket&,const managed_supply::world_drop::Key&)>;
bool bind_managed_npc_handoff(lifetime::Mark,NpcBegin,NpcPoll) noexcept;
bool managed_npc_handoff_available(const guest_story::Scope&) noexcept;
NpcHandoffOutcome managed_npc_handoff_begin(const guest_story::Scope&,CGameObject&,const DebitPlan&) noexcept;
NpcHandoffOutcome managed_npc_handoff_poll(const guest_story::Scope&,CGameObject&) noexcept;
// Rewarded wallet is readback-only, supplied solely after the typed Gate
// committed the same exact original delivery+canonical task+actual credit.
// A normal claim/poll still requires the unchanged pre-reward wallet.
bool managed_npc_handoff_finish(const guest_story::Scope&,CGameObject&,const NpcHandoffReceipt&,bool canonical_committed,
    std::optional<std::uint32_t> rewarded_wallet={}) noexcept;
void managed_npc_handoff_abort() noexcept;


// Read-only actual host custody. Only an independently current acknowledged motion scope
// can request a predicate view. It is not a debit, gift or action capability.
std::optional<personal::State> sample_managed(const guest_story::Scope&) noexcept;
bool managed_requested() noexcept;
#define OXRMP_MANAGED_ADMISSION_READY_PRESENT 1
// Read-only exact local binding / actual stock / durable group staging gate.
bool managed_admission_ready(const observer_control::Lease&,const personal::Binding&) noexcept;
std::optional<personal::StarterKit> managed_first_kit() noexcept; // explicit local first mode only
std::optional<personal::State> acquire_managed(const observer_control::Lease&,const personal::Binding&,lifetime::Mark,const Witness& first_equipment_ready={}) noexcept;
// Native StockRuck must be completely installed and its independently
// captured state must equal the first durable group before recovery arms.
bool managed_first_pending(lifetime::Mark) noexcept;
bool confirm_managed_first(lifetime::Mark,const personal::State&) noexcept;
bool managed_survival_bound(lifetime::Mark,const std::optional<managed_survival::Snapshot>&) noexcept;
// Full native checkpoint preflight, not a gameplay action: the Registry
// supplies one actual owner's full StockRuck/condition readback after life
// sampling. Recheck the immutable prior group before retiring that owner.
bool checkpoint_managed(const observer_control::Lease&,const personal::Binding&,lifetime::Mark,const personal::State&) noexcept;
void abandon_managed(lifetime::Mark) noexcept;
bool retire_managed(lifetime::Mark,const personal::State&) noexcept;
}
