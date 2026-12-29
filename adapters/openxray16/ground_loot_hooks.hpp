#pragma once
#include <cstdint>
#include <array>
#include "stock_plant_custody_native.hpp"
#include "stock_quest_pickup_native.hpp"
#include <optional>
#include <functional>
#include "oxrmp/local_lifetime.hpp"
class CGameObject;class CSE_Abstract;class IGameObject;class CActor;class CInventoryBox;class CInventoryItem;class CInventoryOwner;
#include "managed_world_drop.hpp"
#include "host_medkit_credit.hpp"
namespace oxrmp::ground_native {
// Notification after the real local actor successfully detached the item.
// Never initiate/replay an engine ownership or spawn event from a packet.
void owner_drop(std::uint16_t local) noexcept;
// Only after a real stock world drop has finished. The supplied non-owning
// birth must be owned by the independent world item, not by a client session.
std::optional<std::uint32_t> managed_drop(CGameObject&,CSE_Abstract&,lifetime::Mark independent_world_birth) noexcept;
// Resolves only previously admitted exact public stock ownership. No item or
// simulated counterpart is ever spawned, transferred or picked up here.
std::optional<std::uint16_t> managed_item(std::uint32_t token,const lifetime::Mark& independent_world_birth) noexcept;
bool managed_gone(std::uint32_t token,const lifetime::Mark& independent_world_birth) noexcept;
// A pending exact same-CSE world adoption may complete only after ordinary
// native online spawning and actual public mesh/token evidence.
bool ready_promoted(std::uint16_t local,personal::Kind kind=personal::Kind::medkit) noexcept;
std::optional<std::uint32_t> confirm_promoted(std::uint16_t local,const void* registry,const void* exact_cse,
    const lifetime::Mark& birth,const std::array<std::int32_t,3>& origin,personal::Kind kind=personal::Kind::medkit) noexcept;
// Separate original public se_eatable factory path. The source remains
// unusuable private escrow until the real unparented stock object exists.
struct CopDropBegin{managed_supply::world_drop::Status status=managed_supply::world_drop::Status::denied;std::optional<managed_supply::world_drop::Key> key;};
CopDropBegin begin_cop_drop(CActor&,lifetime::Mark bag,lifetime::Mark source,personal::Kind,std::uint32_t node,std::uint32_t graph)noexcept;
managed_supply::world_drop::Status poll_cop_drop(const managed_supply::world_drop::Key&)noexcept;
// Distinct retail factory birth for one exact passive pristine gear row.
bool cop_gear_drop_ready(const personal::Item&,bool full=false)noexcept;
CopDropBegin begin_cop_gear_drop(CActor&,lifetime::Mark bag,lifetime::Mark source,const personal::Item&,std::uint32_t node,std::uint32_t graph)noexcept;
managed_supply::world_drop::Status poll_cop_gear_drop(const managed_supply::world_drop::Key&,const personal::Item&)noexcept;
// Actual jacket promotion has its own existing native physical pose identity,
// never a token forged in the six-supply OV5 ground catalogue.
bool confirm_promoted_jacket(std::uint16_t local,const void* registry,const void* exact_cse,
    const lifetime::Mark& birth,const std::array<std::int32_t,3>& origin) noexcept;
bool confirm_promoted_echo(std::uint16_t local,const void* registry,const void* exact_cse,
    const lifetime::Mark& birth,const std::array<std::int32_t,3>& origin) noexcept;
// Read-only existing ordinary loose jacket source proof for OV13. The caller
// supplies the currently reborrowed host CSE, not a received identity. The
// result does not reserve a pickup or publish into the legacy supply catalogue.
bool visible_jacket(CGameObject&,const CSE_Abstract&) noexcept;
bool visible_echo(CGameObject&,const CSE_Abstract&) noexcept;
// Actual stock local-owner removal, followed by exact client destruction.
// Host original inventory context selection only. This is actual native
// source verification, not the old consent-only handoff preview.
std::optional<managed_supply::world_pickup::HostTransferItem> host_ruck_transfer_source(CInventoryItem&)noexcept;
std::optional<managed_supply::world_pickup::Key> begin_host_ruck_transfer(CInventoryItem&,CActor& recipient,lifetime::Mark bag,personal::Kind kind,std::optional<personal::OutfitSection> outfit,const std::optional<personal::Item>& weapon,const std::optional<personal::Item>& ammo)noexcept;
std::optional<managed_supply::world_pickup::Key> begin_pickup(CActor&,lifetime::Mark bag,personal::Kind kind=personal::Kind::medkit,
    const std::function<bool(const personal::Item&)>& weapon_preflight={},std::optional<personal::OutfitSection> outfit={},bool either_outfit=false) noexcept;
struct BoxOffer{
    const void* scene{};const void* server{};const void* registry{};
    managed_supply::world_pickup::Box box;
    std::vector<managed_supply::world_pickup::BoxChild> children;
    std::optional<managed_supply::world_pickup::HostRuck> corpse;
    bool same(const BoxOffer& other)const noexcept{return scene==other.scene&&server==other.server&&registry==other.registry&&
        managed_supply::world_pickup::same(box,other.box)&&children==other.children&&bool(corpse)==bool(other.corpse)&&
        (!corpse||managed_supply::world_pickup::same_host_ruck(*corpse,*other.corpse));}
};
// Actual eye ray and complete original native box roster. No peer can
// choose a stock object/box ID or manufacture this local witness.
std::optional<BoxOffer> box_offer(CActor&,bool include_corpses=false) noexcept;
std::optional<managed_supply::world_pickup::Key> begin_box_pickup(CActor&,lifetime::Mark bag,personal::Kind kind,const BoxOffer* prior=nullptr,std::optional<std::uint16_t> typed_choice={},
    const std::function<bool(const personal::Item&)>& typed_preflight={}) noexcept;
// Exact ordinary host box stays unavailable to host loot UI while a guest's
// own queued detach/destruction is in flight. All unrelated boxes unchanged.
bool managed_box_locked(const CInventoryBox*) noexcept;
bool managed_corpse_locked(const CInventoryOwner*) noexcept;
managed_supply::world_drop::Status poll_pickup(const managed_supply::world_pickup::Key&) noexcept;
// Exact native original NPC handoff. No independently addressed peer target.
std::optional<managed_supply::npc_handoff::Receiver> npc_receiver(CGameObject&,CActor&,personal::Kind kind,bool require_capacity=false) noexcept;
managed_supply::world_drop::Status poll_npc_handoff(const managed_supply::npc_handoff::Ticket&,const managed_supply::world_drop::Key&,CGameObject&,CActor&) noexcept;
managed_supply::npc_handoff::TakeDecision npc_handoff_client_take(CGameObject& npc,std::uint16_t id,CGameObject* item,std::uint16_t event) noexcept;
bool npc_handoff_skip_unlinked_reject(CGameObject& npc,std::uint16_t id,IGameObject* item,std::uint16_t event) noexcept;
void gone(std::uint16_t local) noexcept;
// Stock owner-thread lifecycle. Never call around a synthetic local proxy.
void stock_parent_changing(CGameObject&,IGameObject* target,bool just_before_destroy=false) noexcept;
void stock_destroying(CGameObject&) noexcept;
// Actual native InventoryOwner::OnItemTake callback observation for the
// single exact guest→actor0 stock factory transfer. No callback invoked or skipped.
// Only the pending already-bound new public gear gift may request stock
// strict ruck placement before the original Take. Every other event is
// unchanged, including stock trading, normal pickup and actor equipment.
void stock_host_credit_place_ruck(CActor&,CGameObject&) noexcept;
void stock_host_credit_take_before(CGameObject&,CInventoryItem&) noexcept;
void stock_host_credit_take_after(CGameObject&,CInventoryItem&) noexcept;
// Saving a native world and private bags must not cross a queued ownership
// transition. This only seals a shared checkpoint, not a local stock save.
bool checkpoint_clear() noexcept;
void reset_stock_world() noexcept;
}
