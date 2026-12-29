bool checkpoint_sleep_active()const noexcept{
    if(!checkpoint_sleep)return false;
    for(std::size_t n=0;n<checkpoint_sleep->members.size();++n)if(checkpoint_sleep->ballots[n].blocked())return true;
    return false;
}
std::optional<std::size_t> checkpoint_sleep_member(const CheckpointPeer& row,const CheckpointHostSleep& sleep)const{
    if(!row.control.lane||!row.selected)return {};const auto& lane=*row.control.lane;
    for(std::size_t n=0;n<sleep.members.size();++n){const auto& member=sleep.members[n];
        if(member.lease.same_lifetime(lane.lease)&&observer_action::same(member.member,lane.member)&&
           checkpoint_transfer::same(member.selection,*row.selected)&&native_guest_role::same_owner(member.scope,lane.scope)&&
           member.role==lane.solved.role&&member.request==row.native.request_serial&&
           member.link.same(row.link.mark())&&member.owner.same(row.native.owner))return n;
    }return {};
}
bool checkpoint_sleep_roster_current(const CheckpointHostSleep& sleep,Clock::time_point now,bool require_fresh=true)const{
    if(!checkpoint_source_current()||!checkpoint_attachment||!checkpoint_source||
       !sleep.attachment.same(checkpoint_attachment->owner)||!sleep.source.same(checkpoint_source->native)||
       !(sleep.base==checkpoint_source->base)||sleep.campaign!=checkpoint_source->campaign||sleep.world!=ground_generation)return false;
    const auto actual=checkpoint_load_vote_cohort(now,require_fresh);
    if(!actual||actual->size()!=sleep.members.size())return false;
    for(std::size_t n=0;n<actual->size();++n){const auto& a=(*actual)[n];const auto& b=sleep.members[n];
        if(!a.lease.same_lifetime(b.lease)||!observer_action::same(a.member,b.member)||!checkpoint_transfer::same(a.selection,b.selection)||
           !native_guest_role::same_owner(a.scope,b.scope)||a.role!=b.role||a.request!=b.request||!a.link.same(b.link)||!a.owner.same(b.owner))return false;
    }return true;
}
bool checkpoint_sleep_cancel(std::uint64_t ticket)noexcept{
    if(!checkpoint_sleep||checkpoint_sleep->ticket!=ticket)return false;
    for(std::size_t n=0;n<checkpoint_sleep->members.size();++n){
        auto& ballot=checkpoint_sleep->ballots[n];
        if(ballot.blocked()&&!ballot.finish(ticket,false))return false;
    }
    return true;
}
void checkpoint_sleep_refresh(Clock::time_point now)noexcept{
    if(!checkpoint_sleep_active())return;
    auto& sleep=*checkpoint_sleep;
    try{
        bool executing=false;
        for(std::size_t n=0;n<sleep.members.size();++n)if(sleep.ballots[n].state().vote==native_party_sleep::Vote::executing)executing=true;
        // Before the original stock clock mutation an ACK-only gap is a
        // bounded wait, not implicit refusal or implied consent. Once the
        // native owner consumes quorum, keep the full existing fresh-proof
        // requirement for every stock condition/clock/wake transition.
        const bool exact=checkpoint_sleep_roster_current(sleep,now,false);
        const bool fresh=executing&&exact&&checkpoint_sleep_roster_current(sleep,now);
        const bool current=remote_native_load_vote::cohort_continuity(exact,fresh,executing)&&checkpoint_load_vote_controls_clear(now,false);
        for(std::size_t n=0;n<sleep.members.size();++n){auto& vote=sleep.ballots[n];vote.expire(now,current);
            if(!current||native_party_sleep::terminal(vote.state().vote)){(void)checkpoint_sleep_cancel(sleep.ticket);return;}}
    }catch(...){(void)checkpoint_sleep_cancel(sleep.ticket);}
}
bool checkpoint_sleep_blocks(const CheckpointPeer& row)const noexcept{
    if(!checkpoint_sleep_active()||!row.control.lane)return false;
    for(const auto& member:checkpoint_sleep->members)if(member.lease.same_lifetime(row.control.lane->lease))return true;
    return false;
}
bool checkpoint_sleep_blocks_guest()const noexcept{
    return checkpoint_motion_guest&&checkpoint_motion_guest->sleep.last&&native_party_sleep::active(checkpoint_motion_guest->sleep.last->state.vote);
}
bool checkpoint_sleep_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_native_sleep::Frame frame,bool& sent){
    namespace rs=remote_native_sleep;namespace ra=remote_member_auth;sent=false;
    const auto payload=rs::wire::payload(frame);if(!peer||payload.empty())return false;
    if(!bulk_room(peer,payload.size()+32))return true;
    const auto tag=grant.sign(frame.op==rs::Op::state?ra::Direction::host_to_guest:ra::Direction::guest_to_host,frame.serial,payload.data(),payload.size());
    if(!tag)return false;frame.tag=*tag;if(!send_bytes(peer,rs::wire::encode(frame),0))return false;sent=true;return true;
}
bool checkpoint_sleep_answer_current(const CheckpointPeer& row,const native_guest_role::Frame& answer,
        const native_guest_role::Frame& current,Clock::time_point now)const noexcept{
    // The same proof as manual loading: only an actual CONFIRMED exact
    // acknowledgement with BOTH original issue/arrival clocks fresh.
    return row.control.lane&&remote_native_load_vote::confirmed_answer(row.control.lane->confirmed_acks,answer,current,now);
}
bool service_checkpoint_sleep(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace rs=remote_native_sleep;namespace ns=native_party_sleep;namespace ra=remote_member_auth;
    const auto packet=rs::wire::decode(d,n);if(!packet||event.channelID!=0)return false;
    const auto payload=rs::wire::payload(*packet);if(payload.empty())return false;const auto now=Clock::now();
    if(server){
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end()||packet->op!=rs::Op::answer||!checkpoint_sleep)return false;
        auto& row=found->second;const auto* grant=checkpoint_host_grant(row);
        if(!grant||!row.selected||!(packet->checkpoint==row.selected->offer.token)||packet->request!=row.native.request_serial||
           !grant->verify(ra::Direction::guest_to_host,packet->serial,payload.data(),payload.size(),packet->tag))return false;
        auto& peer=row.control.sleep;if(peer.received==UINT64_MAX||packet->serial!=peer.received+1)return false;
        checkpoint_sleep_refresh(now);auto& sleep=*checkpoint_sleep;
        const auto member=checkpoint_sleep_member(row,sleep);
        // A reliable answer can arrive after another guest refused, the bed
        // closed or the timer expired. Discard only for this exact cancelled
        // ballot and member; this path cannot consent, start or cancel sleep.
        if(member&&sleep.ballots[*member].state().vote==ns::Vote::cancelled&&peer.first_pending){
            const auto retained=checkpoint_dialogue_host_ack(row,now,false);
            if(retained&&rs::cancelled_reply(*peer.first_pending,*packet,sleep.ballots[*member].state(),*retained)&&
               checkpoint_ordered_ack(row,packet->ack,checkpoint_dialogue_host_ack(row,now),now)!=remote_native_motion::AckDisposition::invalid){
                peer.received=packet->serial;return true;
            }
        }
        const auto ack=checkpoint_dialogue_host_ack(row,now);
        if(!ack||!checkpoint_sleep_answer_current(row,packet->ack,*ack,now)){
            if(checkpoint_ordered_ack(row,packet->ack,ack,now)!=remote_native_motion::AckDisposition::stale)return false;
            if(packet->state.ticket<sleep.ticket){peer.received=packet->serial;return true;}
            if(!member||!peer.first_pending)return false;
            const auto offered=sleep.ballots[*member].state();
            if(!rs::matches_prompt(*peer.first_pending,*packet,offered))return false;
            // Only a genuinely outstanding vote may cancel its group.
            // Never undo committed sleep, admit a stale vote, or change hours.
            if(offered.vote==ns::Vote::pending&&!checkpoint_sleep_cancel(offered.ticket))return false;
            peer.received=packet->serial;return true;
        }
        if(packet->state.ticket<sleep.ticket){peer.received=packet->serial;return true;}
        if(!member||packet->state.ticket!=sleep.ticket||packet->state.hours!=sleep.hours)return false;
        if(sleep.ballots[*member].state().vote==ns::Vote::pending&&!sleep.ballots[*member].answer(packet->state,now))return false;
        peer.received=packet->serial;checkpoint_sleep_refresh(now);return true;
    }
    if(event.peer!=remote||packet->op!=rs::Op::state||!checkpoint_motion_guest||!checkpoint_selected)return false;
    const auto* grant=checkpoint_guest_grant();const auto ack=checkpoint_dialogue_guest_ack(now,false,false);auto& local=*checkpoint_motion_guest;
    if(!grant||!ack||!(packet->checkpoint==checkpoint_selected->offer.token)||packet->request!=checkpoint_native.request_serial||
       !rs::follows_ack(packet->ack,*ack)||!grant->verify(ra::Direction::host_to_guest,packet->serial,payload.data(),payload.size(),packet->tag))return false;
    auto& vote=local.sleep;if(vote.received==UINT64_MAX||packet->serial!=vote.received+1)return false;
    const bool newer=!vote.last||packet->state.ticket>vote.last->state.ticket;
    if(vote.last&&(!rs::follows_ack(vote.last->ack,packet->ack)||!rs::advances(vote.last->state,packet->state)))return false;
    const auto submitted=newer?ns::Vote::pending:vote.submitted;
    if((packet->state.vote==ns::Vote::consented||packet->state.vote==ns::Vote::executing||packet->state.vote==ns::Vote::committed)&&submitted!=ns::Vote::consented)return false;
    if(packet->state.vote==ns::Vote::declined&&submitted!=ns::Vote::declined)return false;
    if(newer){vote.submitted=ns::Vote::pending;vote.first=now;}
    vote.last=*packet;vote.received=packet->serial;vote.received_at=now;return true;
}
bool flush_checkpoint_sleep(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,Clock::time_point now){
    namespace rs=remote_native_sleep;namespace ns=native_party_sleep;
    if(!checkpoint_sleep)return true;const auto& sleep=*checkpoint_sleep;
    const auto member=checkpoint_sleep_member(row,sleep);const auto ack=checkpoint_dialogue_host_ack(row,now);
    if(!member||!ack||!row.selected)return true;
    auto& transport=row.control.sleep;const auto state=sleep.ballots[*member].state();
    if(transport.last&&*transport.last==state&&(!ns::active(state.vote)||(now>=transport.sent_at&&now-transport.sent_at<rs::pulse_period)))return true;
    if(transport.sent==UINT64_MAX)return false;
    rs::Frame packet{rs::Op::state,row.selected->offer.token,ack->scope.token,row.native.request_serial,transport.sent+1,*ack,state};
    bool sent=false;if(!checkpoint_sleep_send(peer,grant,std::move(packet),sent))return false;
    if(sent){
        if(state.vote==ns::Vote::pending&&(!transport.first_pending||transport.first_pending->ticket!=state.ticket))
            transport.first_pending=rs::Prompt{state.ticket,*ack};
        ++transport.sent;transport.last=state;transport.sent_at=now;
    }return true;
}
