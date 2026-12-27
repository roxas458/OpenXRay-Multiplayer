// One immutable complete bag edition per exact active checkpoint owner.
// Source marks are host-only. A read may not allocate pending mutations.
struct CheckpointBagPeer {
    remote_native_bag::Editions editions;
    struct Stamp{native_guest_role::Frame ack;Clock::time_point at;};
    std::optional<Stamp> stamp;
    struct Published{remote_native_bag::Source source;std::uint64_t serial{},edition{};Clock::time_point at;};
    std::optional<Published> published;
    std::optional<remote_native_bag::Frame> read;
    std::uint64_t received{},sent{};Clock::time_point read_at{};
};
struct CheckpointBagGuest {
    remote_native_bag::Mirror mirror;
    std::optional<remote_native_bag::Frame> pending;
    std::uint64_t sent{},received{};
    Clock::time_point sent_at{};
};
