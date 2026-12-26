#pragma once
#include "oxrmp/dropin_bootstrap.hpp"
#include "oxrmp/journal.hpp"
#include "oxrmp/native_quest_markers.hpp"
#include <optional>
namespace oxrmp::native {
// Trusted game thread only; no paths or save data. Only an independently
// verified native save may stage an offer. No API admits/installs a guest.
void stage_dropin_base(const Profile&,party_profile::Guid,const bootstrap::BaselineId&) noexcept;
void fence_dropin_base() noexcept;
// Trusted owner-thread scope captured BEFORE reading the exact native
// canonical registry. A re-staged (even identical) save invalidates old reads.
struct CanonicalJournalScope {
    std::uint64_t connection{},level{},stage{};
    std::uint32_t generation{};
    bool operator==(const CanonicalJournalScope& other)const noexcept{
        return connection==other.connection&&level==other.level&&stage==other.stage&&generation==other.generation;
    }
};
std::optional<CanonicalJournalScope> canonical_journal_scope() noexcept;
bool canonical_journal_due() noexcept;
void invalidate_journal_observation() noexcept;
// Only the verified canonical stock owner scan calls this in gameplay. An
// ordinary journal publication (including dialogue cards) or network tick
// must not emit a freshly staged drop-in offer.
bool observe_canonical_journal(const CanonicalJournalScope&,JournalBook) noexcept;
void observe_canonical_quest_markers(const CanonicalJournalScope&,const std::optional<native_quest_markers::Source>&) noexcept;
}
