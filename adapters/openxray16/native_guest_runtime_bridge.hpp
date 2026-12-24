#pragma once
#include "native_guest_transport_gate.hpp"
#include "oxrmp/observer_action.hpp"
#include <vector>
namespace oxrmp {class Endpoint;}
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
// Nominations come only from the actual current native Body feedback gate.
// Exactly one current mutually paired NPSB lease may borrow the endpoint.
std::optional<PreparedTransportBorrow> acquire_prepared_guest_transport(const std::vector<observer_control::Lease>&,
    lifetime::Mark owner,void* context,native_guest_transport::Fence::Retire) noexcept;
// Release only AFTER the actual native Registry is closed and gone. The
// independent borrow owner mark must still be live; no stale callbacks.
bool release_prepared_guest_transport(const native_guest_transport::Fence::Ticket&,const lifetime::Mark&) noexcept;
std::optional<personal::Binding> current_prepared_guest_transport(const native_guest_transport::Fence::Ticket&,
    const lifetime::Mark&,const observer_control::Lease&) noexcept;
#endif
}
