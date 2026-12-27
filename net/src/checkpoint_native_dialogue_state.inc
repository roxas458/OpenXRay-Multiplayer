struct CheckpointDialoguePeer{
    struct Provider{native_guest_role::Frame ack;Clock::time_point at;};
    struct Pending{remote_native_dialogue::Frame frame;native_guest_dialogue::Outcome before;Clock::time_point at;};
    struct Completed{Pending original;native_guest_dialogue::Outcome outcome;Clock::time_point at;};
    struct Speech{native_guest_dialogue::Event value;Clock::time_point at;};
    std::uint64_t received{},sent{},reply_serial{},watch_visit{};std::uint32_t seen{},reply_sequence{};
    bool subscribed{},recovery{},deferred{};std::optional<Provider> provider;Clock::time_point deferred_deadline{};
    std::optional<Pending> pending,inflight;std::optional<Completed> response;
    native_guest_dialogue::Outcome current{native_guest_dialogue::Status::idle};Clock::time_point expires{},accepted_at{};
    std::deque<Speech> events;
};
struct CheckpointDialogueGuest{
    std::uint64_t sent{},received{},reply_serial{};std::uint32_t ordinal{},event_sequence{};
    std::optional<remote_native_dialogue::Frame> pending;std::optional<native_guest_dialogue::Outcome> before;
    std::optional<native_guest_dialogue::Reply> reply;Clock::time_point received_at{},sent_at{};
    std::deque<native_guest_dialogue::Event> events;
};
