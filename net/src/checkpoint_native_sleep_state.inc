struct CheckpointHostSleep {
    std::uint64_t ticket{};std::uint8_t hours{};
    std::vector<CheckpointLoadVoteMember> members;
    std::array<native_party_sleep::Ballot,bootstrap::max_managed_guests> ballots;
    lifetime::Mark attachment,source;bootstrap::BaselineId base;party_profile::Guid campaign;std::uint32_t world{};
};
struct CheckpointSleepPeer{
    // Earliest pending state actually queued for this recipient and ticket.
    std::optional<remote_native_sleep::Prompt> first_pending;
    std::uint64_t sent{},received{};std::optional<native_party_sleep::State> last;Clock::time_point sent_at{};
};
struct CheckpointSleepGuest{
    std::uint64_t sent{},received{};std::optional<remote_native_sleep::Frame> last;
    native_party_sleep::Vote submitted=native_party_sleep::Vote::pending;Clock::time_point first{},received_at{};
};
