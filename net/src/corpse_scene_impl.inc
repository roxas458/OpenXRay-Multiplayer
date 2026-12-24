std::shared_ptr<const corpse_pose::Image> corpse_image;
Clock::time_point corpse_sampled{},corpse_observed{},corpse_received{};
std::uint32_t corpse_sequence{};
corpse_pose::Mirror corpse_mirror;
bool corpse_requested=false;
bool flush_corpse_scene(ENetPeer* peer,Probe& p,Clock::time_point now){
    if((!p.corpse_capable&&!native_guest_visual_current(peer,p,now))||!p.control||!p.offered||!observer_lease_current(peer,p,p.control->lease,now))return true;
    const auto permit=p.control->input.current(millis(now));if(!permit)return true;
    if(p.corpse_grant!=permit->key.serial){
        // No old cached corpse can acquire a successor body's new grant.
        p.corpse_grant=permit->key.serial;p.corpse_sent=corpse_sequence;p.corpse_pending.reset();p.corpse_index=0;return true;
    }
    if(!corpse_image||now-corpse_observed>=std::chrono::milliseconds(400))return true;
    if(p.corpse_pending&&(p.corpse_pending->rows!=corpse_image->rows||
       now-p.corpse_started>=std::chrono::milliseconds(600))){
        p.corpse_sent=p.corpse_pending->sequence;
        p.corpse_pending.reset();p.corpse_index=0;
    }
    if(!p.corpse_pending){
        if(p.corpse_sent==corpse_image->sequence)return true;
        p.corpse_pending=corpse_image;p.corpse_index=0;p.corpse_started=now;
    }
    const auto image=p.corpse_pending;const auto total=std::uint8_t(image->rows.size());
    for(unsigned i=0;i<2&&peer->reliableDataInTransit<12288&&enet_list_size(&peer->outgoingCommands)<24;++i){
        corpse_pose::Page page{*p.offered,p.corpse_grant,image->sequence,total,p.corpse_index,{}};
        if(total)page.row=image->rows[p.corpse_index];
        if(!send_bytes(peer,corpse_pose::wire::encode(page)))return false;
        if(!total||++p.corpse_index==total){p.corpse_sent=image->sequence;p.corpse_pending.reset();break;}
    }
    return true;
}
