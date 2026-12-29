// Reuse only the exact current OR role ACK proof, not dialogue/provider
// state. No journal observation from a guest exists on this lane.
bool checkpoint_journal_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_native_journal::Frame frame,bool& sent){
    namespace rj=remote_native_journal;namespace ra=remote_member_auth;sent=false;
    const auto payload=rj::wire::payload(frame);if(!peer||payload.empty())return false;
    if(!bulk_room(peer,payload.size()+32))return true;
    // Only the authoritative withdrawal retains the immediate bulk gate.
    // Header, pulse and rows are optional display and share the same bounded
    // scene budget as marker and dialogue watcher pages.
    if((frame.op==rj::Op::rows||(frame.op==rj::Op::part&&frame.journal->part!=observer_journal::Part::withdraw))&&
       !probe_scene_room(peer,payload.size()+32))return true;
    const auto tag=grant.sign(rj::host_to_guest(frame.op)?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        frame.serial,payload.data(),payload.size());if(!tag)return false;frame.tag=*tag;
    if(!send_bytes(peer,rj::wire::encode(frame),0))return false;sent=true;return true;
}
// Called only after direction, checkpoint, request and signature validation.
bool checkpoint_read_admit(CheckpointPeer& row,const native_guest_role::Frame& wanted,std::uint64_t serial,
        std::uint64_t& seen,std::optional<native_guest_role::Frame>& floor,Clock::time_point now){
    namespace rj=remote_native_journal;
    if(!row.control.lane||!row.pending_link||!row.pending_link->armed||
       !checkpoint_motion_host_open(row,now)||!checkpoint_pending_link_open(row,now)||!checkpoint_actor_row_open(row,now))return false;
    const auto& lane=*row.control.lane;const auto* grant=checkpoint_host_grant(row);
    if(!grant||!observer_action::same(grant->binding(),lane.member)||!row.pending_link->armed->same_lifetime(lane.lease))return false;
    const auto actual=checkpoint_dialogue_host_ack(row,now);
    const auto action=rj::read_admission(wanted,actual,lane.scope,lane.solved,lane.first_issued_sequence,lane.feedback_sequence,
        lane.acknowledged?lane.acknowledged->frame.sequence:0,lane.issued,now,serial,seen,floor);
    if(action==rj::Admission::invalid)return false;
    if(action==rj::Admission::attach)floor=wanted;
    if(serial>seen)seen=serial;
    return true;
}
bool service_checkpoint_journal(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace rj=remote_native_journal;namespace ra=remote_member_auth;
    const auto packet=rj::wire::decode(d,n);if(!packet||event.channelID!=0)return false;
    const auto payload=rj::wire::payload(*packet);if(payload.empty())return false;
    const auto now=Clock::now();
    if(server){
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end()||packet->op!=rj::Op::subscribe)return false;
        auto& row=found->second;const auto* grant=checkpoint_host_grant(row);
        if(!grant||!row.selected||!(packet->checkpoint==row.selected->offer.token)||
           packet->request!=row.native.request_serial||
           !grant->verify(ra::Direction::guest_to_host,packet->serial,payload.data(),payload.size(),packet->tag))return false;
        return checkpoint_read_admit(row,packet->ack,packet->serial,row.control.journal_read_serial,row.control.journal_subscription,now);
    }
    if(event.peer!=remote||!rj::host_to_guest(packet->op)||!checkpoint_motion_guest||!checkpoint_selected)return false;
    const auto* grant=checkpoint_guest_grant();const auto ack=checkpoint_dialogue_guest_ack(now,false,false);auto& local=*checkpoint_motion_guest;
    if(!grant||!ack||!local.journal_subscription||!(packet->checkpoint==checkpoint_selected->offer.token)||
       packet->request!=checkpoint_native.request_serial||!rj::follows_ack(*local.journal_subscription,packet->ack)||
       (local.journal_last_ack&&!rj::follows_ack(*local.journal_last_ack,packet->ack))||
       !rj::follows_ack(packet->ack,*ack)||!grant->verify(ra::Direction::host_to_guest,packet->serial,payload.data(),payload.size(),packet->tag))return false;
    if(packet->op==rj::Op::rows){
        if(!local.journal_mirror.apply_run(local.admitted,packet->native,packet->serial,packet->run))return false;
    }else if(!local.journal_mirror.apply(local.admitted,*packet->journal,true))return false;
    // Never paint a partial, omitted or withdrawn old edition. Only a
    // completely checked host book (or its exact pulse) refreshes display.
    local.journal_last_ack=packet->ack;local.journal_received=local.journal_mirror.view()&&checkpoint_dialogue_guest_ack(now,false)?now:Clock::time_point{};return true;
}
bool flush_checkpoint_journal(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,Clock::time_point now,bool& blocked){
    namespace rj=remote_native_journal;namespace oj=observer_journal;blocked=false;
    auto& transport=row.control;
    if(!transport.journal_subscription)return true;
    const auto ack=checkpoint_dialogue_host_ack(row,now);
    if(!ack||!row.selected||!rj::follows_ack(*transport.journal_subscription,*ack))return true;
    auto& cursor=transport.journal_cursor;const auto current=journal_host.book();
    auto send_part=[&](oj::Frame part,bool& sent){
        if(transport.journal_sequence==UINT32_MAX)return false;
        part.token=ack->scope.token;part.sequence=transport.journal_sequence+1;
        rj::Frame packet{rj::Op::part,row.selected->offer.token,ack->scope.token,row.native.request_serial,part.sequence,*ack};packet.journal=std::move(part);
        if(!checkpoint_journal_send(peer,grant,std::move(packet),sent))return false;if(sent)++transport.journal_sequence;return true;
    };
    // Actual stock owner observed a complete journal in this exact world.
    // Missing/truncated/old observation is not an authoritative empty book.
    if(!current||current->omitted||current->epoch!=ground_generation||!current->revision||
       journal_observed==Clock::time_point{}||now<journal_observed||now-journal_observed>=rj::view_ttl){
        transport.journal_room_blocked=false;
        if(cursor.active||cursor.sent){oj::Frame part;part.part=oj::Part::withdraw;bool sent=false;
            if(!send_part(part,sent))return false;
            if(sent){cursor={};transport.journal_supersession={};transport.journal_pulse={};}else blocked=true;}
        return true;
    }
    if(now<cursor.next){blocked=transport.journal_room_blocked;return true;}
    // Retry an expensive journal plan only at the normal cadence, but
    // preserve a blocked scheduler turn across the intermediate owner ticks.
    cursor.next=now+rj::part_period;transport.journal_room_blocked=false;
    const auto retained=journal_pending_plan(level(),cursor.active,current,cursor.pos);
    if(!transport.journal_supersession.ready(cursor.active,current,now)&&
       (!retained.prefix||retained.prefix!=cursor.pos))return true;
    if(!cursor.active&&cursor.sent==current){
        if(now>=transport.journal_pulse&&now-transport.journal_pulse>=rj::pulse_period){
            oj::Frame part;part.part=oj::Part::pulse;part.epoch=current->epoch;part.revision=current->revision;bool sent=false;
            if(!send_part(part,sent))return false;if(sent)transport.journal_pulse=now;else {blocked=transport.journal_room_blocked=true;return true;}
        }return true;
    }
    if(!cursor.active||cursor.active!=current){
        // Normally diff from last complete edition. If exact already
        // delivered prefix saves more work, name that partial base instead.
        // Never send superseded rows or sacrifice the atomic publication.
        auto header=journal_plan(level(),cursor.sent,current);if(!valid_journal_header(header))return false;
        if(retained.prefix>header.prefix+header.suffix)header=retained;
        oj::Frame part;part.part=oj::Part::header;part.header=header;bool sent=false;
        if(!send_part(part,sent))return false;if(!sent){blocked=transport.journal_room_blocked=true;return true;}
        cursor.active=current;cursor.header=header;cursor.pos=header.prefix;
    }
    const auto end=cursor.header.count-cursor.header.suffix;
    // Batch the exact consecutive canonical objectives into one signed
    // packet. Shrink on MTU/ordered queue pressure, never advance unsent
    // rows. At most one run per owner poll: control and motion keep room.
    if(cursor.pos<end){
        const auto limit=(std::min)({journal_run_max,std::size_t(end-cursor.pos),std::size_t(UINT32_MAX-transport.journal_sequence)});
        if(!limit)return false;
        for(auto count=limit;count;--count){
            rj::Frame packet{rj::Op::rows,row.selected->offer.token,ack->scope.token,row.native.request_serial,
                std::uint64_t(transport.journal_sequence)+1,*ack};
            for(std::size_t i=0;i<count;++i){
                const auto pos=std::uint16_t(cursor.pos+i);
                packet.run.push_back({level(),cursor.active->revision,pos,cursor.active->rows[pos],cursor.active->epoch});
            }
            if(rj::wire::payload(packet).empty())continue;
            bool sent=false;
            if(!checkpoint_journal_send(peer,grant,std::move(packet),sent))return false;
            if(!sent){blocked=transport.journal_room_blocked=true;continue;}
            blocked=transport.journal_room_blocked=false;
            transport.journal_sequence+=std::uint32_t(count);cursor.pos+=std::uint16_t(count);break;
        }
    }
    if(cursor.pos==end){cursor.sent=std::move(cursor.active);cursor.header={};cursor.pos=0;transport.journal_pulse=now;}
    return true;
}
