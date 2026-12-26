// Optional exact own native subscriber, independent from ground/actor NPCs.
// The owner observation is captured locally; ENet poll has no stock object
// callback and no native ID supplied by the recipient.
bool native_world_props_host_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!p.native_guest_capable||!p.control||!native_guest_actor_host_enabled)return false;
    const auto& c=*p.control;const auto& a=c.native_guest;const auto& req=a.world_props.request;
    if(!req||a.retired||!a.identity||!a.sequence||!observer_paired(peer,p,now)||!native_guest_source_current(c,now))return false;
    return req->world==ground_generation&&native_npc_identity::matches({*a.identity,c.input.key().serial,a.sequence},*req);
}
bool native_world_props_guest_current(Clock::time_point now)const{
    const auto& req=native_world_props_request;
    if(!native_guest_actor_requested||!req||!observer_permit||!observer_pair_accepted||!observer_pair_claim||
       !observer_guest_current(req->token,now)||req->grant!=observer_permit->key.serial||req->world!=observer_permit->key.epoch||
       req->identity.member!=observer_pair_claim->member)return false;
    const auto& frame=native_guest_actor_mirror.view();
    return frame&&frame->row&&now>=native_guest_actor_received&&now-native_guest_actor_received<native_guest_view_ttl&&
        native_npc_identity::matches({*frame->row,frame->grant,frame->sequence},*req);
}
bool flush_native_world_props(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace np=native_world_props;
    if(!native_world_props_host_current(peer,p,now))return true;
    auto& c=*p.control;auto& actor=c.native_guest;auto& stage=actor.world_props;
    const auto key=c.input.key();const np::Scope current{c.lease.offer().token,key.serial,key.epoch,actor.sequence,native_guest_actor::game_identity(*actor.identity)};
    const bool complete=ground_open()&&!travel_frozen&&native_world_props_world==ground_generation&&native_world_props_source&&
        now>=native_world_props_sampled&&now-native_world_props_sampled<std::chrono::milliseconds(np::source_ttl_ms);
    const auto begin_sequence=[&]{return stage.sequence<UINT32_MAX;};
    const auto withdraw_image=[&]{
        // Missing/unsupported source is not an authoritative empty world.
        // Withdraw this render image once; retain the exact player role.
        stage.pending.reset();if(stage.sent_incomplete||!begin_sequence())return true;
        const auto bytes=np::wire::encode({np::Op::incomplete,current,stage.sequence+1,0,0,0,{}});
        if(bytes.empty())return false;
        if(!probe_scene_room(peer,bytes.size()))return true;
        if(!send_bytes(peer,bytes))return false;
        ++stage.sequence;stage.complete=false;stage.sent_incomplete=true;stage.last.reset();stage.sent=now;return true;
    };
    if(!complete)return withdraw_image();
    const auto& source=*native_world_props_source;
    // While replacement pages assemble, previous complete image can still
    // be drawn. Withdraw FIRST if its actual visible identity or selected
    // rig ceased to be observed. Ranking out alone is not withdrawal.
    if(stage.last&&np::withdrew_visible_source(source,native_world_props_visible,*stage.last))return withdraw_image();
    // A changed physical palette can be a genuine moving original prop.
    // Keep an immutable already sampled page while its exact incarnation,
    // type/rig/model and visibility remain present, but not beyond original
    // short source age. Omission/reincarnation or model/visibility withdrawal
    // cancels before another stale page is emitted.
    if(stage.pending){
        const auto& image=*stage.pending;
        const bool exact=np::contains_exact_source(source,image.rows);
        const auto age_limit=std::chrono::milliseconds(exact?1100:np::source_ttl_ms);
        if(!np::contains_source_identity(source,image.rows)||now<image.source_at||
           now-image.source_at>=age_limit||now<image.started||now-image.started>=std::chrono::milliseconds(1100))
            stage.pending.reset();
    }
    if(!stage.pending){
        auto rows=np::recipient_rows(source,actor.identity->body.position);
        if(stage.complete&&stage.last&&*stage.last==rows&&now-stage.sent<std::chrono::milliseconds(650))return true;
        if(stage.complete&&now-stage.sent<std::chrono::milliseconds(150))return true;
        if(!begin_sequence())return true;
        stage.pending=NativeGuestStage::WorldPropsStage::Pending{current,std::move(rows),native_world_props_sampled,now,0,0};
        ++stage.sequence;stage.sent_incomplete=false;
    }
    auto& image=*stage.pending;
    if(!image.index){
        // A first send may have been deferred. Since no page entered
        // ENet, safely refresh the complete actual near-set from THIS source
        // and exact owner. Once page zero is sent every page is immutable.
        image.scope=current;image.rows=np::recipient_rows(source,actor.identity->body.position);
        image.source_at=native_world_props_sampled;image.started=now;
        if(now<image.source_at||now-image.source_at>=std::chrono::milliseconds(np::source_ttl_ms)){stage.pending.reset();return true;}
        image.source_age=std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-image.source_at).count());
    }
    const auto total=std::uint8_t(image.rows.size());
    for(unsigned n=0;n<2;++n){
        np::Page page{np::Op::page,image.scope,stage.sequence,image.source_age,total,image.index,{}};
        if(total)page.row=image.rows[image.index];
        const auto bytes=np::wire::encode(page);if(bytes.empty())return false;
        if(!probe_scene_room(peer,bytes.size()))break;
        if(!send_bytes(peer,bytes))return false;
        if(!total||++image.index==total){
            stage.last=std::move(image.rows);stage.pending.reset();stage.complete=true;stage.sent=now;break;
        }
    }
    return true;
}
bool service_native_world_props(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace np=native_world_props;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=np::wire::decode(d,n);
    if(server){
        if(!f||f->op!=np::Op::subscribe||f->scope.world!=ground_generation||!native_guest_actor_host_enabled)return true;
        const auto it=probes.find(e.peer);if(it==probes.end()||!it->second.native_guest_capable||!it->second.control)return true;
        auto& p=it->second;auto& c=*p.control;auto& a=c.native_guest;
        if(a.retired||!a.identity||!a.sequence||!observer_paired(e.peer,p,now)||!native_guest_source_current(c,now))return true;
        if(native_npc_identity::matches({*a.identity,c.input.key().serial,a.sequence},f->scope)&&!a.world_props.request)a.world_props.request=f->scope;
        return true;
    }
    if(e.peer!=remote||!native_world_props_guest_current(now))return true;
    if(!f)return false;
    if(f->op==np::Op::subscribe||!native_npc_identity::same_owner(*native_world_props_request,f->scope)||
       f->sequence<native_world_props_mirror.sequence()||(f->sequence==native_world_props_mirror.sequence()&&!f->index)||
       (f->sequence>native_world_props_mirror.sequence()&&f->index))return true;
    const auto& own=native_guest_actor_mirror.view();
    if(!native_npc_identity::matches({*own->row,own->grant,own->sequence},f->scope))return true;
    return native_world_props_mirror.apply({*own->row,own->grant,own->sequence},*f,now);
}
