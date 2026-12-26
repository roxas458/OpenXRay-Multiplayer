// OV6 independent optional receipt. Never use the initial BP weather as a
// current frame or send an older host observation after a world fence.
bool native_atmosphere_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!p.native_guest_capable||!p.control||!native_guest_actor_host_enabled)return false;
    const auto& c=*p.control;const auto& a=c.native_guest;
    if(!a.atmosphere.request||a.retired||!a.identity||!a.sequence||!observer_paired(peer,p,now)||!native_guest_source_current(c,now))return false;
    return native_npc_identity::matches({*a.identity,c.input.key().serial,a.sequence},*a.atmosphere.request);
}
bool native_atmosphere_current(Clock::time_point now)const{
    if(!native_guest_actor_requested||!native_atmosphere_request||!observer_permit||!observer_pair_accepted||!observer_pair_claim||
       !observer_guest_current(native_atmosphere_request->token,now)||native_atmosphere_request->grant!=observer_permit->key.serial||
       native_atmosphere_request->world!=observer_permit->key.epoch||native_atmosphere_request->identity.member!=observer_pair_claim->member)return false;
    const auto& row=native_guest_actor_mirror.view();
    return row&&row->row&&now>=native_guest_actor_received&&now-native_guest_actor_received<native_guest_view_ttl&&
        native_npc_identity::matches({*row->row,row->grant,row->sequence},*native_atmosphere_request);
}
bool flush_native_atmosphere(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace ns=native_atmosphere;
    if(!native_atmosphere_current(peer,p,now)||!native_atmosphere_source||!ground_open()||!sky||
       native_atmosphere_world!=ground_generation||now-native_atmosphere_sampled>=std::chrono::milliseconds(1200)||
       !(native_atmosphere_source->sky==*sky)||now-sky_at>=std::chrono::milliseconds(1200))return true;
    auto& c=*p.control;auto& actor=c.native_guest;auto& stage=actor.atmosphere;
    const auto& source=*native_atmosphere_source;
    if(stage.sequence==UINT32_MAX||source.sky.revision<=stage.revision||now-stage.sent<std::chrono::milliseconds(200)||
       source.sky.level!=c.lease.offer().base.level)return true;
    const auto key=c.input.key();
    const ns::Scope scope{c.lease.offer().token,key.serial,key.epoch,actor.sequence,native_guest_actor::game_identity(*actor.identity)};
    if(scope.world!=native_atmosphere_world)return true;
    ns::Sample sample{source.sky,source.zones?ns::near_zones(*source.zones,actor.identity->body.position):std::nullopt};
    const auto age=std::chrono::duration_cast<std::chrono::milliseconds>(now-native_atmosphere_sampled).count();
    if(age<0||age>=1200)return true;
    std::optional<ns::Contact> contact;
    if(stage.contact_requested&&stage.contact&&now>=stage.contact->at&&now-stage.contact->at<std::chrono::milliseconds(250)&&
       stage.contact->guide==source.sky.shelter&&actor.identity->body.position==stage.contact->contact.position&&actor.announced&&
       actor.announced->body.position==stage.contact->contact.position&&solved_body_live(peer,p,now)&&actor.solved_body.last&&
       actor.solved_body.last->solved.step==stage.contact->step&&actor.solved_body.last->solved.role==stage.contact->contact.role&&actor.role.acknowledged&&
       actor.role.acknowledged->frame.solved.role==stage.contact->contact.role&&now>=actor.role.acknowledged->at&&now-actor.role.acknowledged->at<native_guest_view_ttl){
        contact=stage.contact->contact;contact->source_age_ms=std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-stage.contact->at).count());
    }
    const auto op=stage.latest_requested?ns::Op::latest_snapshot:stage.contact_requested?ns::Op::contact_snapshot:ns::Op::snapshot;
    auto bytes=ns::wire::encode({op,scope,stage.sequence+1,sample,std::uint16_t(age),contact});
    if(stage.idle_requested&&stage.latest_requested&&peer->mtu>64&&!bytes.empty()&&bytes.size()<peer->mtu-64u){
        // No fragmentation or new reliable backlog: rank once using the
        // exact space left after the ordinary latest sky. The legacy latest
        // packet itself clears the group view if even its header will not fit.
        const auto room=std::size_t(peer->mtu-64u)-bytes.size();
        // Keep enough room for both optional section headers. Give fresh
        // finite stock Play edges first choice, then nearby idle groups.
        if(stage.burst_requested&&room>=2){
            if(source.bursts&&room>=4)sample.bursts=ns::near_bursts(*source.bursts,actor.identity->body.position,
                (std::min)(ns::burst_limit,(room-4)/ns::wire::burst_size),std::uint64_t(age));
            const auto used=sample.bursts?2+sample.bursts->size()*ns::wire::burst_size:1;
            if(source.idle_particles&&room>=used+2)sample.idle_particles=ns::near_idle(*source.idle_particles,actor.identity->body.position,
                (std::min)(ns::idle_limit,(room-used-2)/ns::wire::idle_size));
            auto extended=ns::wire::encode({ns::Op::burst_snapshot,scope,stage.sequence+1,sample,std::uint16_t(age),contact});
            if(!extended.empty()&&extended.size()<=peer->mtu-64u)bytes=std::move(extended);
            else sample.bursts.reset();
        }else{
            if(source.idle_particles&&room>=2){
                const auto cap=(std::min)(ns::idle_limit,(room-2)/ns::wire::idle_size);
                sample.idle_particles=ns::near_idle(*source.idle_particles,actor.identity->body.position,cap);
            }
            auto extended=ns::wire::encode({ns::Op::idle_snapshot,scope,stage.sequence+1,std::move(sample),std::uint16_t(age),contact});
            if(!extended.empty()&&extended.size()<=peer->mtu-64u)bytes=std::move(extended);
        }
    }
    if(stage.latest_requested){
        // Presentation only. ENet upgrades wrapped unreliable sequences or
        // fragments to reliable; never let a stale sky/contact fill that lane.
        if(peer->channelCount<=2||!peer->channels||peer->channels[2].outgoingUnreliableSequenceNumber==UINT16_MAX||
           enet_list_size(&peer->outgoingCommands)>=24||peer->mtu<=64||bytes.empty()||bytes.size()>peer->mtu-64u)return true;
        if(!send_bytes(peer,bytes,2))return true;
    }else{
        if(!probe_scene_room(peer,bytes.size()))return true;
        if(!send_bytes(peer,bytes))return false;
    }
    ++stage.sequence;stage.revision=source.sky.revision;stage.sent=now;return true;
}
bool service_native_atmosphere(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace ns=native_atmosphere;
    if(!observer_loopback(e.peer)||(e.channelID!=0&&e.channelID!=2))return true;
    const auto f=ns::wire::decode(d,n);
    if(server){
        if(e.channelID!=0||!f||(f->op!=ns::Op::subscribe&&f->op!=ns::Op::subscribe_contact&&f->op!=ns::Op::subscribe_latest&&f->op!=ns::Op::subscribe_idle&&f->op!=ns::Op::subscribe_burst)||!native_guest_actor_host_enabled)return true;
        auto it=probes.find(e.peer);if(it==probes.end()||!it->second.native_guest_capable||!it->second.control)return true;
        auto& p=it->second;auto& c=*p.control;auto& a=c.native_guest;
        if(a.retired||!a.identity||!a.sequence||!observer_paired(e.peer,p,now)||!native_guest_source_current(c,now))return true;
        if(native_npc_identity::matches({*a.identity,c.input.key().serial,a.sequence},f->scope)){
            if(f->op==ns::Op::subscribe_contact){if(a.atmosphere.request&&ns::same_owner(*a.atmosphere.request,f->scope))a.atmosphere.contact_requested=true;}
            else if(f->op==ns::Op::subscribe_latest){if(a.atmosphere.request&&ns::same_owner(*a.atmosphere.request,f->scope)&&a.atmosphere.contact_requested)a.atmosphere.latest_requested=true;}
            else if(f->op==ns::Op::subscribe_idle){if(a.atmosphere.request&&ns::same_owner(*a.atmosphere.request,f->scope)&&a.atmosphere.latest_requested)a.atmosphere.idle_requested=true;}
            else if(f->op==ns::Op::subscribe_burst){if(a.atmosphere.request&&ns::same_owner(*a.atmosphere.request,f->scope)&&a.atmosphere.idle_requested)a.atmosphere.burst_requested=true;}
            else if(!a.atmosphere.request)a.atmosphere.request=f->scope;
        }
        return true;
    }
    if(e.peer!=remote||!native_atmosphere_current(now))return true;
    if(!f)return e.channelID==2;
    const bool burst=f->op==ns::Op::burst_snapshot;
    const bool idle=f->op==ns::Op::idle_snapshot||burst;
    const bool latest=f->op==ns::Op::latest_snapshot||idle;
    if(latest!=(e.channelID==2)||(burst&&!native_atmosphere_burst_requested)||(idle&&!native_atmosphere_idle_requested)||(latest&&!native_atmosphere_latest_requested)||(!latest&&native_atmosphere_latest_seen&&f->op!=ns::Op::withdraw))return true;
    if(f->op==ns::Op::subscribe||f->op==ns::Op::subscribe_contact||f->op==ns::Op::subscribe_latest||f->op==ns::Op::subscribe_idle||f->op==ns::Op::subscribe_burst||(f->op==ns::Op::contact_snapshot&&!native_atmosphere_contact_requested)||!native_npc_identity::same_owner(*native_atmosphere_request,f->scope)||f->sequence<=native_atmosphere_mirror.sequence())return true;
    const auto& own=native_guest_actor_mirror.view();
    if(!own||!own->row||!remote_offer||(f->sample&&f->sample->sky.level!=remote_offer->base.level))return true;
    // Channel 2 can overtake a new channel-zero actor observation. Drop
    // that transient unmatched frame; never fail the connection or replay it.
    if(!native_atmosphere_mirror.apply({*own->row,own->grant,own->sequence},*f))return latest;
    if(latest)native_atmosphere_latest_seen=true;
    // Only an actually validated projection (including an empty idle
    // group) ends that version's retries. No old packet is replayed.
    native_atmosphere_retry.observe(f->op);
    native_atmosphere_received=now;return true;
}
