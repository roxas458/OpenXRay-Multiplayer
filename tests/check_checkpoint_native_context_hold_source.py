"""Static regression: bounded frontend setup reservation and actual post-stall native Evidence nonce refresh."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/checkpoint_transfer.hpp")
codec=read("core/include/oxrmp/checkpoint_native_role_wire.hpp")
wire=read("net/src/checkpoint_transfer_impl.inc")
ep=read("net/src/checkpoint_native_context_endpoint.inc")
role=read("net/src/checkpoint_native_role_endpoint.inc")
pending=read("net/src/checkpoint_native_pending_endpoint.inc")
decl=read("net/include/oxrmp/endpoint.hpp")
assert "proof_ms=2500" in core and "native_context_timeout=std::chrono::seconds(60)" in core
assert "OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT" in decl
ordered(core,"class ContextReservation final","friend class ::oxrmp::Endpoint","checkpoint_native_role_wire::Context setup_","scene_,link_,reservation_","bool live()","scene_.alive()","link_.alive()","reservation_.alive()","now<deadline_","deadline_-now<=native_context_timeout","bool same(const ContextReservation&","checkpoint_native_role_wire::encode(setup_)","reservation_.same","deadline_==other.deadline_","native_context_reserve,native_context_reserved,native_context_started,native_context_resume,native_context_rechecked,native_context_seen")
ordered(codec,"scope_bytes(","held_scope(","struct Refresh","checkpoint_digest::Digest nonce","refresh_bytes(","!f.reservation","valid(f.nonce)","nr::follows(f.original,*next)","next->actor_sequence<=f.original.actor_sequence","next->game_sequence<=f.original.game_sequence","refresh(const Bytes&","refresh_bytes(out)==bytes")
ordered(wire,"enum class CheckpointContextPhase","struct CheckpointContextHold","bool held()","bool reserved()","bool current(","now>=deadline","deadline-now>ct::native_context_timeout","now<challenge_deadline","checkpoint_context_timeout(","enet_peer_timeout(peer,ENET_PEER_TIMEOUT_LIMIT,ms,ms)","enet_peer_timeout(peer,0,0,0)")
ordered(wire,"checkpoint_client_current(","!checkpoint_context_hold.current(now,true)","if(checkpoint_context_hold.held())return checkpoint_context_hold.reservation","return checkpoint_live&&checkpoint_live->live()")
ordered(wire,"checkpoint_guest_actor_open(Clock::time_point","if(checkpoint_context_hold.held())return checkpoint_context_hold.current(now,true)&&!guest.local&&!guest.requested","fresh(guest.context->at)")
ordered(wire,"checkpoint_host_frame(","frame->serial!=row.received_serial+1","checkpoint_signed_receive(*frame,*grant,ra::Direction::guest_to_host)","frame->op==ct::Op::native_context_reserve","native.phase!=CheckpointNativePhase::requested","checkpoint_actor_eligible","actor.requested","hold.phase!=CheckpointContextPhase::idle","actor.contexts","nm::exact_scope(*scope,*original)","hold.deadline=std::min(at+ct::native_context_timeout,native.changed+ct::native_request_timeout)","native_context_started","CheckpointContextPhase::reserved","CheckpointContextPhase::holding","native_context_resume","resumed->reservation!=hold.serial","hold.challenge_deadline=std::min","CheckpointContextPhase::resuming","hold.phase!=CheckpointContextPhase::awaiting_ack","frame->bytes!=hold.response","checkpoint_context_timeout(peer,false)","native_role_interest","row.context_hold.reserved()")
ordered(wire,"checkpoint_guest_frame(","frame->serial!=checkpoint_received_serial+1","checkpoint_signed_receive(*frame,*grant,ra::Direction::host_to_guest)","checkpoint_load.held()||checkpoint_context_hold.held()","NEVER its age","checkpoint_context_hold.current(Clock::now(),true)||checkpoint_live","native_pending_feedback","if(checkpoint_context_hold.held())","Consume only its ordinal","checkpoint_context_hold.discarded_pending=feedback->sequence","native_context_reserved","hold.phase!=CheckpointContextPhase::requested","checkpoint_live->live()","hold.phase=CheckpointContextPhase::reserved","checkpoint_context_timeout(remote,true)","rw::refresh(frame->bytes,true)","refreshed->nonce!=original->nonce","refreshed->context->actor.sequence<=hold.discarded_actor","refreshed->context->game.sequence<=hold.discarded_game","checkpoint_guest_signed_send(ct::Op::native_context_seen","checkpoint_live=std::make_shared<ct::LiveProof>()","local.contexts={}","local.context=CheckpointTimedActorContext","hold.reservation.reset()","checkpoint_context_timeout(remote,false)","native_actor_context||","if(checkpoint_context_hold.held())","discarded->actor.sequence<=hold.discarded_actor","hold.discarded_actor=discarded->actor.sequence","No","ordinary actor/clock timestamp")
ordered(wire,"bool checkpoint_host_row_current(","!row.context_hold.reserved()","!row.context_hold.current(now,false)","void flush_checkpoint_transfer(","checkpoint_host_row_current(peer,row,now)","!row.context_hold.held()","hold.phase==CheckpointContextPhase::grant_pending","ct::Op::native_context_reserved","hold.phase=CheckpointContextPhase::reserved","checkpoint_context_timeout(peer,true)")
ordered(ep,"reserve_checkpoint_native_context(","checkpoint_native_live_offer()","received_checkpoint_transfer()","scene.same(p_->checkpoint_native.owner)","hold.phase!=Impl::CheckpointContextPhase::idle","local.local","rw::scope(local.context->frame)","std::min","const auto setup=local.context->frame","ct::Op::native_context_reserve","hold.setup=setup","checkpoint_native_context_reservation(","hold.exposed()","hold.current(now,true)","ContextReservation reserved","begin_checkpoint_native_context(","exact->same(reserved)","completed->live()","native_context_started","hold.discarded_actor","CheckpointContextPhase::holding","checkpoint_live->at.store(0","checkpoint_live.reset()","resume_checkpoint_native_context(","CheckpointContextPhase::holding","exact->same(reserved)","fresh_challenge()","native_context_resume","CheckpointContextPhase::resuming","checkpoint_native_context_hold_current(","writer.same(p_->checkpoint_source->native)","context_hold.retaining()","actor.source","checkpoint_actor_eligible","checkpoint_native_context_feedback_due(","CheckpointContextPhase::awaiting_feedback","checkpoint_native_context_hold_current(lease,writer)")
ordered(role,"publish_checkpoint_native_actor(","proof.inspect()","proof.inspect_clock()","proof.inspect()","stage.actual=*actual;stage.clock=*clock;stage.verified_at=now","hold.phase==Impl::CheckpointContextPhase::holding","hold.phase==Impl::CheckpointContextPhase::resuming","const rw::Context context","rw::refresh(hold.challenge,false)","challenge->context=context","ct::Op::native_context_rechecked","Nonce reply is minted ONLY here","checkpoint_signed_send(peer,*row,*grant,op,payload,sent)","hold.response=std::move(payload)","hold.phase=Impl::CheckpointContextPhase::awaiting_ack")
assert "if(p_->checkpoint_context_hold.held()||!checkpoint_native_live_offer()" in role and "p_->checkpoint_context_hold.reserved()" in role
assert "if(peer.context_hold.held())return true" in pending and "row.context_hold.held()||row.context_hold.phase==Impl::CheckpointContextPhase::awaiting_feedback" in pending
fixture=read("tests/checkpoint_transfer_enet.cpp")
ordered(fixture,"reader.reserve_checkpoint_native_context(attached_install.mark(),true)","checkpoint_native_context_reservation()","reader.begin_checkpoint_native_context(*context_res,true)","!reader.received_checkpoint_transfer()","!reader.checkpoint_native_actor_view()","slow_frontend","ct::proof_ms+500","primary.pump_attached_checkpoint_transfer_listener","publish_descriptor()","held_context->same(*context_res)","primary.checkpoint_native_context_hold_current","reader.resume_checkpoint_native_context(*context_res,true)","ENet polling alone cannot mint","!reader.checkpoint_native_actor_view()&&!reader.received_checkpoint_transfer()","publish_descriptor();return reader.received_checkpoint_transfer()","fresh_context->sequence>context_res->actor().sequence","fresh_clock->sequence>context_res->game().sequence","!context_res->live()","!attached_complete->live()","refreshed_complete->live()")
# Fresh actor/clock challenge does not prematurely release the actual stock
# owner while the new stationary collision round-trip is still outstanding.
assert 'bool retaining()const noexcept{return exposed()||phase==CheckpointContextPhase::awaiting_feedback;}' in wire
assert 'phase!=CheckpointContextPhase::awaiting_feedback)||(challenge_deadline' in wire
ordered(wire,"frame->op==ct::Op::native_pending_feedback_ack","!setup.held()",
        "ct::same(issued->frame,*ack)","at-issued->at<remote_native_motion::pending_ack_ttl",
        "ack->sequence<=setup.feedback_floor","pending.acknowledged=*issued","pending.ack_at=at",
        "setup.phase==CheckpointContextPhase::awaiting_feedback)setup.phase=CheckpointContextPhase::finished",
        "frame->op==ct::Op::native_context_reserve")
ordered(wire,"frame->bytes!=hold.response","hold.feedback_floor=pending.sequence","pending.acknowledged.reset()",
        "pending.ack_at={}","hold.phase=CheckpointContextPhase::awaiting_feedback",
        "checkpoint_context_timeout(peer,false)","native_role_interest","row.context_hold.reserved()")
ordered(wire,"checkpoint_guest_signed_send(ct::Op::native_pending_feedback_ack","checkpoint_guest_link->feedback=*feedback",
        "CheckpointContextPhase::finished&&checkpoint_context_hold.serial","checkpoint_context_hold.feedback_seen=true")
assert 'p_->checkpoint_context_hold.serial&&!p_->checkpoint_context_hold.feedback_seen' in pending
assert 'p_->checkpoint_context_hold.serial&&!p_->checkpoint_context_hold.feedback_seen' in role
assert 'checkpoint_native_context_feedback_due(' in decl
ordered(fixture,"refreshed_complete->live()","primary.checkpoint_native_context_hold_current(*lease,attached_source.mark())",
        "!reader.request_checkpoint_native_role(source_local)","primary.checkpoint_native_context_feedback_due",
        "delayed_stationary","!primary.checkpoint_native_pending_feedback_current",
        "!reader.checkpoint_native_pending_feedback_view()","!reader.request_checkpoint_native_role(source_local)",
        "primary.publish_checkpoint_native_pending_feedback","reader.checkpoint_native_pending_feedback_view()",
        "primary.checkpoint_native_pending_feedback_current","!primary.checkpoint_native_context_hold_current",
        "!primary.checkpoint_native_context_feedback_due","reader.request_checkpoint_native_role(source_local)")
print("CHECKPOINT_NATIVE_CONTEXT_HOLD_SOURCE_OK bounded exact pre-role setup hold, no old proof resurrection, actual fresh Registry nonce pair and host retention")
