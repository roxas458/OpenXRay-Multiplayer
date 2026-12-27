#pragma once
#include "personal_currency_ledger.hpp"
#include "live_inventory_native.hpp"
#include "typed_stock_quest.hpp"
namespace oxrmp::stock_script_shape{struct Plan;}
namespace oxrmp::personal_currency::native {
using Ticket=guest_story::Book::Ticket;
using Proof=guest_story::Book::Witness;
// Native scene owner supplies the exact current contact incarnation. IDs and
// pointer cookies are never derived from peer item/quest/action packets.
struct NpcAnchor {std::uint32_t story{};const void* object{};const void* entity{};lifetime::Mark birth;};
struct Intent {Context context;Change change;NpcAnchor npc;};
using Witness=std::function<bool(const guest_story::Scope&,const Intent&,const live_inventory::Source&)>;
// A native guest balance is not a quest award until canonical actor0 + actual
// frontend receive independently confirm it. A committed/fenced provider vetoes
// further shared save/travel; no reset merely because a peer disconnects.
bool checkpoint_blocked()noexcept;
// Read-only actual admitted member's finite wallet; no current/peer-supplied
// amount, no actor0 substitution, no write or transaction authority.
std::optional<std::uint32_t> managed_wallet(const Ticket&,const Proof&,const guest_story::Scope&,const personal::State&)noexcept;
// Remote-only readback provided by a synchronous exact Registry owner. It
// is not registered as a money mint/transfer/debit provider.
using WalletRead=std::function<std::optional<personal::State>(const guest_story::Scope&)>;
std::optional<std::uint32_t> managed_wallet_observed(const Ticket&,const Proof&,const guest_story::Scope&,
    const personal::State&,const WalletRead&)noexcept;
// Separate exact native wallet-only provider. Read must independently
// prove a quiescent actual remote owner+Handoff before AND after the sole
// stock-derived finite money change. The caller owns the canonical Gate;
// no player-selected amount/NPC, arbitrary callback or physical handoff.
bool managed_observed_wallet_available(const Ticket&,const Proof&,const guest_story::Scope&,const typed_stock_quest::Scope&,
    const personal::State&,const std::optional<typed_stock_quest::NpcBalance>&,const typed_stock_quest::MintReward&,const WalletRead&)noexcept;
bool managed_observed_wallet_reward(const Ticket&,const Proof&,const guest_story::Scope&,const typed_stock_quest::Scope&,
    const personal::State&,const std::optional<typed_stock_quest::NpcBalance>&,const typed_stock_quest::MintReward&,const WalletRead&)noexcept;
// Restricted host-only direct mint for a currently managed member. Unlike
// Owner's old stock-role ledger, there is no stock ingress or GE_MONEY.
// Typed quest caller verifies canonical stock completion before the write.
bool managed_mint_available(const Ticket&,const Proof&,const guest_story::Scope&,const personal::State&,std::uint32_t)noexcept;
bool managed_mint_reward(const Ticket&,const Proof&,const guest_story::Scope&,const personal::State&,std::uint32_t)noexcept;
// Actual finite NPC stock balance, scoped to this already verified
// conversation contact. Transfer moves both owners' native mirrors; it
// cannot fall back to mint when either counterparty is stale or insolvent.
std::optional<typed_stock_quest::NpcBalance> managed_npc_balance(const Ticket&,const Proof&,const guest_story::Scope&,const typed_stock_quest::Scope&)noexcept;
bool managed_transfer_available(const Ticket&,const Proof&,const guest_story::Scope&,const typed_stock_quest::Scope&,
    const personal::State&,const typed_stock_quest::NpcBalance&,std::uint32_t,bool to_contact)noexcept;
bool managed_transfer_reward(const Ticket&,const Proof&,const guest_story::Scope&,const typed_stock_quest::Scope&,
    const personal::State&,const typed_stock_quest::NpcBalance&,std::uint32_t,bool to_contact)noexcept;

class Owner final{
    struct Impl;std::unique_ptr<Impl> p_;
    explicit Owner(std::unique_ptr<Impl>);
public:
    ~Owner();Owner(const Owner&)=delete;Owner& operator=(const Owner&)=delete;
    // Already-restored and independently live stock role only. Restored source
    // must contain a known balance; no initialization from constructor zero.
    static std::unique_ptr<Owner> restore(const Ticket&,Proof,live_inventory::Map,
        const personal::Store&,personal::CheckpointKey,const Proof& exact_checkpoint,const Proof& restored_frontend)noexcept;
    // Plan from the currently loaded exact stock action classifier only.
    // Present classifier understands member minted reward / canonical NPC
    // paying the member. Item and unknown effects remain blocked.
    std::optional<Ledger::Receipt> commit(Context,const stock_script_shape::Plan&,NpcAnchor,const Witness& frozen_metadata,
        const Witness& current_frontend)noexcept;
    // Caller proves exact canonical task/NPC postcondition and actual native
    // frontend amount, not a packet echo or a new conversation after reconnect.
    bool finish(std::uint64_t sequence,const Witness& canonical,const Witness& replica)noexcept;
    // Inverse only if exact same native owner fields and independent proof no
    // canonical/replica action occurred. Remain fenced even if inverse works.
    bool fail(std::uint64_t sequence,const Witness& no_other_commit)noexcept;
    std::optional<personal_checkpoint_native::Capture> stage_checkpoint(const personal::Store&,personal::CheckpointKey,
        const Proof& frozen_checkpoint,const Proof& current_frontend)noexcept;
};
}
