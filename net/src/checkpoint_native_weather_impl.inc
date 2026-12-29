// OZ: a distinct signed host weather/clock path, no generic inner packet.
bool checkpoint_weather_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_live_weather::Frame frame){
    namespace rs=remote_live_weather;namespace ra=remote_member_auth;
    if(!peer||rs::channel(frame.op)>=peer->channelCount)return false;
    const auto payload=rs::wire::payload(frame);if(payload.empty())return false;
    const bool display=frame.op==rs::Op::snapshot;
    std::optional<enet_uint32> flags;
    if(display){flags=checkpoint_disposable_budget::display_flags(peer,rs::channel(frame.op),payload.size()+32,16);if(!flags)return false;}
    else if(!bulk_room(peer,payload.size()+32))return false;
    const auto tag=grant.sign(display?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        frame.serial,payload.data(),payload.size());if(!tag)return false;frame.tag=*tag;
    auto bytes=rs::wire::encode(frame);if(bytes.empty())return false;
    if(!display)return send_bytes(peer,bytes,rs::channel(frame.op));
    // A small complete disposable observation cannot block role/control.
    auto* packet=enet_packet_create(bytes.data(),bytes.size(),*flags);
    if(!packet)return false;
    if(enet_peer_send(peer,static_cast<enet_uint8>(rs::channel(frame.op)),packet)!=0){enet_packet_destroy(packet);return false;}
    return true;
}
// Called only by Endpoint::observe_environment after replacing its actual
// native host sample. Never retransmit a previous map/checkpoint sky or
// extend an existing observation because a subscription was retried.
void publish_checkpoint_native_weather(const EnvironmentState& actual,Clock::time_point sampled,const remote_live_weather::HostExtras& extra)noexcept{
    namespace rw=remote_live_weather;
    try{
        const auto now=Clock::now();
        if(!checkpoint_attached_current()||!checkpoint_source_current()||!sky||!(*sky==actual)||sky_at!=sampled||
           actual.level!=level()||!valid_environment(actual)||now<sampled||
           now-sampled>std::chrono::milliseconds(rw::max_source_age))return;
        for(auto& item:checkpoint_peers){
            auto& row=item.second;auto& state=row.control;
            if(item.first->host!=checkpoint_listener||item.first->state!=ENET_PEER_STATE_CONNECTED||
               !state.weather_subscription||!checkpoint_scene_host_open(row,now)||state.weather_sequence==UINT64_MAX||
               actual.revision<=state.weather_revision)continue;
            const auto& proof=state.lane->acknowledged->frame;
            if(!remote_live_scene::follows_grant(*state.weather_subscription,proof))continue;
            const auto* grant=checkpoint_host_grant(row);if(!grant)continue;
            rw::Frame frame{rw::Op::snapshot,row.selected->offer.token,row.native.request_serial,
                state.weather_sequence+1,proof,actual,
                static_cast<std::uint16_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now-sampled).count())};
            frame.stage_protocol=state.weather_stage_protocol;frame.av_protocol=state.weather_av_protocol;
            if(frame.stage_protocol){
                if(extra.stage&&rw::valid(*extra.stage)&&actual.effect=="fx_surge_day_3")frame.stage=extra.stage;
                if(frame.stage&&!frame.av_protocol)frame.stage->rumble=rw::RumbleGain::unknown;
                frame.outcome=rw::personal(extra,proof);
            }
            if(checkpoint_weather_send(item.first,*grant,std::move(frame))){
                ++state.weather_sequence;state.weather_revision=actual.revision;
            }
        }
    }catch(...){/* Optional presentation never retires an actual role. */}
}
bool service_checkpoint_native_weather(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace rs=remote_live_weather;namespace ra=remote_member_auth;
    const auto frame=rs::wire::decode(d,n);if(!frame||event.channelID!=rs::channel(frame->op))return false;
    const auto payload=rs::wire::payload(*frame);if(payload.empty())return false;
    const auto now=Clock::now();
    if(server){
        if(frame->op!=rs::Op::subscribe)return false; // no guest weather/clock authority
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end())return false;
        auto& row=found->second;const auto* grant=checkpoint_host_grant(row);
        if(!grant||!row.selected||!(frame->checkpoint==row.selected->offer.token)||frame->request!=row.native.request_serial||
           !grant->verify(ra::Direction::guest_to_host,frame->serial,payload.data(),payload.size(),frame->tag))return false;
        if(!checkpoint_scene_host_open(row,now))return true; // expired read intent, never create role
        auto& lane=*row.control.lane;
        if(!remote_live_scene::same_grant(lane.acknowledged->frame,frame->role))
            return checkpoint_scene_read_retry(lane,frame->role,now); // stale read intent, no admission
        auto& state=row.control;
        if(frame->serial<=state.weather_request_serial)return true;
        if(state.weather_subscription&&(!remote_live_scene::follows_grant(*state.weather_subscription,frame->role)||state.weather_stage_protocol!=frame->stage_protocol||state.weather_av_protocol!=frame->av_protocol))return false;
        if(!state.weather_subscription){state.weather_subscription=frame->role;state.weather_stage_protocol=frame->stage_protocol;state.weather_av_protocol=frame->av_protocol;}
        state.weather_request_serial=frame->serial;return true;
    }
    if(event.peer!=remote||frame->op!=rs::Op::snapshot||!checkpoint_selected||!checkpoint_motion_guest||
       !(frame->checkpoint==checkpoint_selected->offer.token)||frame->request!=checkpoint_native.request_serial)return false;
    const auto* grant=checkpoint_guest_grant();
    if(!grant||!grant->verify(ra::Direction::host_to_guest,frame->serial,payload.data(),payload.size(),frame->tag))return false;
    auto& local=*checkpoint_motion_guest;
    if(!local.weather_subscription||!checkpoint_scene_guest_open(now))return true;
    if(frame->serial<=local.weather_mirror.sequence())return true; // authenticated disposable replay/ordering
    if(!remote_live_scene::follows_grant(*local.weather_subscription,frame->role)||
       !remote_live_scene::follows_grant(frame->role,local.acknowledged->grant)||
       frame->role.scope.identity.member!=grant->binding().player())return false;
    return local.weather_mirror.apply(*frame,campaign_level_id(local.admitted.target.adapter),now);
}
