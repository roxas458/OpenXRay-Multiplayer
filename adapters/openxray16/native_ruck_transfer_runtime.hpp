#pragma once
#include "native_ruck_transfer.hpp"
#include "live_inventory_native.hpp"
namespace oxrmp::native_item_move::native {
// No active caller. Actual host admission must independently prove TWO
// distinct registered roles and retain exact actor/child lifetimes. Present
// one-role prepared/observer runtime cannot construct this owner.
using Ticket=guest_story::Book::Ticket;
using Proof=guest_story::Book::Witness;
using ReplicaProof=std::function<bool(const guest_story::Scope&,const live_inventory::Map&,const personal::State&)>;
using Reach=std::function<bool(const guest_story::Scope&,const guest_story::Scope&,const live_inventory::Child&)>;
class Pair final{
    struct Impl;std::unique_ptr<Impl> p_;
    explicit Pair(std::unique_ptr<Impl>);
public:
    ~Pair();Pair(const Pair&)=delete;Pair& operator=(const Pair&)=delete;
    // Exact prior complete two-member group plus actual restored native bags;
    // never grant starter, import unbound gear or truncate another member.
    static std::unique_ptr<Pair> restore(const Ticket&,Proof,live_inventory::Map,const Ticket&,Proof,live_inventory::Map,
        const personal::Store&,personal::CheckpointKey,const Proof& actual_checkpoint,const ReplicaProof& actual_restored_replicas)noexcept;
    // Host-only internal native child ID and one-use serial; never decoded
    // from a peer or substituted for the actual role/item/target witness.
    // Caller holds actual independent owner write freezes through the entire
    // transaction; failed postconditions keep the group fenced (even if the
    // inverse was exact), never partially release a side or publish it.
    Status apply(std::uint64_t serial,Op,bool from_first,std::uint16_t native_id,const Proof& frozen,const Reach&,const ReplicaProof& current_replicas)noexcept;
    // Host-only commit stays blocked until independently verified exact
    // native apply receipts from BOTH actual frontend owners. No production
    // transport/apply provider exists yet. A failed transfer cannot open
    // local mutation or common save by a mere client assertion.
    bool confirm_replicas(std::uint64_t serial,const Proof& frozen,const ReplicaProof&)noexcept;
    void fail_replicas(std::uint64_t serial)noexcept;
    std::optional<personal_checkpoint_native::Capture> stage_checkpoint(const personal::Store&,personal::CheckpointKey,const Proof& frozen_exact_checkpoint,const ReplicaProof& current_replicas)noexcept;
};
}
