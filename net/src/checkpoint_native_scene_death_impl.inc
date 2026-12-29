bool checkpoint_scene_death_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_live_scene::death::Frame frame){
    namespace rd=remote_live_scene::death;namespace ra=remote_member_auth;
    if(!peer||rd::channel(frame.op)>=peer->channelCount)return false;
    const auto payload=rd::wire::payload(frame);if(payload.empty())return false;
    const bool display=frame.op==rd::Op::snapshot;
    std::optional<enet_uint32> flags;
    if(display){flags=checkpoint_disposable_budget::display_flags(peer,rd::channel(frame.op),payload.size()+32,24);if(!flags)return false;}
    else if(!bulk_room(peer,payload.size()+32))return false;
    const auto tag=grant.sign(display?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        frame.serial,payload.data(),payload.size());if(!tag)return false;frame.tag=*tag;
    auto bytes=rd::wire::encode(frame);if(bytes.empty())return false;
    if(!display)return send_bytes(peer,bytes,rd::channel(frame.op));
    // Entire settled rig(s) and finite phase rows, never a partial corpse.
    auto* packet=enet_packet_create(bytes.data(),bytes.size(),*flags);
    if(!packet)return false;
    if(enet_peer_send(peer,static_cast<enet_uint8>(rd::channel(frame.op)),packet)!=0){enet_packet_destroy(packet);return false;}
    return true;
}
bool service_checkpoint_native_scene_death(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace rd=remote_live_scene::death;namespace rs=remote_live_scene;namespace ra=remote_member_auth;
    const auto frame=rd::wire::decode(d,n);if(!frame||event.channelID!=rd::channel(frame->op))return false;
    const auto payload=rd::wire::payload(*frame);if(payload.empty())return false;
    const auto now=Clock::now();
    if(server){
        if(frame->op!=rd::Op::subscribe)return false; // no peer death claim or corpse creation
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end())return false;
        auto& row=found->second;const auto* grant=checkpoint_host_grant(row);
        if(!grant||!row.selected||!(frame->checkpoint==row.selected->offer.token)||frame->request!=row.native.request_serial||
           !grant->verify(ra::Direction::guest_to_host,frame->serial,payload.data(),payload.size(),frame->tag))return false;
        if(!checkpoint_scene_host_open(row,now))return true;
        auto& state=row.control;const auto& proof=state.lane->acknowledged->frame;
        if(!state.scene_subscription||!state.scene_sequence||frame->scene>state.scene_sequence||
           !rs::follows_grant(*state.scene_subscription,frame->role))return false;
        if(!rs::same_grant(proof,frame->role))return checkpoint_scene_read_retry(*state.lane,frame->role,now);
        if(frame->serial<=state.death_request_serial)return true;
        if(state.death_subscription&&!rs::follows_grant(*state.death_subscription,frame->role))return false;
        if(!state.death_subscription)state.death_subscription=frame->role;
        state.death_request_serial=frame->serial;return true;
    }
    if(event.peer!=remote||frame->op!=rd::Op::snapshot||!checkpoint_selected||!checkpoint_motion_guest||
       !(frame->checkpoint==checkpoint_selected->offer.token)||frame->request!=checkpoint_native.request_serial)return false;
    const auto* grant=checkpoint_guest_grant();
    if(!grant||!grant->verify(ra::Direction::host_to_guest,frame->serial,payload.data(),payload.size(),frame->tag))return false;
    auto& local=*checkpoint_motion_guest;
    if(!local.death_subscription||!checkpoint_scene_guest_open(now))return true;
    if(frame->serial<=local.death_mirror.sequence())return true;
    if(!rs::follows_grant(*local.death_subscription,frame->role)||
       !rs::follows_grant(frame->role,local.acknowledged->grant)||
       frame->role.scope.identity.member!=grant->binding().player())return false;
    return local.death_mirror.receive(*frame,local.scene_mirror.fresh(now),std::uint32_t(local.scene_mirror.sequence()),now);
}
void checkpoint_scene_death_publish(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,
       const remote_live_scene::Frame& scene,const remote_live_scene::NativeDeathSamples& dying,
       const corpse_pose::Rows& corpses,Clock::time_point now){
    namespace rd=remote_live_scene::death;namespace rs=remote_live_scene;namespace nc=native_combat;namespace cp=corpse_pose;
    auto& state=row.control;
    if(!scene.roster||!scene.roster->complete||!state.death_subscription||state.death_sequence==UINT32_MAX||
       !rs::follows_grant(*state.death_subscription,scene.role)||!checkpoint_scene_host_open(row,now))return;
    if(dying.size()>max_campaign_agents||corpses.size()>cp::max_source_rows)return;
    const auto center=state.lane->sample.body.position;
    auto settled=cp::recipient_rows(corpses,center);
    // Re-rank before applying the smaller whole-packet corpse budget.
    std::sort(settled.begin(),settled.end(),[&](const auto& a,const auto& b){
        const auto x=cp::distance_cm2(center,a.root_cm),y=cp::distance_cm2(center,b.root_cm);return x==y?a.id<b.id:x<y;});
    if(settled.size()>rd::max_corpses)settled.resize(rd::max_corpses);
    std::sort(settled.begin(),settled.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    for(const auto& corpse:settled){
        const auto a=campaign.agent(corpse.id);
        if(!a||a->life!=AgentLife::dead||a->level!=scene.roster->level||a->position!=corpse.root_cm||!cp::valid(corpse))return;
    }
    std::vector<rs::NativeDeathSample> ranked;std::set<std::uint64_t> seen;
    for(const auto& sample:dying){
        if(!rs::valid(sample)||!seen.insert(sample.row.id).second)return;
        const auto a=campaign.agent(sample.row.id);
        if(!a||a->life!=AgentLife::dead||a->level!=scene.roster->level||a->position!=sample.row.cm||a->yaw!=sample.row.yaw)return;
        if(sample.observed==Clock::time_point{}||now<sample.observed||
           now-sample.observed>=std::chrono::milliseconds(nc::source_ttl_ms)||
           cp::distance_cm2(center,sample.row.cm)>cp::relevance_cm*cp::relevance_cm||
           std::any_of(corpses.begin(),corpses.end(),[&](const auto& c){return c.id==sample.row.id;}))continue;
        ranked.push_back(sample);
    }
    std::sort(ranked.begin(),ranked.end(),[&](const auto& a,const auto& b){
        const auto x=cp::distance_cm2(center,a.row.cm),y=cp::distance_cm2(center,b.row.cm);return x==y?a.row.id<b.row.id:x<y;});
    if(ranked.size()>rd::max_dying)ranked.resize(rd::max_dying);
    std::sort(ranked.begin(),ranked.end(),[](const auto& a,const auto& b){return a.row.id<b.row.id;});
    rd::Frame frame{rd::Op::snapshot,scene.checkpoint,scene.request,std::uint64_t(state.death_sequence)+1,
        std::uint32_t(scene.serial),scene.role};
    frame.dying=nc::Frame{nc::Op::timed_snapshot,rs::scope(scene.role.scope),std::uint32_t(frame.serial),{},{}};
    for(const auto& sample:ranked){
        frame.dying->rows.push_back(sample.row);
        frame.dying->source_age_ms.push_back(std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-sample.observed).count()));
        frame.phases.push_back(sample.phase);
    }
    frame.corpses=std::move(settled);
    if(rd::valid(frame)&&checkpoint_scene_death_send(peer,grant,std::move(frame)))++state.death_sequence;
}
