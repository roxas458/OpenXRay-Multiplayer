struct BoundInput {
    companion::Lease lease;
    companion::Evidence actor;
    personal::Binding member;
    companion_input::Slot input;
};

struct BoundResidentInput {
    resident::ControlLease lease;
    companion_input::Slot input;
    std::uint32_t feedback_seq=0;
    Clock::time_point feedback_at{};
};
