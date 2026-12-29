// One immutable complete bag edition per exact active checkpoint owner.
// Source marks are host-only. A read may not allocate pending mutations.
struct CheckpointBagPeer {
    remote_native_bag::Editions editions;
    struct Stamp{native_guest_role::Frame ack;Clock::time_point at;};
    std::optional<Stamp> stamp;
    struct Published{
        remote_native_bag::Source source;std::uint64_t serial{},edition{};Clock::time_point at;
        // A guest may still be looking at the preceding OH reply while
        // the next read-only refresh arrives. Retain at most one exact
        // predecessor, and only when its proven native units are identical.
        std::uint64_t prior_serial{};Clock::time_point prior_at{};
        bool matches(std::uint64_t basis,std::uint64_t expected_edition,Clock::time_point now)const noexcept{
            if(!basis||!expected_edition||edition!=expected_edition)return false;
            const auto sent=serial==basis?at:prior_serial==basis?prior_at:Clock::time_point{};
            return sent!=Clock::time_point{}&&now>=sent&&now-sent<remote_native_bag::view_ttl;
        }
    };
    std::optional<Published> published;
    std::optional<remote_native_bag::Frame> read;
    std::uint64_t received{},sent{};Clock::time_point read_at{};
};
struct CheckpointBagGuest {
    remote_native_bag::Mirror mirror;
    std::optional<remote_native_bag::Frame> pending;
    std::uint64_t sent{},received{},reply_basis{};
    Clock::time_point sent_at{};
};
