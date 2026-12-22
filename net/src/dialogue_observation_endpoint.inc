bool Endpoint::report_dialogue(const std::string& npc,const std::string& line) {
    if(!is_ready()||p_->local_report_sequence==UINT32_MAX||!p_->local_sequence||!p_->local_pose.health||
       Clock::now()-p_->last_publish>std::chrono::seconds(2))return false;
    Message msg{Kind::dialogue_observation,id()};
    msg.observation={p_->local_report_sequence+1,p_->level(),npc,line};
    if(!valid_dialogue_observation(msg.observation))return false;
    if(p_->server)p_->broadcast(msg);else if(!send(p_->remote,msg))return false;
    ++p_->local_report_sequence;enet_host_flush(p_->host);return true;
}
