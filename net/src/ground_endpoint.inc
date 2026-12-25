std::uint32_t Endpoint::ground_generation()const {
    return is_ready()&&p_->ground_open()?p_->ground_generation:0;
}
bool Endpoint::ground_publish(const ground_loot::List& drops){
    if(!ground_generation()||!ground_loot::valid(drops)||p_->ground_local_revision==UINT32_MAX)return false;
    const auto now=Clock::now();
    if(now-p_->ground_local_at<std::chrono::milliseconds(200))return false;
    // The host can reject a legitimate report until the owner's disposable pose
    // arrives on another channel. Retry the latest complete state even at rest.
    if(drops==p_->ground_sent && p_->ground_local_revision &&
       now-p_->ground_local_at<std::chrono::seconds(1))return true;
    ground_loot::Frame f{p_->level(),p_->ground_generation,p_->ground_local_revision+1,id(),drops};
    if(p_->server){
        if(!p_->ground_observe(f,p_->local_pose,p_->local_sequence && now-p_->last_publish<=std::chrono::seconds(2),true))return false;
    }else{
        if(!p_->remote||p_->remote->reliableDataInTransit>=12288||enet_list_size(&p_->remote->outgoingCommands)>=32)return false;
        Message report{Kind::ground_report,id()};report.ground=f;
        if(!send(p_->remote,report))return false;
    }
    p_->ground_sent=drops;p_->ground_local_at=now;p_->ground_local_revision=f.revision;return true;
}
std::vector<ground_loot::OwnedDrop> Endpoint::ground_peers()const{
    std::vector<ground_loot::OwnedDrop> out;
    if(!ground_generation())return out;
    auto append=[&](const ground_loot::Frame& f){if(f.owner!=id())
        for(const auto& d:f.drops)out.push_back({f.owner,d});};
    if(p_->server){for(const auto& row:p_->ground_owners)append(row.second.canonical);}
    else {for(const auto& row:p_->ground_mirror)append(row.second);}
    return out;
}
