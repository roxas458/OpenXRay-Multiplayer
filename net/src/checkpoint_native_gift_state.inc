struct CheckpointGiftPeer{
    struct Pending{remote_native_gift::Accepted accepted;Clock::time_point at;};
    struct Completed{remote_native_gift::Frame original;remote_native_gift::Status status;};
    std::optional<Pending> pending;
    std::optional<Completed> response;
    std::uint64_t sent{},received{};
    std::optional<remote_native_gift::Frame> inflight;bool recovery{};
    bool busy(bool require_receipts=true)const noexcept{return pending||inflight||recovery||(require_receipts&&response); }
};
struct CheckpointGiftGuest{
    std::optional<remote_native_gift::Frame> pending;
    remote_native_gift::Status result=remote_native_gift::Status::none;
    std::uint64_t sent{},received{};
    bool busy()const noexcept{return pending||result==remote_native_gift::Status::recovery;}
};
