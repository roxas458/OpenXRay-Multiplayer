#pragma once
#include "remote_checkpoint_import.hpp"
#include "remote_guest_resume.hpp"
#include "mounted_content_native.hpp"
#include "oxrmp/endpoint.hpp"
#include <memory>

namespace oxrmp::static_surface {
// Actual native owner-thread handoff of the already verified checkpoint
//-only Endpoint, not a local stock save or the legacy loopback Ticket.
// Once moved, the title cannot reuse the source even on queue refusal.
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_PRESENT)
bool queue_remote(std::unique_ptr<Endpoint>,remote_checkpoint::VerifiedImport,mounted_content::Match,
    checkpoint_transfer::LoadReservation,lifetime::Owner reservation_owner,bool explicit_intent,
    std::optional<remote_join_menu::ResumeOrigin> resume={},
    std::optional<remote_join_menu::ResumeOrigin> prior_retry={}) noexcept;
#endif
bool remote_map_available()noexcept;
}
