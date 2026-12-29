// The native managed probe never receives ordinary Member agent batches.
// Send its own read-only, complete current host membership, not immutable
// save baseline agents or a nearest-visible rendering subset.
bool native_agent_roster_guest_current(Clock::time_point now)const{
    const auto& req=native_agent_roster_request;
    if(!native_guest_actor_requested||!req||!observer_permit||!observer_pair_accepted||!observer_pair_claim||
       !observer_guest_current(req->token,now)||req->grant!=observer_permit->key.serial||
       req->world!=observer_permit->key.epoch||req->identity.member!=observer_pair_claim->member)return false;
    const auto& frame=native_guest_actor_mirror.view();
    return frame&&frame->row&&now>=native_guest_actor_received&&now-native_guest_actor_received<native_guest_view_ttl&&
        native_npc_identity::matches({*frame->row,frame->grant,frame->sequence},*req);
}
bool flush_native_agent_roster(ENetPeer* peer,Probe& p,Clock::time_point now,bool& reserve){
    namespace nr=native_agent_roster;
    if(!p.native_guest_capable||!p.control||!native_guest_actor_host_enabled)return true;
    auto& c=*p.control;auto& actor=c.native_guest;auto& stage=actor.roster;
    if(!stage.request||actor.retired||!actor.identity||!actor.sequence||stage.sequence==UINT32_MAX||
       !observer_paired(peer,p,now)||!native_guest_source_current(c,now))return true;
    const auto key=c.input.key();const nr::Scope scope{c.lease.offer().token,key.serial,key.epoch,actor.sequence,native_guest_actor::game_identity(*actor.identity)};
    if(!nr::valid(nr::Frame{nr::Op::subscribe,scope,0,level(),0,false,{}})||
       !native_npc_identity::same_owner(*stage.request,scope)||scope.world!=ground_generation)return true;
    const bool complete=ground_open()&&!travel_frozen&&native_agent_roster_world==ground_generation&&native_agent_roster_actual&&
        agent_roster_host.complete&&agent_roster_host.epoch==ground_generation&&
        now>=native_agent_roster_sampled&&now-native_agent_roster_sampled<std::chrono::milliseconds(nr::source_ttl_ms)&&
        nr::exact(*native_agent_roster_actual,campaign.agents(),level());
    const nr::Rows empty;const auto& rows=complete?*native_agent_roster_actual:empty;
    if(stage.sequence&&stage.complete==complete&&stage.last==rows&&
       (!complete||now-stage.sent<std::chrono::milliseconds(700)))return true;
    const auto age=complete?std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-native_agent_roster_sampled).count()):std::uint16_t(0);
    const auto bytes=nr::wire::encode({nr::Op::snapshot,scope,stage.sequence+1,level(),age,complete,rows});
    if(bytes.empty())return false;
    // At most a small multi-fragment packet (all 512 bounded slots), keep actual
    // byte/sequence budget rather than a guessed one-page reservation.
    if(!probe_scene_room(peer,bytes.size())){reserve=true;return true;}
    if(!send_bytes(peer,bytes))return false;
    ++stage.sequence;stage.last=rows;stage.complete=complete;stage.sent=now;return true;
}
bool service_native_agent_roster(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace nr=native_agent_roster;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=nr::wire::decode(d,n);
    if(server){
        if(!f||f->op!=nr::Op::subscribe||f->level!=level()||f->scope.world!=ground_generation||!native_guest_actor_host_enabled)return true;
        const auto it=probes.find(e.peer);if(it==probes.end()||!it->second.native_guest_capable||!it->second.control)return true;
        auto& p=it->second;auto& c=*p.control;auto& a=c.native_guest;
        if(a.retired||!a.identity||!a.sequence||!observer_paired(e.peer,p,now)||!native_guest_source_current(c,now))return true;
        if(native_npc_identity::matches({*a.identity,c.input.key().serial,a.sequence},f->scope)&&!a.roster.request)a.roster.request=f->scope;
        return true;
    }
    if(e.peer!=remote||!native_agent_roster_guest_current(now))return true;
    if(!f)return false;
    if(f->op==nr::Op::subscribe||f->level!=level()||f->sequence<=native_agent_roster_mirror.sequence()||
       !native_npc_identity::same_owner(*native_agent_roster_request,f->scope))return true;
    const auto& own=native_guest_actor_mirror.view();
    if(!native_npc_identity::matches({*own->row,own->grant,own->sequence},f->scope))return true;
    if(!native_agent_roster_mirror.apply({*own->row,own->grant,own->sequence},level(),*f,now))return false;
    native_agent_roster_supported_token=f->scope.token;return true;
}
