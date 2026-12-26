// Host-only actual settled source pool; this may have more rows than one
// recipient's ordinary ON corpse image. No wire bound or client decoder changes.
std::shared_ptr<const corpse_pose::Image> corpse_image;
Clock::time_point corpse_sampled{},corpse_observed{};
std::uint32_t corpse_sequence{};
corpse_pose::Mirror corpse_mirror;
bool corpse_requested=false;
std::optional<corpse_pose::Position> corpse_interest(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!p.control||!p.offered||!observer_lease_current(peer,p,p.control->lease,now)||
       !p.control->input.current(millis(now)))return {};
    // Native recipients use their actual current source actor; the legacy
    // observer uses only recent exact host feedback from its own body.
    if(native_guest_visual_current(peer,p,now)){
        const auto& body=p.control->native_guest.identity->body;
        return companion_input::valid(body)?std::optional<corpse_pose::Position>(body.position):std::nullopt;
    }
    const auto& c=*p.control;
    if(!p.corpse_capable||!c.observed_body||now<c.observed_body_at||
       now-c.observed_body_at>=std::chrono::milliseconds(companion_input::hold_ms)||!companion_input::valid(*c.observed_body))return {};
    return c.observed_body->position;
}
static void abandon_corpse_pending(Probe& p)noexcept{
    p.corpse_pending.reset();p.corpse_pending_source=0;p.corpse_index=0;
}
bool flush_corpse_scene(ENetPeer* peer,Probe& p,Clock::time_point now){
    if((!p.corpse_capable&&!native_guest_visual_current(peer,p,now))||!p.control||!p.offered||
       !observer_lease_current(peer,p,p.control->lease,now)){abandon_corpse_pending(p);return true;}
    const auto permit=p.control->input.current(millis(now));if(!permit){abandon_corpse_pending(p);return true;}
    if(p.corpse_grant!=permit->key.serial){
        // No old cached corpse can acquire a successor body's new grant.
        p.corpse_grant=permit->key.serial;p.corpse_floor=corpse_sequence;
        p.corpse_sent=p.corpse_pending_source=p.corpse_ranked_source=0;
        p.corpse_pending.reset();p.corpse_last.reset();p.corpse_center.reset();p.corpse_ranked.clear();p.corpse_index=0;return true;
    }
    const auto center=corpse_interest(peer,p,now);
    if(!center||!corpse_image||corpse_image->sequence<=p.corpse_floor||now<corpse_observed||
       now-corpse_observed>=std::chrono::milliseconds(400)){abandon_corpse_pending(p);return true;}
    // No repeated skeletal-pose validation or ranking on a transport
    // heartbeat for an unchanged actual source and recipient position.
    if(p.corpse_ranked_source!=corpse_image->sequence||!p.corpse_center||*p.corpse_center!=*center){
        p.corpse_ranked=corpse_pose::recipient_rows(corpse_image->rows,*center);
        p.corpse_ranked_source=corpse_image->sequence;p.corpse_center=center;
    }
    const auto& rows=p.corpse_ranked;
    // Complete an already-started immutable image despite recipient
    // movement or unrelated source additions, but only while EVERY pending
    // pose remains exact in the current fresh complete host source. Never
    // restart its original page clock or complete a withdrawn/changed body.
    // The guest independently hides corpses outside current render radius.
    if(p.corpse_pending&&(!corpse_pose::contains_exact_source(corpse_image->rows,p.corpse_pending->rows)||now<p.corpse_started||
       now-p.corpse_started>=std::chrono::milliseconds(600))){
        abandon_corpse_pending(p);
    }
    if(!p.corpse_pending){
        if(p.corpse_sent==corpse_image->sequence&&p.corpse_last&&p.corpse_last->rows==rows)return true;
        if(p.corpse_wire_sequence==UINT32_MAX)return true;
        p.corpse_pending=std::make_shared<const corpse_pose::Image>(corpse_pose::Image{++p.corpse_wire_sequence,rows});
        p.corpse_pending_source=corpse_image->sequence;p.corpse_index=0;p.corpse_started=now;
    }
    const auto image=p.corpse_pending;const auto total=std::uint8_t(image->rows.size());
    for(unsigned i=0;i<2&&probe_scene_room(peer);++i){
        corpse_pose::Page page{*p.offered,p.corpse_grant,image->sequence,total,p.corpse_index,{}};
        if(total)page.row=image->rows[p.corpse_index];
        if(!send_bytes(peer,corpse_pose::wire::encode(page)))return false;
        if(!total||++p.corpse_index==total){
            p.corpse_sent=p.corpse_pending_source;p.corpse_last=image;p.corpse_pending.reset();p.corpse_pending_source=0;break;
        }
    }
    return true;
}
