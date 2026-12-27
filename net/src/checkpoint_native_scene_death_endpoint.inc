bool Endpoint::capture_checkpoint_native_death()const noexcept{
    try{
        if(!capture_checkpoint_native_scene())return false;
        const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers)if(item.first->host==p_->checkpoint_listener&&
            item.first->state==ENET_PEER_STATE_CONNECTED&&item.second.control.death_subscription&&
            p_->checkpoint_scene_host_open(item.second,now))return true;
        return false;
    }catch(...){return false;}
}
std::vector<corpse_pose::Position> Endpoint::checkpoint_native_death_interests()const{
    std::vector<corpse_pose::Position> rows;
    if(!capture_checkpoint_native_death())return rows;
    const auto now=Clock::now();
    for(const auto& item:p_->checkpoint_peers)if(item.second.control.death_subscription&&
       p_->checkpoint_scene_host_open(item.second,now)){
        const auto& center=item.second.control.lane->sample.body.position;
        if(corpse_pose::valid_position(center))rows.push_back(center);
    }
    if(rows.size()>bootstrap::max_managed_guests)rows.clear();
    return rows;
}
