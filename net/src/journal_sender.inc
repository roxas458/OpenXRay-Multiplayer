// Included in Endpoint::Impl. Pin one complete generation for a slow member;
// newer observations coalesce into the latest edition, never an unbounded outbox.
struct JournalStream {
    JournalPtr sent,active;
    JournalHeader header{};
    std::uint16_t pos=0;
    Clock::time_point next{};
};
