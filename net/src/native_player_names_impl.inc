// Display names belong to the exact current managed grant, not an ordinary
// Ready member or a peer-supplied target. The shared stock world is unchanged.
bool flush_native_player_names(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace np=native_player_names;
    const auto ack=quest_marker_host_ack(peer,p,now);if(!ack)return true;
    auto& stage=p.control->native_guest.player_names;
    if(!stage.request||!np::follows(*stage.request,*ack)||stage.sequence==UINT32_MAX)return true;
    np::Rows rows;
    if(ground_open()&&!travel_frozen){
        const auto host_name=roster.find(self);
        if(host_preview_actor&&host_preview_actor->model&&p.host_preview_sent&&now>=host_preview_sampled&&
           now-host_preview_sampled<std::chrono::milliseconds(400)&&host_name!=roster.end()&&
           !host_name->second.nickname.empty()&&valid_nickname(host_name->second.nickname))
            rows.push_back({0,host_preview_actor->model,host_name->second.nickname});
        if(now>=companion_scene_sampled&&now-companion_scene_sampled<std::chrono::milliseconds(400))
            for(const auto& body:companion_scene_bodies){
                if(body.row.visual==ack->scope.grant||!body.row.model)continue;
                // The exact published native body, current managed role ACK
                // and source lease must all agree. Never index ordinary roster
                // by a companion's render serial or infer it from nickname.
                if(!std::any_of(p.companion_scene_last.begin(),p.companion_scene_last.end(),[&](const auto& r){return r.visual==body.row.visual&&r.model==body.row.model;}))continue;
                for(const auto& entry:probes){
                    const auto& source=entry.second;
                    if(!source.control||!source.control->lease.same_lifetime(body.lease))continue;
                    const auto other=quest_marker_host_ack(entry.first,source,now);
                    const auto& names=source.control->native_guest.player_names;
                    if(other&&body.row.visual==other->scope.grant&&names.request&&np::follows(*names.request,*other)&&
                       names.proposal&&!names.nickname.empty()&&valid_nickname(names.nickname))
                        rows.push_back({body.row.visual,body.row.model,names.nickname});
                    break;
                }
            }
    }
    // Old heartbeats keep labels current only after actual same-owner proof.
    // Membership/name change bypasses cadence; absent body means absent row.
    if(stage.sequence&&stage.sent_proposal==stage.proposal&&stage.last==rows&&now-stage.sent<std::chrono::milliseconds(500))return true;
    const auto bytes=np::wire::encode({*ack,np::Op::snapshot,stage.proposal,stage.sequence+1,stage.nickname,rows});
    if(bytes.empty()||!probe_scene_room(peer,bytes.size()))return true;
    if(!send_bytes(peer,bytes))return false;
    ++stage.sequence;stage.last=std::move(rows);stage.sent_proposal=stage.proposal;stage.sent=now;return true;
}
bool service_native_player_names(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace np=native_player_names;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=np::wire::decode(d,n);
    if(server){
        if(!f||f->op!=np::Op::subscribe)return true;
        const auto it=probes.find(e.peer);if(it==probes.end())return true;
        auto& p=it->second;const auto ack=quest_marker_host_ack(e.peer,p,now);
        if(!ack||!native_guest_dialogue::same_ack(f->ack,*ack))return true;
        auto& stage=p.control->native_guest.player_names;
        if(stage.request&&!np::follows(*stage.request,*ack))return true;
        if(f->proposal<=stage.proposal)return true; // duplicate/obsolete metadata cannot overwrite confirmed name
        if(stage.proposal&&now-stage.updated<std::chrono::milliseconds(500))return true;
        stage.request=*ack;stage.proposal=f->proposal;stage.nickname=f->nickname;stage.updated=now;return true;
    }
    if(e.peer!=remote||!native_player_names_request||!f||f->op!=np::Op::snapshot||!action_guest_retained(f->ack))return true;
    const auto retained=native_guest_role_mirror.view();if(!retained)return true;
    (void)native_player_names_mirror.apply(*native_player_names_request,*retained,*f,now);return true;
}
