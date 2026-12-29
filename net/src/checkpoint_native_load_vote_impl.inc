std::optional<std::vector<CheckpointLoadVoteMember>> checkpoint_load_vote_cohort(Clock::time_point now,bool require_fresh=true,std::uint64_t pending_pair=0)const{
    namespace nr=native_guest_role;
    if(!checkpoint_attached_current()||!checkpoint_source_current()||!checkpoint_listener||!host||
       !members.empty()||!probes.empty()||checkpoint_peers.empty()||checkpoint_peers.size()>bootstrap::max_managed_guests)return {};
    // Enumerate actual sockets including incomplete handshakes. No ordinary
    // Session or pending/observer member can vanish from a vote roster.
    for(std::size_t n=0;n<host->peerCount;++n)if(host->peers[n].state!=ENET_PEER_STATE_DISCONNECTED)return {};
    std::vector<CheckpointLoadVoteMember> out;out.reserve(checkpoint_peers.size());
    unsigned skipped=0;bool exact_pending=false;
    for(std::size_t n=0;n<checkpoint_listener->peerCount;++n){
        auto* peer=&checkpoint_listener->peers[n];if(peer->state==ENET_PEER_STATE_DISCONNECTED)continue;
        if(peer->state!=ENET_PEER_STATE_CONNECTED)return {};
        const auto found=checkpoint_peers.find(peer);if(found==checkpoint_peers.end())return {};
        const auto& row=found->second;
        // Only the explicit admission append may exclude the exact pending
        // key exchange. Actual voting/sleep calls keep the default zero and
        // still reject every unready socket. The skipped socket has no
        // member assignment, grant, custody, native role or actor.
        if(pending_pair&&row.pairing_id&&!row.auth&&!row.pairing_member){
            namespace ct=checkpoint_transfer;
            if(!row.pairing||!row.selected||row.confirmed||row.pending_link||
               row.control.lane||row.native.phase!=CheckpointNativePhase::idle||row.phase!=ct::Phase::selected||
               !checkpoint_host_row_current(peer,row,now)||!checkpoint_same_pair_route(peer,row.pairing_route)||
               row.pairing->comparison(ct::now_ms()).empty())return {};
            ++skipped;if(row.pairing_id==pending_pair)exact_pending=true;
            continue;
        }
        const auto ack=checkpoint_dialogue_host_ack(row,now,require_fresh);const auto* grant=checkpoint_host_grant(row);
        if(!ack||!grant||!row.selected||!row.control.lane||!row.pending_link||!row.pending_link->armed||
           row.native.phase!=CheckpointNativePhase::active||!row.native.current(now)||!row.confirmed||
           row.native.owner.same(checkpoint_source->native)||row.native.owner.same(checkpoint_attachment->owner))return {};
        const auto& lane=*row.control.lane;
        if(!lane.lease.alive()||!lane.lease.same_lifetime(*row.pending_link->armed)||!lane.role.role_lifetime_matches(row.native.owner)||
           !lane.body.role_lifetime_matches(row.native.owner)||!lane.lease.control_lifetime().same(row.link.mark())||
           !observer_action::same(lane.member,grant->binding())||ack->scope.identity.member!=lane.member.player()||ack->scope.world!=ground_generation)return {};
        for(const auto& other:out)if(observer_action::same(other.member,lane.member)||other.link.same(row.link.mark())||
           other.owner.same(row.native.owner)||other.lease.body_lifetime().same(lane.lease.body_lifetime())||other.lease.peer()==lane.lease.peer()||
           native_guest_actor::same_party_actor(other.scope.identity,ack->scope.identity)||other.scope.grant==ack->scope.grant||other.role==ack->solved.role)return {};
        out.push_back({lane.lease,lane.member,*row.selected,ack->scope,ack->solved.role,row.native.request_serial,row.link.mark(),row.native.owner});
    }
    if(bool(pending_pair)!=exact_pending||out.size()+skipped!=checkpoint_peers.size())return {};
    std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.member.player()<b.member.player();});return out;
}
bool checkpoint_load_vote_roster_current(const CheckpointHostLoadVote& vote,Clock::time_point now,bool require_fresh=true)const{
    if(!checkpoint_source_current()||!checkpoint_attachment||!checkpoint_listener||!host||!vote.pin.alive()||
       !vote.attachment.same(checkpoint_attachment->owner)||!vote.source.same(checkpoint_source->native)||
       !(vote.current==checkpoint_source->base)||vote.campaign!=checkpoint_source->campaign||vote.world!=ground_generation||
       !remote_native_load_vote::campaign_target(profile,vote.ballot.target())||
       !members.empty()||!probes.empty()||checkpoint_peers.size()!=vote.members.size()||vote.members.empty())return false;
    for(std::size_t n=0;n<host->peerCount;++n)if(host->peers[n].state!=ENET_PEER_STATE_DISCONNECTED)return false;
    std::array<bool,bootstrap::max_managed_guests> seen{};std::size_t count=0;
    for(std::size_t n=0;n<checkpoint_listener->peerCount;++n){
        auto* peer=&checkpoint_listener->peers[n];if(peer->state==ENET_PEER_STATE_DISCONNECTED)continue;
        if(peer->state!=ENET_PEER_STATE_CONNECTED)return false;
        const auto row=checkpoint_peers.find(peer);if(row==checkpoint_peers.end()||!checkpoint_dialogue_host_ack(row->second,now,require_fresh))return false;
        const auto index=checkpoint_load_vote_member(row->second,vote);if(!index||seen[*index])return false;
        seen[*index]=true;++count;
    }return count==vote.members.size();
}
bool checkpoint_load_vote_controls_clear(Clock::time_point now,bool require_receipts=true)const noexcept{
    namespace nd=native_guest_dialogue;namespace na=native_guest_action;
    if(native_party_sleep_active())return false;
    const auto inventory_mutation=[](const CheckpointInventoryPeer::Pending& p){return p.frame.intent&&p.frame.intent->ordinal&&p.frame.intent->verb!=na::Verb::refresh_weapon;};
    for(const auto& item:checkpoint_peers){
        const auto& row=item.second;const auto& inv=row.inventory;const auto& d=row.dialogue;
        if(row.gift.busy(require_receipts)||inv.recovery||d.recovery||(inv.pending&&inventory_mutation(*inv.pending))||(inv.inflight&&inventory_mutation(*inv.inflight))||
           (require_receipts&&inv.response&&inventory_mutation(inv.response->request))||(d.pending&&d.pending->frame.intent->ordinal)||d.inflight||
           (require_receipts&&d.response&&d.response->original.frame.intent->ordinal)||(nd::has_offer(d.current.status)&&now<d.expires))return false;
    }return true;
}
void checkpoint_load_vote_refresh(Clock::time_point now)noexcept{
    if(!checkpoint_load_vote)return;auto& vote=*checkpoint_load_vote;vote.ballot.expire(now);
    if(!vote.ballot.blocked())return;
    try{
        // Missing fresh ACK alone does not remove a still-exact actual
        // admitted member. Keep only the already-started ballot within its
        // ORIGINAL deadline and mutation fence. Do not retain an invalid
        // source/link/role, new socket, changed roster or actual custody.
        const bool exact=checkpoint_load_vote_roster_current(vote,now,false);
        const bool consumed=vote.ballot.consumed();
        const bool fresh=consumed&&exact&&checkpoint_load_vote_roster_current(vote,now);
        if(remote_native_load_vote::cohort_continuity(exact,fresh,consumed)&&checkpoint_load_vote_controls_clear(now,false))return;
    }catch(...){}
    (void)vote.ballot.cancel(vote.ballot.ticket());
}
std::optional<std::size_t> checkpoint_load_vote_member(const CheckpointPeer& row,const CheckpointHostLoadVote& vote)const{
    if(!row.control.lane||!row.selected)return {};const auto& lane=*row.control.lane;
    for(std::size_t i=0;i<vote.members.size();++i){const auto& exact=vote.members[i];
        if(exact.lease.same_lifetime(lane.lease)&&observer_action::same(exact.member,lane.member)&&
           checkpoint_transfer::same(exact.selection,*row.selected)&&native_guest_role::same_owner(exact.scope,lane.scope)&&
           exact.role==lane.solved.role&&exact.request==row.native.request_serial&&exact.link.same(row.link.mark())&&exact.owner.same(row.native.owner))return i;
    }return {};
}
bool checkpoint_load_vote_states_queued(const CheckpointHostLoadVote& vote)const{
    namespace rv=remote_native_load_vote;
    if(vote.ballot.report().phase!=rv::Phase::unanimous||checkpoint_peers.size()!=vote.members.size())return false;
    for(const auto& item:checkpoint_peers){
        const auto member=checkpoint_load_vote_member(item.second,vote);const auto& sent=item.second.control.load_vote.last;
        if(!member||!sent||!(*sent==vote.ballot.report(*member))||sent->phase!=rv::Phase::unanimous)return false;
    }return true;
}
bool checkpoint_load_vote_blocks(const CheckpointPeer& row)const noexcept{
    if(!checkpoint_load_vote||!checkpoint_load_vote->ballot.blocked()||!row.control.lane)return false;
    // Pure motion/mutation fence by exact original lease. No state transition
    // or permission; actual OR solver feedback remains live during voting.
    for(const auto& member:checkpoint_load_vote->members)if(member.lease.same_lifetime(row.control.lane->lease))return true;return false;
}
bool checkpoint_load_vote_blocks_guest()const noexcept{
    return checkpoint_motion_guest&&checkpoint_motion_guest->load_vote.last&&
        remote_native_load_vote::active(checkpoint_motion_guest->load_vote.last->state.phase);
}
bool checkpoint_load_vote_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_native_load_vote::Frame frame,bool& sent){
    namespace rv=remote_native_load_vote;namespace ra=remote_member_auth;sent=false;
    const auto payload=rv::wire::payload(frame);if(!peer||payload.empty())return false;
    if(!bulk_room(peer,payload.size()+32))return true;
    const auto tag=grant.sign(rv::host_to_guest(frame.op)?ra::Direction::host_to_guest:ra::Direction::guest_to_host,frame.serial,payload.data(),payload.size());
    if(!tag)return false;frame.tag=*tag;if(!send_bytes(peer,rv::wire::encode(frame),0))return false;sent=true;return true;
}
bool service_checkpoint_load_vote(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace rv=remote_native_load_vote;namespace ra=remote_member_auth;
    const auto packet=rv::wire::decode(d,n);if(!packet||event.channelID!=0)return false;
    const auto payload=rv::wire::payload(*packet);if(payload.empty())return false;const auto now=Clock::now();
    if(server){
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end()||packet->op!=rv::Op::answer||!checkpoint_load_vote)return false;
        auto& row=found->second;const auto* grant=checkpoint_host_grant(row);
        if(!grant||!row.selected||!(packet->checkpoint==row.selected->offer.token)||packet->request!=row.native.request_serial||
           !grant->verify(ra::Direction::guest_to_host,packet->serial,payload.data(),payload.size(),packet->tag))return false;
        auto& peer=row.control.load_vote;if(peer.received==UINT64_MAX||packet->serial!=peer.received+1)return false;
        checkpoint_load_vote_refresh(now);auto& vote=*checkpoint_load_vote;
        const auto member=checkpoint_load_vote_member(row,vote);
        if(member&&peer.first_prompt){
            const auto closed=vote.ballot.report(*member);
            if(closed.phase==rv::Phase::declined||closed.phase==rv::Phase::cancelled){
                const auto retained=checkpoint_dialogue_host_ack(row,now,false);
                if(retained&&rv::closed_answer(*peer.first_prompt,*packet,closed,*retained)&&
                   checkpoint_ordered_ack(row,packet->ack,checkpoint_dialogue_host_ack(row,now),now)!=remote_native_motion::AckDisposition::invalid){
                    peer.received=packet->serial;return true;
                }
            }
        }
        const auto ack=checkpoint_dialogue_host_ack(row,now);
        if(!ack||!row.control.lane||!rv::confirmed_answer(row.control.lane->confirmed_acks,packet->ack,*ack,now)){
            // The same ordered vote may have followed a genuine ACK that
            // expired in transit. Consume its transport serial only. A
            // stale yes/no never consents, executes, or changes any choice.
            if(checkpoint_ordered_ack(row,packet->ack,ack,now)!=remote_native_motion::AckDisposition::stale)return false;
            if(packet->state.ticket<vote.ballot.ticket()){peer.received=packet->serial;return true;}
            if(!member||!peer.first_prompt)return false;
            const auto offered=vote.ballot.report(*member);
            if(!rv::matches_prompt(*peer.first_prompt,*packet,offered))return false;
            if(offered.phase==rv::Phase::voting){
                if(!vote.ballot.cancel(offered.ticket))return false;
            }else if(offered.phase!=rv::Phase::declined&&offered.phase!=rv::Phase::cancelled)return false;
            peer.received=packet->serial;return true;
        }
        if(packet->state.ticket<vote.ballot.ticket()){peer.received=packet->serial;return true;} // old authentic answer cannot affect new ticket
        if(!member||packet->state.ticket!=vote.ballot.ticket()||!(packet->state.target==vote.ballot.target()))return false;
        if(vote.ballot.report().phase==rv::Phase::voting&&!vote.ballot.answer(*member,packet->state,now))return false;
        // If another guest declined/disconnected first, consume this exact
        // later answer without reopening the cancelled/terminal target.
        peer.received=packet->serial;return true;
    }
    if(event.peer!=remote||packet->op!=rv::Op::state||!checkpoint_motion_guest||!checkpoint_selected)return false;
    const auto* grant=checkpoint_guest_grant();const auto ack=checkpoint_dialogue_guest_ack(now,false,false);auto& local=*checkpoint_motion_guest;
    if(!grant||!ack||!(packet->checkpoint==checkpoint_selected->offer.token)||packet->request!=checkpoint_native.request_serial||
       !rv::campaign_target(checkpoint_selected->offer.target,packet->state.target)||
       !rv::follows_ack(packet->ack,*ack)||!grant->verify(ra::Direction::host_to_guest,packet->serial,payload.data(),payload.size(),packet->tag))return false;
    auto& vote=local.load_vote;if(vote.received==UINT64_MAX||packet->serial!=vote.received+1)return false;
    const bool newer=!vote.last||packet->state.ticket>vote.last->state.ticket;
    if(vote.last&&(!rv::follows_ack(vote.last->ack,packet->ack)||!rv::advances(vote.last->state,packet->state)))return false;
    const auto submitted=newer?rv::Choice::pending:vote.submitted;
    // The host's signed roster snapshot cannot fabricate THIS guest's
    // affirmative/negative choice if the local owner never submitted it.
    if(packet->state.local!=rv::Choice::pending&&packet->state.local!=submitted)return false;
    if(newer){vote.submitted=rv::Choice::pending;vote.first=now;}
    vote.last=*packet;vote.received=packet->serial;vote.received_at=now;return true;
}
bool flush_checkpoint_load_vote(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,Clock::time_point now){
    namespace rv=remote_native_load_vote;
    if(!checkpoint_load_vote)return true;const auto& vote=*checkpoint_load_vote;
    const auto member=checkpoint_load_vote_member(row,vote);const auto ack=checkpoint_dialogue_host_ack(row,now);
    if(!member||!ack||!row.selected)return true;auto& transport=row.control.load_vote;const auto state=vote.ballot.report(*member);
    // Never queue a new unanimous receipt while any exact voter lacks
    // its fresh actual role proof. Pending consent may wait; neither a
    // packet nor a retained old ACK can authorize the common stock load.
    if(state.phase==rv::Phase::unanimous&&!checkpoint_load_vote_roster_current(vote,now))return true;
    if(transport.last&&*transport.last==state&&(!rv::active(state.phase)||
       (now>=transport.sent_at&&now-transport.sent_at<rv::pulse_period)))return true; // terminal notice once; do not keep a stale UI prompt alive
    if(transport.sent==UINT64_MAX)return false;
    rv::Frame packet{rv::Op::state,row.selected->offer.token,ack->scope.token,row.native.request_serial,transport.sent+1,*ack,state};
    bool sent=false;if(!checkpoint_load_vote_send(peer,grant,std::move(packet),sent))return false;
    if(sent){
        if(state.phase==rv::Phase::voting&&state.local==rv::Choice::pending&&
           (!transport.first_prompt||transport.first_prompt->ticket!=state.ticket))
            transport.first_prompt=rv::Prompt{state.ticket,*ack};
        ++transport.sent;transport.last=state;transport.sent_at=now;
    }return true;
}
