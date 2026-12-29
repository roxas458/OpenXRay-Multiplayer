// The metadata slice is separately signed and typed; it cannot inject an
// ordinary OV3/9/10 packet into the host or mutate any native actor.
bool checkpoint_scene_detail_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_live_scene::detail::Frame frame){
    namespace rd=remote_live_scene::detail;namespace ra=remote_member_auth;
    if(!peer||rd::channel(frame.op,frame.serial)>=peer->channelCount)return false;
    const auto payload=rd::wire::payload(frame);if(payload.empty())return false;
    const bool display=frame.op==rd::Op::snapshot;
    std::optional<enet_uint32> flags;
    if(display){flags=checkpoint_disposable_budget::display_flags(peer,rd::channel(frame.op,frame.serial),payload.size()+32,24);if(!flags)return false;}
    else if(!bulk_room(peer,payload.size()+32))return false;
    const auto tag=grant.sign(display?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        frame.serial,payload.data(),payload.size());if(!tag)return false;frame.tag=*tag;
    auto bytes=rd::wire::encode(frame);if(bytes.empty())return false;
    if(!display)return send_bytes(peer,bytes,rd::channel(frame.op,frame.serial));
    auto* packet=enet_packet_create(bytes.data(),bytes.size(),*flags);
    if(!packet)return false;
    if(enet_peer_send(peer,static_cast<enet_uint8>(rd::channel(frame.op,frame.serial)),packet)!=0){enet_packet_destroy(packet);return false;}
    return true;
}
bool service_checkpoint_native_scene_detail(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace rd=remote_live_scene::detail;namespace rs=remote_live_scene;namespace ra=remote_member_auth;
    const auto frame=rd::wire::decode(d,n);if(!frame||event.channelID!=rd::channel(frame->op,frame->serial))return false;
    const auto payload=rd::wire::payload(*frame);if(payload.empty())return false;
    const auto now=Clock::now();
    if(server){
        if(frame->op!=rd::Op::subscribe)return false;
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end())return false;
        auto& row=found->second;const auto* grant=checkpoint_host_grant(row);
        if(!grant||!row.selected||!(frame->checkpoint==row.selected->offer.token)||frame->request!=row.native.request_serial||
           !grant->verify(ra::Direction::guest_to_host,frame->serial,payload.data(),payload.size(),frame->tag))return false;
        if(!checkpoint_scene_host_open(row,now))return true;
        auto& state=row.control;const auto& proof=state.lane->acknowledged->frame;
        if(!state.scene_subscription||!state.scene_sequence||frame->scene>state.scene_sequence||
           !rs::follows_grant(*state.scene_subscription,frame->role))return false;
        if(!rs::same_grant(proof,frame->role))return checkpoint_scene_read_retry(*state.lane,frame->role,now);
        if(frame->serial<=state.detail_request_serial)return true;
        if(state.detail_subscription&&!rs::follows_grant(*state.detail_subscription,frame->role))return false;
        if(!state.detail_subscription)state.detail_subscription=frame->role;
        state.detail_request_serial=frame->serial;return true;
    }
    if(event.peer!=remote||frame->op!=rd::Op::snapshot||!checkpoint_selected||!checkpoint_motion_guest||
       !(frame->checkpoint==checkpoint_selected->offer.token)||frame->request!=checkpoint_native.request_serial)return false;
    const auto* grant=checkpoint_guest_grant();
    if(!grant||!grant->verify(ra::Direction::host_to_guest,frame->serial,payload.data(),payload.size(),frame->tag))return false;
    auto& local=*checkpoint_motion_guest;
    if(!local.detail_subscription||!checkpoint_scene_guest_open(now))return true;
    if(local.detail_mirror.seen(frame->serial))return true;
    if(!rs::follows_grant(*local.detail_subscription,frame->role)||
       !rs::follows_grant(frame->role,local.acknowledged->grant)||
       frame->role.scope.identity.member!=grant->binding().player())return false;
    const auto scene=local.scene_mirror.fresh(now);
    // Independent disposable detail channel may cross the OY parent.
    // The mirror stages only one future parent, preserving real receipt age.
    return local.detail_mirror.receive(*frame,scene,local.scene_mirror.sequence(),now);
}
void checkpoint_scene_detail_publish(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,
       const remote_live_scene::Frame& scene,const std::map<std::uint64_t,native_combat::Row>& stock,const native_npc_identity::Communities& communities,Clock::time_point now){
    namespace rd=remote_live_scene::detail;namespace rs=remote_live_scene;
    namespace ni=native_npc_identity;namespace nc=native_combat;namespace np=native_npc_perception;
    auto& state=row.control;
    if(!scene.roster||!scene.roster->complete||!state.detail_subscription||
       !rs::follows_grant(*state.detail_subscription,scene.role)||!checkpoint_scene_host_open(row,now))return;
    // Rank the actual living rows nearest this recipient. Every available
    // slice owns names and gear absence as well as positive observations.
    auto nearest=scene.living;const auto center=state.lane->sample.body.position;
    const auto dist=[&](const npc_scene::Row& r){return corpse_pose::distance_cm2(center,r.cm);};
    std::sort(nearest.begin(),nearest.end(),[&](const auto& a,const auto& b){
        const auto x=dist(a),y=dist(b);return x==y?a.id<b.id:x<y;});
    const auto& cycle_source=checkpoint_scene_cycles;
    const bool cycle_current=cycle_source.world==ground_generation&&now>=cycle_source.at&&
        now-cycle_source.at<std::chrono::milliseconds(np::cycle_ttl_ms);
    const auto age=cycle_current?std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-cycle_source.at).count()):std::uint16_t(0);
    const auto page_count=(std::max)(std::size_t{1},(nearest.size()+rd::page_size-1)/rd::page_size);
    if(page_count>rd::max_pages)return;
    const auto start=state.detail_next_page&&state.detail_next_page<page_count?state.detail_next_page:std::size_t{1};
    std::size_t deferred=0;
    for(std::size_t order=0;order<page_count;++order){
        if(state.detail_sequence==UINT32_MAX)break;
        const auto page_index=rd::page_rank(order,start,page_count);
        const auto offset=page_index*rd::page_size;
        const auto count=std::min<std::size_t>(rd::page_size,nearest.size()-offset);
        npc_scene::Rows page(nearest.begin()+offset,nearest.begin()+offset+count);
        std::sort(page.begin(),page.end(),[](const auto& a,const auto& b){return a.id<b.id;});
        rd::Frame frame{rd::Op::snapshot,scene.checkpoint,scene.request,std::uint64_t(state.detail_sequence)+1,
            std::uint32_t(scene.serial),scene.role};
        const auto owner=rs::scope(scene.role.scope);const auto serial=std::uint32_t(frame.serial);
        frame.identity=ni::Page{ni::Op::snapshot_community,owner,serial,std::uint16_t(count),0,{}};
        frame.gear=nc::Frame{nc::Op::weapon_mount_snapshot,owner,serial,{},{}};
        frame.motion=np::Frame{np::Op::sight_snapshot,owner,serial,age,{}};
        const auto include_gear=[&](std::uint64_t id,std::uint64_t model){
            const auto it=stock.find(id);if(it==stock.end()||it->second.model!=model)return;
            frame.gear->rows.push_back(it->second);frame.gear->source_age_ms.push_back(0); // captured in this actual owner census
        };
        if(!offset&&scene.host){frame.host_model=scene.host->model;include_gear(0,frame.host_model);}
        for(const auto& pose:page){
            const auto a=campaign.agent(pose.id);
            if(!a||!valid_agent(*a)||a->life!=AgentLife::alive||a->level!=scene.roster->level||
               a->position!=pose.cm||a->yaw!=pose.yaw)return;
            // Exact same owner-frame census supplies optional faction only
            // for this proven living stalker incarnation; never derive it
            // from its model, stock section, relation or story number.
            const auto faction=communities.find(pose.id);
            const auto community=a->kind==AgentKind::stalker&&faction!=communities.end()?faction->second:0;
            const ni::Row identity{pose.id,pose.model,a->section,a->kind,a->story,a->name,community};
            if(!ni::valid(identity))return;
            frame.identity->rows.push_back(identity);include_gear(pose.id,pose.model);
            if(cycle_current){
                const auto it=std::lower_bound(cycle_source.rows.begin(),cycle_source.rows.end(),pose.id,
                    [](const auto& r,std::uint64_t id){return r.id<id;});
                if(it!=cycle_source.rows.end()&&it->id==pose.id&&it->model==pose.model){
                    // The native capture owns the observed stock blend(s).
                    // Never infer an enemy target from the remote player's ID.
                    const auto projection=np::for_recipient(*it,scene.role.scope.identity,true,true,true,true,true);
                    if(np::valid(projection))frame.motion->rows.push_back(projection);
                }
            }
        }
        if(!rd::valid(frame))return;
        if(!checkpoint_scene_detail_send(peer,grant,std::move(frame))){
            // Do not let a near/heavy page that cannot fit strand every
            // smaller independently signed page behind it. The first
            // missed FAR page keeps its next turn on a new actual parent;
            // the nearest page is offered first on every parent anyway.
            if(page_index&&!deferred)deferred=page_index;
            continue;
        }
        ++state.detail_sequence;
        if(!page_index)state.detail_near_sequence=state.detail_sequence;
        if(page_index&&!deferred)state.detail_next_page=page_index+1<page_count?page_index+1:1;
    }
    if(deferred)state.detail_next_page=deferred;
}
