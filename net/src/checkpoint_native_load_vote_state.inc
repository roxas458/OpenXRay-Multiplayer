struct CheckpointLoadVoteMember{
    observer_control::Lease lease;personal::Binding member;checkpoint_transfer::Selection selection;
    native_guest_role::Scope scope;std::uint64_t role{},request{};lifetime::Mark link,owner;
};
struct CheckpointHostLoadVote{
    remote_native_load_vote::Ballot ballot;std::vector<CheckpointLoadVoteMember> members;
    lifetime::Mark attachment,source,pin;bootstrap::BaselineId current;party_profile::Guid campaign;std::uint32_t world{};
};
struct CheckpointLoadVotePeer{
    std::optional<remote_native_load_vote::Prompt> first_prompt;
    std::uint64_t sent{},received{};std::optional<remote_native_load_vote::State> last;Clock::time_point sent_at{};
};
struct CheckpointLoadVoteGuest{
    std::uint64_t sent{},received{};std::optional<remote_native_load_vote::Frame> last;remote_native_load_vote::Choice submitted=remote_native_load_vote::Choice::pending;
    Clock::time_point first{},received_at{};
};
