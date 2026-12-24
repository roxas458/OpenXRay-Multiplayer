// Optional OV2 observation-only substream. No native callback in ENet poll.
void flush_native_guest_game(ENetPeer* peer,Probe& p,Clock::time_point now){
    using namespace native_guest_actor;
    if(!p.control||!p.native_guest_capable)return;
    auto& c=*p.control;auto& actor=c.native_guest;auto& g=actor.game;
    if(!g.requested)return;
    if(actor.retired||!native_guest_actor_host_enabled||!observer_paired(peer,p,now)||!native_guest_source_current(c,now)||
       (g.last&&(now<g.verified_at||now-g.verified_at>=native_guest_source_ttl)))g.retired=true;
    if(!g.retired||g.withdrawn)return;
    if(!g.sequence||g.sequence==UINT32_MAX||!actor.identity||!actor.sequence){g.withdrawn=true;return;}
    if(peer->reliableDataInTransit>=12288||enet_list_size(&peer->outgoingCommands)>=24)return;
    const auto key=c.input.key();
    const GameFrame f{GameOp::withdraw,c.lease.offer().token,key.serial,key.epoch,actor.sequence,g.sequence+1,game_identity(*actor.identity),{}};
    if(send_bytes(peer,game_wire::encode(f))){++g.sequence;g.withdrawn=true;}
}
void publish_native_guest_game(ENetPeer* peer,Probe& p,bool sampled,const std::optional<native_guest_actor::GameClock>& sample,Clock::time_point now){
    using namespace native_guest_actor;
    auto& c=*p.control;auto& a=c.native_guest;auto& g=a.game;
    if(!g.requested||g.retired||a.retired||!a.identity||!a.sequence)return;
    if(sampled){
        g.attempt_at=now;
        if(!sample||!valid(*sample)){
            if(g.last)g.retired=true; // an already observed timeline cannot disappear and revive in this grant
        }else if(g.last&&!follows(*g.last,*sample))g.retired=true;
        else{g.last=*sample;g.verified_at=now;}
    }
    if(g.retired){flush_native_guest_game(peer,p,now);return;}
    if(!g.last||now<g.verified_at||now-g.verified_at>=native_guest_source_ttl||
       (g.sequence&&now-g.sent_at<native_guest_refresh)||peer->reliableDataInTransit>=12288||enet_list_size(&peer->outgoingCommands)>=24)return;
    if(g.sequence==UINT32_MAX){g.retired=true;return;}
    const auto key=c.input.key();
    const GameFrame f{GameOp::context,c.lease.offer().token,key.serial,key.epoch,a.sequence,g.sequence+1,game_identity(*a.identity),g.last};
    if(send_bytes(peer,game_wire::encode(f))){++g.sequence;g.sent_at=now;}
}
bool service_native_guest_game(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    using namespace native_guest_actor;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=game_wire::decode(d,n);
    if(server){
        // A request merely subscribes to an already published own descriptor.
        // No incoming clock, native actor selection, install or Ready verb.
        if(!f||f->op!=GameOp::subscribe||!native_guest_actor_host_enabled)return true;
        const auto it=probes.find(e.peer);if(it==probes.end()||!it->second.native_guest_capable||!it->second.control)return true;
        auto& m=it->second;auto& c=*m.control;auto& a=c.native_guest;
        if(a.retired||a.game.retired||!a.identity||!a.sequence||!observer_paired(e.peer,m,now)||!native_guest_source_current(c,now))return true;
        const auto key=c.input.key();const View sent{*a.identity,key.serial,a.sequence};
        if(matches_game(sent,*f))a.game.requested=true; // exact current recipient identity; older sent sequence within same birth allowed
        return true;
    }
    if(!native_guest_actor_requested||e.peer!=remote||!native_guest_game_request)return true;
    if(!f)return false;
    if(f->op==GameOp::subscribe||!observer_guest_current(f->token,now)||!observer_permit||f->grant!=observer_permit->key.serial||
       f->world!=observer_permit->key.epoch||!observer_pair_accepted||!observer_pair_claim)return true;
    const auto& req=*native_guest_game_request;
    if(!(req.token==f->token)||req.grant!=f->grant||req.world!=f->world||!(req.identity==f->identity))return true;
    const auto& own_frame=native_guest_actor_mirror.view();
    if(!own_frame||!own_frame->row||now-native_guest_actor_received>=native_guest_view_ttl){native_guest_game_mirror.expire();return true;}
    const View own{*own_frame->row,own_frame->grant,own_frame->sequence};
    if(native_guest_game_mirror.view()&&now-native_guest_game_received>=native_guest_view_ttl)native_guest_game_mirror.expire();
    if(f->sequence<=native_guest_game_mirror.sequence()||native_guest_game_mirror.retired())return true;
    if(!native_guest_game_mirror.apply(own,*f))return false;
    native_guest_game_received=now;return true;
}
