// The inventory lane is bound to the existing signed OR owner, not to an
// address or numeric player/actor ID. One retained intent and one final
// receipt per exact link; no unbounded queue or replay across a new role.
struct CheckpointInventoryPeer{
    struct Stamp{native_guest_role::Frame ack;native_guest_action::Outcome value;Clock::time_point at;std::uint64_t box_edition{};};
    struct Pending{remote_native_inventory::Frame frame;native_guest_action::Outcome before;Clock::time_point at;std::uint64_t box_edition{};};
    struct Completed{Pending request;native_guest_action::Outcome value;};
    std::uint64_t received{},sent{},last_discharge{};
    std::uint32_t seen{};
    std::optional<Stamp> stamp;
    std::optional<Pending> pending,inflight;
    std::optional<Completed> response;
    std::optional<native_guest_action::Outcome> published;
    std::uint64_t published_box_edition{};
    bool recovery{};
};
struct CheckpointInventoryGuest{
    std::uint64_t sent{},received{},last_discharge{};
    // An OH reply to a read sent before the latest OI mutation cannot
    // identify the newly equipped skin, even with identical weapon summary.
    std::uint64_t idle_hud_bag_fence{};
    std::optional<remote_native_held_hud::Action> held_action; // authenticated receipt only
    std::uint32_t ordinal{};
    std::optional<remote_native_inventory::Frame> pending;
    std::optional<native_guest_action::Receipt> reply;
    Clock::time_point sent_at{},action_sent_at{},received_at{};
};
