bool Endpoint::subscribe_native_quest_markers(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner){
    namespace qm=native_quest_markers;
    const auto own=native_guest_role_view(verified,local,grant,owner);
    const auto now=Clock::now();const auto ack=p_->dialogue_guest_ack(now);
    if(!own||!ack||!p_->remote||!probe_control_room(p_->remote)||!native_guest_dialogue::same_ack(*own,*ack))return false;
    auto& request=p_->native_quest_marker_request;
    if(request&&!qm::follows(*request,*ack))return false;
    if(request&&p_->native_quest_marker_mirror.received())return true;
    if(p_->native_quest_marker_attempts>=4||
       (request&&now-p_->native_quest_marker_requested_at<std::chrono::milliseconds(700)))return bool(request);
    if(!send_bytes(p_->remote,qm::wire::encode({*ack,qm::Op::subscribe,0,0,verified.base.level,0,false,{}})))return false;
    if(!request)request=*ack;
    ++p_->native_quest_marker_attempts;p_->native_quest_marker_requested_at=now;return true;
}
native_quest_markers::View Endpoint::native_quest_markers_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner)const{
    const auto now=Clock::now();const auto own=native_guest_role_view(verified,local,grant,owner);
    const auto ack=p_->dialogue_guest_ack(now);
    if(!own||!ack||!p_->native_quest_marker_request||!native_guest_dialogue::same_ack(*own,*ack))return {};
    return p_->native_quest_marker_mirror.fresh(*ack,dropin_journal_view(verified),verified.base.level,native_guest_motion::millis(now));
}
bool Endpoint::observe_native_quest_markers(const JournalPtr& book,const std::optional<native_quest_markers::Source>& source){
    p_->native_quest_marker_source={};
    const auto now=Clock::now();
    const bool attached=p_->checkpoint_attached_current()&&p_->checkpoint_source_current();
    if(!p_->server||(!p_->dropin&&!attached)||!is_ready()||!p_->ground_open()||p_->travel_frozen||!source||
       !book||book!=p_->journal_host.book()||book->epoch!=p_->ground_generation||!book->revision||
       p_->journal_observed==Clock::time_point{}||now-p_->journal_observed>=std::chrono::milliseconds(50)||
       !native_quest_markers::matches(*book,*source))return false;
    p_->native_quest_marker_source={book,*source,now};return true;
}
