void Endpoint::rescue_observe_health(std::uint16_t normalized) {
    auto& h=p_->rescue_health;
    if(!is_ready()||!h.watching||normalized>1000||h.serial==UINT32_MAX)return;
    if(normalized){
        if(!h.positive){h.alive=++h.serial;h.dead=0;h.positive=true;}
    }else if(h.positive){
        h.dead=++h.serial;h.positive=false;
    }
}
bool Endpoint::rescue_send(std::uint64_t recipient,const RescueFrame& input) {
    if(!is_ready()||!party_profile::is_campaign(p_->profile)||input.level!=p_->level())return false;
    auto f=input;
    auto& h=p_->rescue_health;
    if(f.verb==RescueVerb::death){
        // No API accepts externally supplied evidence. A reported edge belongs
        // to this connection, local game instance, sealed slot and episode.
        if(p_->server||!h.watching||!h.authorized||!rescue_key(h.key,f)||f.episode!=h.key.episode||
            f.fingerprint!=h.key.fingerprint||!h.alive||h.dead<=h.alive)return false;
        f.alive_sample=h.alive;f.dead_sample=h.dead;
    }
    if(!rescue_valid(p_->server,f))return false;
    ENetPeer* dest=p_->remote;
    if(p_->server){
        auto it=p_->member_by_id(recipient);
        if(it==p_->members.end()||!it->second.ready)return false;
        dest=it->first;
    }else if(recipient!=1)return false;
    Message msg{p_->server?Kind::rescue_command:Kind::rescue_reply,id()};
    msg.rescue=f;if(!send(dest,msg))return false;
    if(f.verb==RescueVerb::death)h.watching=false;
    enet_host_flush(p_->host);return true;
}
