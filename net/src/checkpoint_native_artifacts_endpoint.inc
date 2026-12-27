bool Endpoint::capture_checkpoint_native_artifacts()const noexcept{
    try{
        if(!capture_checkpoint_native_scene())return false;
        const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers)if(item.first->host==p_->checkpoint_listener&&
            item.first->state==ENET_PEER_STATE_CONNECTED&&item.second.control.artifact_subscription&&
            p_->checkpoint_scene_host_open(item.second,now))return true;
        return false;
    }catch(...){return false;}
}
std::vector<corpse_pose::Position> Endpoint::checkpoint_native_artifact_interests()const{
    std::vector<corpse_pose::Position> rows;
    if(!capture_checkpoint_native_artifacts())return rows;
    const auto now=Clock::now();
    for(const auto& item:p_->checkpoint_peers)if(item.first->host==p_->checkpoint_listener&&
       item.first->state==ENET_PEER_STATE_CONNECTED&&item.second.control.artifact_subscription&&
       p_->checkpoint_scene_host_open(item.second,now)){
        const auto& center=item.second.control.lane->sample.body.position;
        if(corpse_pose::valid_position(center))rows.push_back(center);
    }
    if(rows.size()>bootstrap::max_managed_guests)rows.clear();
    return rows;
}
void Endpoint::publish_checkpoint_native_artifacts(bool complete,const native_world_props::Rows& rows,const native_world_props::VisibleIds& visible){
    if(capture_checkpoint_native_artifacts())p_->publish_checkpoint_artifacts(complete,rows,visible);
}
bool Endpoint::request_checkpoint_native_artifacts(const native_guest_role::LocalSource& owner){
    namespace rw=remote_artifacts;
    try{
        const auto now=Clock::now();const auto receipt=checkpoint_native_guest_receipt();
        if(!receipt||!p_->checkpoint_scene_guest_open(now)||!p_->checkpoint_motion_guest->owner.same(owner))return false;
        auto& local=*p_->checkpoint_motion_guest;
        if(local.artifact_subscription&&(local.artifact_mirror.fresh(now,local.acknowledged->grant)||
            (now>=local.artifact_requested_at&&now-local.artifact_requested_at<std::chrono::milliseconds(750))))return true;
        if(local.artifact_request_serial==UINT64_MAX)return false;
        const auto* grant=p_->checkpoint_guest_grant();if(!grant)return false;
        rw::Frame frame{rw::Op::subscribe,receipt->offer().token,receipt->request_serial(),
            local.artifact_request_serial+1,local.acknowledged->grant};

        if(!p_->checkpoint_artifact_send(p_->remote,*grant,std::move(frame)))return false;
        if(!local.artifact_subscription)local.artifact_subscription=local.acknowledged->grant;
        ++local.artifact_request_serial;local.artifact_requested_at=now;return true;
    }catch(...){return false;}
}
native_world_props::View Endpoint::checkpoint_native_artifacts_view(const native_guest_role::LocalSource& owner)const{
    const auto now=Clock::now();
    if(!checkpoint_native_guest_receipt()||!p_->checkpoint_scene_guest_open(now)||
       !p_->checkpoint_motion_guest->owner.same(owner)||!p_->checkpoint_motion_guest->artifact_subscription)return {};
    return p_->checkpoint_motion_guest->artifact_mirror.fresh(now,p_->checkpoint_motion_guest->acknowledged->grant);
}
