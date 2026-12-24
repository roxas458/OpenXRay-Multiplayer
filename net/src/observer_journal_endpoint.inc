JournalPtr Endpoint::dropin_journal_view(const bootstrap::Offer& verified)const{
    const auto live=dropin_offer();
    return live&&bootstrap::same(*live,verified)&&dropin_snapshot_complete()&&!is_ready()&&!id()&&p_->journal_requested&&
        Clock::now()-p_->observer_journal_received<Impl::probe_ttl?p_->observer_journal_mirror.view():JournalPtr{};
}
