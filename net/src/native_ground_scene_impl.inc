// OV5 explicitly extends this exact NPSB recipient's observations. Older
// clients never subscribe, older hosts already ignore unknown inbound OV.
bool native_guest_visual_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!p.native_guest_capable||!p.control||!native_guest_actor_host_enabled)return false;
    const auto& c=*p.control;const auto& a=c.native_guest;const auto& stage=a.observed_scene;
    if(!stage.request||a.retired||!a.identity||!a.sequence||!observer_paired(peer,p,now)||!native_guest_source_current(c,now))return false;
    const native_guest_actor::View own{*a.identity,c.input.key().serial,a.sequence};
    return native_npc_identity::matches(own,*stage.request);
}
bool native_guest_visual_current(Clock::time_point now)const{
    if(!native_guest_actor_requested||!native_visual_scene_request||!observer_permit||!observer_pair_accepted||!observer_pair_claim||
       !observer_guest_current(native_visual_scene_request->token,now)||native_visual_scene_request->grant!=observer_permit->key.serial||
       native_visual_scene_request->world!=observer_permit->key.epoch||native_visual_scene_request->identity.member!=observer_pair_claim->member)return false;
    const auto& row=native_guest_actor_mirror.view();
    if(!row||!row->row||now<native_guest_actor_received||now-native_guest_actor_received>=native_guest_view_ttl)return false;
    return native_npc_identity::matches({*row->row,row->grant,row->sequence},*native_visual_scene_request);
}
bool flush_native_ground_scene(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace ns=native_ground_scene;
    if(!native_guest_visual_current(peer,p,now))return true;
    auto& c=*p.control;auto& actor=c.native_guest;auto& stage=actor.observed_scene;
    if(stage.sequence==UINT32_MAX)return true;
    const auto key=c.input.key();
    const ns::Scope scope{c.lease.offer().token,key.serial,key.epoch,actor.sequence,native_guest_actor::game_identity(*actor.identity)};
    if(scope.world!=ground_generation)return true;
    // Two actual observations must agree. Neither a stale palette nor the
    // canonical report's old clock can be renewed by reliable queueing.
    const auto source=ground_owners.find(self);
    const bool fresh=native_ground_rows&&ground_open()&&source!=ground_owners.end()&&source->second.canonical.owner==self&&
        source->second.canonical.generation==ground_generation&&source->second.canonical.level==level()&&
        now>=native_ground_sampled&&now>=source->second.sampled&&
        now-native_ground_sampled<std::chrono::milliseconds(1400)&&now-source->second.sampled<std::chrono::milliseconds(1500)&&
        ns::matches_actual(*native_ground_rows,source->second.canonical.drops);
    const auto source_at=fresh?(std::min)(native_ground_sampled,source->second.sampled):Clock::time_point{};
    const bool available=fresh&&(!stage.timed||now-source_at<std::chrono::milliseconds(ns::source_ttl_ms));
    if(!available){
        // Missing/transient source is not proof every real item was picked
        // up. New readers explicitly hide, retaining the last actual token
        // census. Old readers keep their original expiry-only behavior.
        if(!stage.timed||stage.sent_incomplete)return true;
        const auto bytes=ns::wire::encode({ns::Op::timed_incomplete,scope,stage.sequence+1,{}});
        if(bytes.empty())return false;
        if(!probe_scene_room(peer,bytes.size()))return true;
        if(!send_bytes(peer,bytes))return false;
        ++stage.sequence;stage.sent_incomplete=true;stage.sent=now;return true;
    }
    const auto& rows=*native_ground_rows;
    if(!stage.timed){
        if(stage.last&&*stage.last==rows&&now-stage.sent<std::chrono::milliseconds(600))return true;
        if(now-stage.sent<std::chrono::milliseconds(150))return true;
    }else if(!stage.sent_incomplete){
        if(stage.last&&*stage.last==rows){
            // Same cached sample is not a new heartbeat. A genuinely newer
            // stationary sample refreshes before the original image's age
            // budget falls below the usual 600ms cadence.
            if(source_at<=stage.sent_source_at||now-stage.sent<ns::heartbeat(stage.sent_source_age))return true;
        }
        if((!stage.last||!ns::withdrew_visual(*stage.last,rows))&&now-stage.sent<std::chrono::milliseconds(150))return true;
    }
    const auto age=stage.timed?std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-source_at).count()):std::uint16_t{};
    const auto bytes=ns::wire::encode({stage.timed?ns::Op::timed_snapshot:ns::Op::snapshot,scope,stage.sequence+1,rows,age});
    if(bytes.empty())return false;
    if(!probe_scene_room(peer,bytes.size()))return true;
    if(!send_bytes(peer,bytes))return false;
    ++stage.sequence;stage.last=rows;stage.sent=now;stage.sent_source_at=source_at;stage.sent_source_age=age;stage.sent_incomplete=false;return true;
}
bool service_native_ground_scene(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace ns=native_ground_scene;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=ns::wire::decode(d,n);
    if(server){
        if(!f||!ns::subscription(f->op)||!native_guest_actor_host_enabled)return true;
        const auto it=probes.find(e.peer);if(it==probes.end()||!it->second.native_guest_capable||!it->second.control)return true;
        auto& p=it->second;auto& c=*p.control;auto& a=c.native_guest;
        if(a.retired||!a.identity||!a.sequence||!observer_paired(e.peer,p,now)||!native_guest_source_current(c,now))return true;
        const native_guest_actor::View own{*a.identity,c.input.key().serial,a.sequence};
        if(native_npc_identity::matches(own,f->scope)){
            auto& stage=a.observed_scene;
            if(stage.request&&!native_npc_identity::same_owner(*stage.request,f->scope))return true;
            if(!stage.request)stage.request=f->scope;
            // Upgrade only from the same exact observation owner. A later
            // fallback cannot downgrade an already negotiated timed stream.
            stage.timed=stage.timed||f->op==ns::Op::subscribe_timed;
        }
        return true;
    }
    if(e.peer!=remote||!native_guest_visual_current(now))return true;
    if(!f)return false;
    if(ns::subscription(f->op)||!native_npc_identity::same_owner(*native_visual_scene_request,f->scope)||f->sequence<=native_ground_mirror.sequence())return true;
    const auto& frame=native_guest_actor_mirror.view();if(!frame||!frame->row)return true;
    const native_guest_actor::View own{*frame->row,frame->grant,frame->sequence};
    return native_ground_mirror.apply(own,*f,now);
}
