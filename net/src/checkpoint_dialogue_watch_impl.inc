// The only selectable conversation is an actual current native stock UI
// or independently managed host-owned role. A watcher cannot claim choices.
using WatchConversation=remote_dialogue_watch::Conversation;
using WatchKey=remote_dialogue_watch::Key;
struct WatchHostSpeech{std::uint64_t agent{},visit{};std::string line;Clock::time_point at{};};
Clock::time_point checkpoint_watch_host_seen{};std::uint32_t checkpoint_watch_host_generation{};
std::uint64_t checkpoint_watch_host_visit{},checkpoint_watch_host_agent{};
std::optional<WatchHostSpeech> checkpoint_watch_speech;
std::optional<std::array<std::int32_t,3>> checkpoint_watch_host_position(Clock::time_point now)const{
    if(!checkpoint_attached_current()||!checkpoint_source_current()||!local_sequence||!local_pose.health||
       now<last_publish||now-last_publish>=std::chrono::milliseconds(400))return {};
    return local_pose.position;
}
std::optional<std::array<std::int32_t,3>> checkpoint_watch_peer_position(const CheckpointPeer& row,Clock::time_point now)const{
    const auto ack=checkpoint_dialogue_host_ack(row,now);if(!ack||!row.control.lane||!row.control.lane->sample.body.health)return {};
    return row.control.lane->sample.body.position;
}
bool checkpoint_watch_contact(std::uint64_t agent,const std::array<std::int32_t,3>& viewer,
    const std::array<std::int32_t,3>& leader,Clock::time_point now)const{
    namespace cw=remote_dialogue_watch;const auto a=campaign.agent(agent);
    return a&&live_npc(agent)&&a->life==AgentLife::alive&&a->level==level()&&a->kind==AgentKind::stalker&&
        agent_roster_host.complete&&agent_roster_host.epoch==ground_generation&&native_agent_roster_world==ground_generation&&
        now>=native_agent_roster_sampled&&now-native_agent_roster_sampled<std::chrono::milliseconds(600)&&
        cw::nearby(viewer,a->position)&&cw::nearby(leader,a->position)&&cw::nearby(viewer,leader);
}
std::optional<WatchConversation> checkpoint_watch_select(std::uint64_t viewer,const std::array<std::int32_t,3>& from,
    const std::optional<WatchKey>& key,Clock::time_point now)const{
    namespace cw=remote_dialogue_watch;namespace nd=native_guest_dialogue;
    if(!checkpoint_attached_current()||!checkpoint_source_current()||native_party_sleep_active())return {};
    std::optional<WatchConversation> selected;bool ambiguous=false;
    const auto add=[&](WatchConversation candidate){
        if(!cw::valid(candidate)||(key&&!key->matches(candidate)))return;
        if(!selected)selected=std::move(candidate);else ambiguous=true;
    };
    // Host leader: complete original CUITalkWnd captions stamped on the
    // actual UI owner frame. Local ordinary host pose, not guest input.
    if(viewer!=1&&!offer_owner&&offer.npc&&offer.level==level()&&offer.generation==checkpoint_watch_host_generation&&
       now>=checkpoint_watch_host_seen&&now-checkpoint_watch_host_seen<std::chrono::milliseconds(500)){
        const auto host=checkpoint_watch_host_position(now);
        if(host&&checkpoint_watch_contact(offer.npc,from,*host,now)){
            auto identity=roster.find(1);const auto name=identity!=roster.end()&&valid_nickname(identity->second.nickname)?identity->second.nickname:std::string("Host");
            WatchConversation v{1,offer.npc,checkpoint_watch_host_visit,offer.generation,name,offer.npc_label};
            for(const auto& option:offer.options)v.options.push_back(option.label);
            if(checkpoint_watch_speech&&checkpoint_watch_speech->agent==v.agent&&checkpoint_watch_speech->visit==v.visit&&now>=checkpoint_watch_speech->at&&
               now-checkpoint_watch_speech->at<remote_native_dialogue::event_ttl)v.selected=checkpoint_watch_speech->line;
            add(std::move(v));
        }
    }
    for(const auto& item:checkpoint_peers){
        const auto& row=item.second;const auto& d=row.dialogue;
        if(!row.control.lane||!checkpoint_dialogue_provider_current(row,now)||!nd::has_offer(d.current.status)||
           d.pending||d.inflight||d.response||d.recovery||now>=d.expires||!dialogue_contact(d.current.contact,now))continue;
        const auto leader=row.control.lane->lease.peer();if(leader==viewer||!leader||!d.reply_serial||!d.watch_visit)continue;
        const auto position=checkpoint_watch_peer_position(row,now);const auto ack=checkpoint_dialogue_host_ack(row,now);
        if(!position||!ack||!checkpoint_watch_contact(d.current.contact.agent,from,*position,now))continue;
        std::string name="P"+std::to_string(leader);
        if(row.control.party_subscription&&native_player_names::follows(row.control.party_subscription->ack,*ack)&&valid_nickname(row.control.party_subscription->nickname))
            name=row.control.party_subscription->nickname;
        // An offered NPC-first opening is a private Begin receipt,
        // not an accepted member speech event or public watched reply.
        // Preserve the actual later selected speech and NPC response only.
        const auto speech=nd::accepted(d.current.status)&&!d.current.selected.empty();
        WatchConversation v{leader,d.current.contact.agent,d.watch_visit,d.current.token,name,d.current.contact.npc,
            speech?d.current.selected:std::string{},speech?d.current.npc_reply:std::string{},d.current.options};
        add(std::move(v));
    }
    // Do not change to another leader or choose among ambiguous talks on
    // the watcher's behalf. Leave and explicitly rejoin to select anew.
    return ambiguous?std::nullopt:selected;
}
bool checkpoint_watch_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_dialogue_watch::Frame frame,bool& sent){
    namespace cw=remote_dialogue_watch;namespace ra=remote_member_auth;sent=false;
    const auto payload=cw::wire::payload(frame);if(!peer||payload.empty())return false;
    if(!bulk_room(peer,payload.size()+32)||!probe_scene_room(peer,payload.size()+32))return true;
    const auto tag=grant.sign(cw::host_to_guest(frame.op)?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        frame.serial,payload.data(),payload.size());if(!tag)return false;frame.tag=*tag;
    if(!send_bytes(peer,cw::wire::encode(frame),0))return false;sent=true;return true;
}
bool service_checkpoint_dialogue_watch(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace cw=remote_dialogue_watch;namespace nd=native_guest_dialogue;namespace ra=remote_member_auth;
    const auto packet=cw::wire::decode(d,n);if(!packet||event.channelID!=0)return false;
    const auto payload=cw::wire::payload(*packet);if(payload.empty())return false;const auto now=Clock::now();
    if(server){
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end()||cw::host_to_guest(packet->op))return false;
        auto& row=found->second;auto& state=row.control.watch;const auto* grant=checkpoint_host_grant(row);const auto ack=checkpoint_dialogue_host_ack(row,now,false);
        // Presentation ingress may cross a short solver ACK-age gap.
        // Consume only an authenticated exact old owner's toggle; never
        // choose a conversation or create a role from a retained ACK.
        const auto* lane=row.control.lane?&*row.control.lane:nullptr;
        auto retained=lane&&lane->lease.alive()&&lane->role.alive()&&lane->body.alive()&&lane->acknowledged&&
            row.native.phase==CheckpointNativePhase::active&&row.native.owner.alive()&&lane->role.role_lifetime_matches(row.native.owner)?
            std::optional<native_guest_role::Frame>(lane->acknowledged->frame):std::nullopt;
        if(retained)retained->op=native_guest_role::Op::acknowledge;
        if(!grant||!retained||!row.selected||!(packet->checkpoint==row.selected->offer.token)||packet->request!=row.native.request_serial||
           state.request==UINT64_MAX||packet->serial!=state.request+1||!nd::receipt_ack_follows(packet->ack,*retained)||
           !grant->verify(ra::Direction::guest_to_host,packet->serial,payload.data(),payload.size(),packet->tag))return false;
        state.request=packet->serial;state.joined=packet->op==cw::Op::join;state.key.reset();state.pending.reset();state.sent.reset();state.offset=0;state.publication=0;state.at={};
        if(state.joined&&ack&&!nd::has_offer(row.dialogue.current.status)&&!row.dialogue.inflight&&!row.dialogue.pending){
            const auto from=checkpoint_watch_peer_position(row,now);
            if(from)if(const auto value=checkpoint_watch_select(row.control.lane->lease.peer(),*from,{},now))state.key=WatchKey{value->leader,value->agent,value->visit};
        }
        return true;
    }
    if(event.peer!=remote||!cw::host_to_guest(packet->op)||!checkpoint_motion_guest||!checkpoint_selected)return false;
    const auto* grant=checkpoint_guest_grant();const auto ack=checkpoint_dialogue_guest_ack(now,false);auto& local=*checkpoint_motion_guest;auto& state=local.watch;
    auto retained=local.acknowledged?std::optional<native_guest_role::Frame>(local.acknowledged->grant):std::nullopt;
    if(retained)retained->op=native_guest_role::Op::acknowledge;
    if(!grant||!retained||checkpoint_native.phase!=CheckpointNativePhase::active||!(packet->checkpoint==checkpoint_selected->offer.token)||packet->request!=checkpoint_native.request_serial||
       !nd::receipt_ack_follows(packet->ack,*retained)||state.received==UINT64_MAX||packet->serial!=state.received+1||packet->basis>state.request||
       !grant->verify(ra::Direction::host_to_guest,packet->serial,payload.data(),payload.size(),packet->tag))return false;
    ++state.received;
    // Reliable prior-subscription pages may be in flight when leaving.
    // They never repopulate the current voluntary watch.
    if(packet->basis!=state.request||!state.joined)return true;
    if(!ack){state.mirror.clear();state.skipping=true;return true;}
    if(packet->op==cw::Op::withdraw||!packet->offset)state.skipping=false;
    if(state.skipping)return true; // never reconstruct a partial gap as a full original list
    return state.mirror.apply(*packet,now);
}
bool flush_checkpoint_dialogue_watch(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,Clock::time_point now,bool& blocked){
    namespace cw=remote_dialogue_watch;namespace nd=native_guest_dialogue;blocked=false;
    auto& state=row.control.watch;if(!state.joined||!state.request)return true;
    const auto ack=checkpoint_dialogue_host_ack(row,now);if(!ack||!row.selected)return true;
    std::optional<WatchConversation> candidate;
    if(state.key&&!nd::has_offer(row.dialogue.current.status)&&!row.dialogue.pending&&!row.dialogue.inflight){
        if(auto from=checkpoint_watch_peer_position(row,now))candidate=checkpoint_watch_select(row.control.lane->lease.peer(),*from,state.key,now);
    }
    if(state.pending&&(!candidate||!(*candidate==*state.pending))){state.pending.reset();state.publication=0;state.offset=0;}
    if(!state.pending){
        const bool same=(!candidate&&!state.sent)||(candidate&&state.sent&&*candidate==*state.sent);
        if(same&&state.at!=Clock::time_point{}&&now>=state.at&&now-state.at<std::chrono::milliseconds(800))return true;
        if(candidate){state.pending=*candidate;state.offset=0;state.publication=state.sequence+1;}
    }
    if(state.sequence==UINT64_MAX)return false;
    cw::Frame frame{cw::Op::withdraw,row.selected->offer.token,ack->scope.token,row.native.request_serial,state.sequence+1,state.request,0,*ack};
    if(state.pending)frame=cw::page(std::move(frame),*state.pending,state.offset,state.publication);
    bool sent=false;if(!checkpoint_watch_send(peer,grant,std::move(frame),sent))return false;
    if(!sent){blocked=true;return true;}++state.sequence;
    if(state.pending){
        state.offset=std::min(state.pending->options.size(),state.offset+cw::per_page);
        if(state.offset==state.pending->options.size()){state.sent=std::move(state.pending);state.pending.reset();state.offset=0;state.publication=0;state.at=now;}
    }else{state.sent.reset();state.at=now;}
    return true;
}
