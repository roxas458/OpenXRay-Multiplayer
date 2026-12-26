bool Endpoint::report_dialogue(const std::string& npc,const std::string& line,const std::optional<native_guest_dialogue::Contact>& host_contact) {
    if(!is_ready()||p_->local_report_sequence==UINT32_MAX||!p_->local_sequence||!p_->local_pose.health||
       Clock::now()-p_->last_publish>std::chrono::seconds(2))return false;
    Message msg{Kind::dialogue_observation,id()};
    msg.observation={p_->local_report_sequence+1,p_->level(),npc,line};
    if(!valid_dialogue_observation(msg.observation))return false;
    if(p_->server){
        p_->broadcast(msg);
        // Only a native successful local original answer may provide this
        // exact canonical contact. The client's normal report cannot
        // create managed host speech, an offer, task or replayable choice.
        if(host_contact&&host_contact->npc==npc)
            p_->publish_native_host_dialogue_speech(*host_contact,line,Clock::now());
    }else if(!send(p_->remote,msg))return false;
    ++p_->local_report_sequence;enet_host_flush(p_->host);return true;
}
