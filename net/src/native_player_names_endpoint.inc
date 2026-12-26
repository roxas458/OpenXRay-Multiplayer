bool Endpoint::subscribe_native_player_names(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,
    const native_guest_role::LocalSource& owner,const std::string& nickname){
    namespace np=native_player_names;
    const auto own=native_guest_role_view(verified,local,grant,owner);
    const auto now=Clock::now();const auto ack=p_->dialogue_guest_ack(now);
    if(!own||!ack||!p_->remote||!native_guest_dialogue::same_ack(*own,*ack)||!valid_nickname(nickname))return false;
    auto& request=p_->native_player_names_request;
    if(request&&!np::follows(request->ack,*ack))return false;
    const bool changed=!request||request->nickname!=nickname;
    if(!changed&&p_->native_player_names_mirror.confirmed(*request))return true;
    if(!changed&&p_->native_player_names_attempts>=4)return true;
    if(request&&now-p_->native_player_names_requested_at<std::chrono::milliseconds(700))return true;
    if(changed&&request&&request->proposal==UINT32_MAX)return false;
    if(!probe_control_room(p_->remote))return false;
    // Keep the original proposal scope through read-only retries; encode
    // this actual newer ACK. A changed local choice gets a distinct proposal.
    np::Frame candidate{*ack,np::Op::subscribe,request?request->proposal+unsigned(changed):1u,0,nickname,{}};
    const auto bytes=np::wire::encode(candidate);
    if(bytes.empty()||!send_bytes(p_->remote,bytes))return false;
    if(changed){request=std::move(candidate);p_->native_player_names_attempts=0;}
    ++p_->native_player_names_attempts;p_->native_player_names_requested_at=now;return true;
}
std::string Endpoint::native_player_name(const bootstrap::Offer& verified,std::uint64_t visual,std::uint64_t model)const{
    const auto live=dropin_offer();const auto now=Clock::now();const auto ack=p_->dialogue_guest_ack(now);
    if(!live||!bootstrap::same(*live,verified)||!ack||!p_->native_player_names_request)return {};
    const auto view=p_->native_player_names_mirror.fresh(*p_->native_player_names_request,*ack,now);
    const auto row=native_player_names::match(view,visual,model);if(!row)return {};
    // Presentation proof is revalidated at use time, not inferred from a
    // label. A stale/same-model unrelated actor receives no old nickname.
    if(!visual){const auto host=npc_host_view(verified);return host&&host->actor.model==model?row->nickname:std::string{};}
    const auto scene=observer_scene_view(verified);
    return scene&&std::any_of(scene->rows.begin(),scene->rows.end(),[&](const auto& r){return r.visual==visual&&r.model==model;})?row->nickname:std::string{};
}
std::string Endpoint::native_managed_player_name(const observer_control::Lease& lease)const{
    if(!lease.alive())return {};
    const auto now=Clock::now();
    for(const auto& entry:p_->probes){
        const auto& source=entry.second;if(!source.control||!source.control->lease.same_lifetime(lease))continue;
        const auto ack=p_->quest_marker_host_ack(entry.first,source,now);const auto& names=source.control->native_guest.player_names;
        return ack&&names.request&&native_player_names::follows(*names.request,*ack)&&valid_nickname(names.nickname)?names.nickname:std::string{};
    }
    return {};
}

// Host-only presentation of an already accepted original dialogue event.
// A speaker ID is not a visual/grant ID. Never attribute old speech to
// a replacement role or infer a name from the recipient's ACK.
std::string Endpoint::dialogue_speaker_name(const native_guest_dialogue::Event& event)const{
    namespace nd=native_guest_dialogue;namespace nr=native_guest_role;
    if(!p_->server||!nd::valid(event)||event.speaker!=event.ack.scope.token.peer)return {};
    const auto now=Clock::now();
    for(const auto& entry:p_->probes){
        const auto& source=entry.second;if(!source.control)continue;
        const auto& lease=source.control->lease;
        if(!lease.alive()||!(event.speaker==lease.peer())||!(event.ack.scope.token==lease.offer().token))continue;
        const auto ack=p_->dialogue_host_ack(entry.first,source,now);
        if(ack&&nr::follows(event.ack.scope,ack->scope)&&event.ack.solved.role==ack->solved.role&&
            event.ack.sequence<=ack->sequence&&event.ack.solved.step<=ack->solved.step)
            return native_managed_player_name(lease);
    }
    return {};
}
