#pragma once
#include "native_guest_transport_gate.hpp"
#include "managed_guest_party.hpp"
#include "oxrmp/observer_action.hpp"
#include "oxrmp/native_party_sleep.hpp"
#include <vector>
namespace oxrmp {class Endpoint; namespace checkpoint_transfer {class NativeRequest;}}
namespace oxrmp::native {
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
// Only the explicitly built full-engine fixture can borrow the bridge's live
// Endpoint for a locally owned native preparation Registry. No shipping game,
// menu, launcher or packet creates that Registry or calls this API. The matched
// direct-single runtime fixture attaches the separate stock lifecycle Gate.
struct PreparedTransportBorrow {
    Endpoint* endpoint;std::uint64_t epoch;
    observer_control::Lease lease;personal::Binding member;
    native_guest_transport::Fence::Ticket ticket;
};
struct PreparedParticipant {observer_control::Lease lease;personal::Binding member;};
struct PreparedPartyMember {managed_guest_party::Roster roster;personal::Binding member;};
// Nominations come only from actual current native Body feedback and locally
// provisioned exact member bindings. A single exclusive owner borrows the
// Endpoint for its protected Registry; no individual lease owns the borrow.
std::optional<PreparedTransportBorrow> acquire_prepared_guest_transport(const std::vector<observer_control::Lease>&,
    lifetime::Mark owner,void* context,native_guest_transport::Fence::Retire) noexcept;
// Separate exact authenticated remote origin. The actual existing Book lease
// must already own a stock pending Body; no legacy local pairing is enabled.
std::optional<PreparedTransportBorrow> acquire_remote_prepared_guest_transport(const checkpoint_transfer::NativeRequest&,
    const observer_control::Lease&,const lifetime::Mark& writer_source,lifetime::Mark registry_owner,
    void* context,native_guest_transport::Fence::Retire) noexcept;
// A later exact member may join or leave without replacing the exclusive
// Registry borrow. A complete empty result means no current nominations;
// nullopt means ambiguous/invalid ownership and must fail closed.
std::optional<std::vector<PreparedParticipant>> sync_prepared_guest_transport(const native_guest_transport::Fence::Ticket&,
    const lifetime::Mark&,const std::vector<observer_control::Lease>&) noexcept;
// Release only AFTER the actual native Registry is closed and gone. The
// independent borrow owner mark must still be live; no stale callbacks.
bool release_prepared_guest_transport(const native_guest_transport::Fence::Ticket&,const lifetime::Mark&) noexcept;
std::optional<personal::Binding> current_prepared_guest_transport(const native_guest_transport::Fence::Ticket&,
    const lifetime::Mark&,const observer_control::Lease&) noexcept;
// Exact configured full party plus current paired local member of this
// protected Registry borrow. This does not claim gameplay/ACK or durable
// group enrollment; those proof gates remain with Registry and recovery.
std::optional<PreparedPartyMember> current_prepared_guest_party(const native_guest_transport::Fence::Ticket&,
    const lifetime::Mark&,const observer_control::Lease&) noexcept;
// Negative-only resolution of the EXACT old sleep ticket. Unlike a new
// gameplay permission this cannot require a current solved pose or ACK.
// True means the old ballot is no longer active (or its Endpoint is gone).
bool cancel_native_sleep_vote(const observer_control::Lease&,std::uint64_t session,std::uint64_t ticket) noexcept;
// Read-only exact existing ballot view for the original host sleep dialog.
// A missing/old lease is not an implicit pending or affirmative vote.
std::optional<native_party_sleep::Vote> observe_native_sleep_vote(const observer_control::Lease&,std::uint64_t session,std::uint64_t ticket) noexcept;
#endif
}
