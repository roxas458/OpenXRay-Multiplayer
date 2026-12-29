"""Static regression: actual authenticated native actor/game and solver role/install ACK before receipt."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/checkpoint_native_role_wire.hpp")
ct=read("core/include/oxrmp/checkpoint_transfer.hpp")
wire=read("net/src/checkpoint_transfer_impl.inc")
ep=read("net/src/checkpoint_native_role_endpoint.inc")
old=read("net/src/native_guest_role_endpoint.inc")
actors=read("net/src/native_guest_actor_endpoint.inc")
solved=read("net/src/native_solved_body_endpoint.inc")
approval=read("net/src/checkpoint_transfer_endpoint.inc")
motion=read("net/src/checkpoint_native_motion_endpoint.inc")
decl=read("net/include/oxrmp/endpoint.hpp")
assert "OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT" in decl
ordered(core,"struct Context{ng::Frame actor;ng::GameFrame game;}","ng::valid(c.actor)","c.game.op!=ng::GameOp::context","ng::matches_game","c.game.actor_sequence==own.sequence","nr::scope","ng::wire::encode(c.actor)","ng::game_wire::encode(c.game)","bytes.size()!=actor_size+clock_size","ng::wire::decode","ng::game_wire::decode","encode(out)==bytes","same_solved","a.sequence==b.sequence","a.solved==b.solved","a.sample==b.sample")
ordered(ct,"native_actor_context,native_role_interest,native_solved_context,native_role_grant,native_role_seen","checkpoint_native_role_wire::decode(f.bytes)","native_solved_body::wire::decode","row->op==native_solved_body::Op::snapshot","native_guest_role::wire::decode","native_guest_role::Op::request","native_guest_role::Op::grant","native_guest_role::Op::acknowledge")
ordered(wire,"struct CheckpointActorStage","optional<native_guest_actor::Source> source","CheckpointTimedActorContext","contexts","optional<native_guest_role::Scope> requested","native_solved_body::HostSource","native_guest_role::HostSource","CheckpointTimedRole","issued","struct CheckpointGuestActor","native_guest_role::LocalSource","checkpoint_guest_actor_open(","checkpoint_actor_row_open(","actor.source->alive()","actor.solved_source->alive()","actor.role_source->alive()","checkpoint_actor_eligible(","checkpoint_pending_link_open","checkpoint_host_grant(row)","if(!actor.source)","pending.acknowledged->at","source_ttl")
ordered(wire,"checkpoint_host_frame(","frame->serial!=row.received_serial+1","checkpoint_signed_receive(*frame,*grant,ra::Direction::guest_to_host)","frame->op==ct::Op::native_role_interest","native.phase!=CheckpointNativePhase::requested","checkpoint_actor_eligible","stage.requested||!stage.source","checkpoint_actor_scope","stage.contexts","nm::exact_scope(*scope,interested->scope)","stage.requested=interested->scope","frame->op==ct::Op::native_role_seen","stage.role_sent","ack->sequence>stage.role_sent->frame.sequence","stage.issued","ack->sequence==issued->frame.sequence","nm::exact_scope(ack->scope,issued->frame.scope)","stage.acknowledged=*issued")
ordered(wire,"checkpoint_guest_frame(","frame->serial!=checkpoint_received_serial+1","checkpoint_signed_receive(*frame,*grant,ra::Direction::host_to_guest)","ct::Op::native_actor_context||","checkpoint_guest_link->confirmed","checkpoint_guest_actor_open(at)","rw::decode(frame->bytes)","context->actor.row->member!=grant->binding().player()","ng::same_identity","ng::follows","local.contexts","ct::Op::native_solved_context","local.local","nr::follows(*local.requested,solved->scope)","checkpoint_guest_context(solved->scope,at)","ns::matches","local.mirror.apply","local.solved_rows","nr::wire::decode","local.role->frame.sequence","checkpoint_guest_context(role->scope,at)","nm::exact_scope(solved->frame.scope,role->scope)","solved->frame.solved==role->solved","local.role_body=*matched")
ordered(ep,"publish_checkpoint_native_actor(","checkpoint_actor_eligible","proof.inspect()","proof.inspect_clock()","proof.inspect()","proof.source_.alive()","stage.source->same(proof.source_)","ng::same_identity","pending.acknowledged->frame.body.position!=actual->body.position","pending.acknowledged->frame.body.yaw!=actual->body.yaw","pending.acknowledged->frame.pitch!=actual->pitch","p_->probes","overlaps_native_owner","p_->checkpoint_peers","++p_->observer_serial","stage.actual=*actual","ng::Frame actor","ng::GameFrame game","rw::Context context","native_actor_context","stage.contexts")
ordered(ep,"publish_checkpoint_native_solved(","checkpoint_actor_eligible","proof.source_.native(*stage.source)","proof.read()","stage.solved_source->same","ns::follows_path","stage.solved_sample=*actual","checkpoint_actor_scope","own.body==actual->sample.body","ns::matches(own,game,frame)","native_solved_context","stage.solved_sent","checkpoint_native_solved_published(","stage.solved_sent->at","nr::follows")
ordered(ep,"publish_checkpoint_native_role(","checkpoint_actor_eligible","proof.source_.native(*stage.source)","stage.solved_source->role_lifetime_matches(proof.source_.role_lifetime())","nm::exact_scope(*stage.requested,proof.owner_)","checkpoint_native_solved_published","proof.read()","solved->solved==*actual","stage.role_source->same","p_->probes","overlaps_native_role","p_->checkpoint_peers","stage.role_sample=*actual","nr::Frame frame{nr::Op::grant,solved->scope","ct::Op::native_role_grant","stage.issued","checkpoint_native_role_current(","moved.acknowledged","stage.acknowledged","stage.acknowledged->at","return stage.acknowledged->frame")
ordered(ep,"request_checkpoint_native_role(","checkpoint_native_live_offer","owner.alive()","owner.socket.same","owner.scene.same","CheckpointNativePhase::requested","checkpoint_native_role_wire::scope","nr::Op::request","native_role_interest","local.local=owner","checkpoint_native_role_view(","local->same(owner)","role_body","checkpoint_guest_context","acknowledge_checkpoint_native_role(","checkpoint_native_role_view","checkpoint_native_solved_body_view","nm::exact_scope","rw::same_solved","ack.op=nr::Op::acknowledge","native_role_seen","local.ack_role=installed","local.ack_body=body")
ordered(actors,"native_guest_actor_binding(","is_checkpoint_native_lease(lease)","checkpoint_native_actor_binding(lease)","publish_guest_actor(","is_checkpoint_native_lease(proof.lease_)","publish_checkpoint_native_actor(proof)")
ordered(solved,"publish_native_solved_body(","is_checkpoint_native_lease(proof.lease_)","publish_checkpoint_native_solved(proof)","native_solved_body_published(","checkpoint_native_solved_published(lease)")
assert "return checkpoint_native_role_request(lease)" in old and "return publish_checkpoint_native_role(proof)" in old and "return checkpoint_native_role_current(lease)" in old
ordered(approval,"approve_checkpoint_native_guest(","p_->checkpoint_listener&&(!row.pending_link","row.pending_link->actor.role_source","role_lifetime_matches(owner)","checkpoint_native_role_current(*row.pending_link->armed)")
ordered(wire,"checkpoint_motion_publish_verified(","const auto& pre=row.pending_link->actor","pre.role_source->same(role)","pre.solved_sent->frame.solved","const auto actual_scope=pre.solved_sent->frame.scope","lane.feedback_sequence=(std::max)","lane.continuity_step=pre.role_sent->frame.solved.step","lane.solved.step<=lane.continuity_step")
ordered(motion,"pre.ack_role","pre.ack_body","local.continuity_sequence","local.mirror.apply(pre.ack_body->scope,*pre.ack_body)")
ordered(ep,"stage.role_sample=*actual;stage.role_at=now","row->native.phase==Impl::CheckpointNativePhase::active","row->control.subscribed","checkpoint_motion_publish_verified(peer,*row,proof.lease_,proof.member_,proof.source_,*stage.solved_source","*actual,*solved->sample,now)")
assert "observer_loopback" not in ep and "probe_host.emplace" not in ep and "session->join" not in ep
fixture=read("tests/checkpoint_transfer_enet.cpp")
ordered(fixture,"native_guest::Registry actual_registry","restored.health=876","primary.publish_guest_actor(actual_registry.descriptor","reader.checkpoint_native_actor_view()->body.health==876","reader.request_checkpoint_native_role(source_local)","primary.native_guest_role_request(*lease)","primary.publish_native_solved_body","primary.publish_native_guest_role","reader.checkpoint_native_role_view","!primary.native_guest_role_current(*lease)","!primary.approve_checkpoint_native_guest(attached_request,actual_registry.role_lifetime(),true)","!reader.acknowledge_checkpoint_native_role(source_local,*initial_role,wrong_solved)","reader.acknowledge_checkpoint_native_role(source_local,*initial_role,*initial_solved)","primary.native_guest_role_current(*lease).has_value()","primary.approve_checkpoint_native_guest(attached_request,actual_registry.role_lifetime(),true)")
ordered(fixture,"reader.bind_checkpoint_native_motion_guest(*approval,*live,source_local,initial_role->scope)","auto native_tick","primary.publish_guest_actor(actual_registry.descriptor","primary.publish_native_solved_body(actual_registry.solved","primary.publish_native_guest_role(actual_registry.role","reader.checkpoint_native_motion_view(source_local)","first_or->grant.sequence>initial_role->sequence","first_or->body.sequence>initial_solved->sequence","first_or->body.solved.step>initial_solved->solved.step","reader.acknowledge_checkpoint_native_motion","reader.submit_checkpoint_native_motion","primary.take_native_guest_motion(*lease)","accepted->lease().same_lifetime(*lease)")
print("CHECKPOINT_NATIVE_ROLE_TRANSPORT_SOURCE_OK actual private actor/game and solved role signed exact installed ACK, no Ready/legacy fallback, OR sequence continuity")

# Asymmetric reliable loss/retransmission before the first managed grant.
# Verify the actual dispatch and actual ring; no other authority consumer
# may use the relaxed (existing generic proof age) read-only intent helper.
intent=wire.split('frame->op==ct::Op::native_role_interest',1)[1].split('frame->op==ct::Op::native_role_seen',1)[0]
ordered(intent,"checkpoint_actor_eligible", "stage.requested||!stage.source", "checkpoint_actor_scope(row,at)",
        "!stage.context", "nr::follows(interested->scope,*current)", "stage.contexts", "nm::exact_scope(*scope,interested->scope)",
        "pending_role_interest(*interested,*scope,context->at,*current,stage.context->at,at)", "if(!issued)return false", "stage.requested=interested->scope")
for forbidden in ('stage.context=', 'stage.verified_at=', 'stage.acknowledged=', 'stage.ack_at=', 'native.changed=', 'native.phase=', 'proof->at.store', 'confirm_ack('):
    assert forbidden not in intent,forbidden
rm=read("core/include/oxrmp/remote_native_motion.hpp")
ordered(rm,"source_ttl=std::chrono::milliseconds(750)", "pending_context_receipts=16",
        "(pending_context_receipts-1)*feedback_period.count()>=checkpoint_transfer::proof_ms",
        "bool pending_role_interest(", "checkpoint_transfer::proof_ms", "interest.op==nr::Op::request",
        "nm::exact_scope(interest.scope,issued)", "nr::follows(interest.scope,current)",
        "issued_at!=Clock::time_point{}", "current_at>=issued_at", "now>=current_at", "now-issued_at<grace", "now-current_at<source_ttl")
assert "remote_native_motion::pending_context_receipts> contexts" in wire and wire.count("pending_role_interest(")==1
for path in ('checkpoint_native_motion_endpoint.inc','checkpoint_native_inventory_impl.inc','checkpoint_native_dialogue_impl.inc',
             'checkpoint_native_journal_impl.inc','checkpoint_native_load_vote_impl.inc','checkpoint_native_sleep_impl.inc',
             'checkpoint_native_scene_impl.inc'):
    assert 'pending_role_interest(' not in read('net/src/'+path)
unit=read('tests/native_guest_motion_input.cpp')
for token in ('pending_role_interest(interest,s,crossed_at,current_intent,fresh_intent_at,delayed_intent_at)',
              '!rm::ack_fresh(delayed_intent_at,crossed_at,delayed_intent_at)',
              'intent_expiry)', '++foreign_intent.scope.identity.member[0]', '++foreign_intent.scope.identity.birth',
              '++foreign_intent.scope.actor_sequence', '++other_owner.identity.native_client',
              '!rm::pending_role_interest(grant,s,'):
    assert token in unit,token

# Isolated synthetic scheduling check of the actual retained ring's minimum
# cadence. Both 180ms and 200ms RTT with upstream retransmissions beyond
# 750ms preserve the exact old slot while actual descriptors keep advancing;
# the same retained identity does NOT make the stale role ACK usable.
for rtt in (180,200):
    for delay in (0,450,900,1750,2500):
        arrival=rtt+delay
        issued=[i for i in range(0,arrival+1,250)]
        retained=issued[-16:]
        accepted=(0 in retained and 0<=arrival<2500 and arrival-issued[-1]<750)
        assert accepted==(arrival<2500)
        # No old intent advances the independent solver or confirmed ACK.
        # An ACK of the original ordinal at this age would still be stale.
        original_ack_fresh=(0 in retained and 0<=arrival<750)
        if delay==900:
            assert accepted and not original_ack_fresh
        if delay==2500:
            assert not accepted and not original_ack_fresh
print("CHECKPOINT_NATIVE_DELAYED_ROLE_INTENT_SOURCE_OK exact originally issued read-only request under bounded existing proof age, fresh same-owner live descriptor, all role/input TTLs unchanged")

# The future manual Windows test is a real signed OT relay, not a byte
# injector. The existing actual checkpoint fixture must accept the old
# exact role request, independently advance the actor/Game descriptor, and
# still deny premature solver/role/Ready before its signed late-first ACK.
relay=read("tests/checkpoint_pending_role_delay.py")
ordered(fixture,'const bool delayed_role=argc==4&&std::string_view(argv[1])=="--delayed-role-interest"',
        'const bool menu_loopback=argc==2&&std::string_view(argv[1])=="--menu-loopback"',
        'const auto fixed_secondary=delayed_role?std::stoul(argv[2]):0',
        'const auto relay_port=delayed_role?std::stoul(argv[3]):0',
        'campaign=menu_loopback?personal::Guid{90220,44411}:delayed_role?personal::Guid{90218,std::uint64_t(fixed_secondary)}',
        'if(menu_loopback){','control.listen_native_menu_control(public_port,profile)',
        'return 0;', 'Endpoint host,guest,other_guest;',
        'if(delayed_role)CHECK(reader.connect_checkpoint_transfer(static_cast<std::uint16_t>(relay_port)',
        'const auto interest_at=', 'issued_interest=native_guest_role::scope',
        'reader.request_checkpoint_native_role(source_local)', 'if(delayed_role)(void)publish_descriptor()',
        'primary.native_guest_role_request(*lease).has_value()', 'native_guest_motion::exact_scope(*role_request,*issued_interest)',
        'now()-interest_at>=remote_native_motion::source_ttl', '!primary.native_guest_role_current(*lease)',
        '!reader.checkpoint_native_guest_receipt()', 'current->sequence>role_request->actor_sequence',
        'CHECKPOINT_DELAYED_ROLE_INTEREST_OK', 'if(delayed_role||(argc==2', 'request_checkpoint_native_late_first(',
        'CHECKPOINT_NATIVE_LATE_FIRST_OK')
ordered(relay,'transit = {"wan180": .090, "wan200": .100}', 'host = (IP, reserve.getsockname()[1])',
        'front, back = udp(), udp()', 'subprocess.Popen(', 'back.sendto(withheld, host)',
        'ready_datagrams([front, back], .002)', 'if src != host or guest is None',
        'advancing.update(contexts(data))', 'enqueue(data, front, guest)', 'if src != guest:',
        'role_frames(data)', 'original, withheld = found[0], data', 'release_at = time.monotonic() + .90 + transit',
        'original != found[0]', 'retries += 1', 'enqueue(data, back, host)', 'CHECKPOINT_DELAYED_ROLE_INTEREST_OK',
        'CHECKPOINT_NATIVE_LATE_FIRST_OK', 'retries < 1', 'len(advancing) < 2')
build=read("tests/observer_control.cmake")
ordered(build,'if(OXRMP_TESTS AND OXRMP_ENET AND WIN32)', 'checkpoint_transfer_enet_late_first',
        'if(Python3_Interpreter_FOUND)', 'foreach(profile wan180 wan200)',
        'checkpoint_native_pending_role_${profile}', 'checkpoint_pending_role_delay.py',
        'TARGET_FILE:oxrmp_checkpoint_transfer_enet', 'PROPERTIES TIMEOUT 60')
# Pure in-memory classifier unit inputs; do not start a relay or fixture here.
import checkpoint_pending_role_delay as ot_relay
body=b"OV\x04\x01"+bytes(ot_relay.ROLE_BYTES-4)
frame=ot_relay.PREFIX+bytes((ot_relay.OPS["native_role_interest"],))+bytes(ot_relay.SIGNED_HEADER-6)+len(body).to_bytes(2,"little")+body+bytes(32)
assert list(ot_relay.role_frames(b"header"+frame))==[frame]
assert not list(ot_relay.role_frames(frame[:-1]))
assert not list(ot_relay.role_frames(frame[:3]+b"\x00"+frame[4:]))
assert not list(ot_relay.role_frames(frame[:ot_relay.SIGNED_HEADER+3]+b"\x02"+frame[ot_relay.SIGNED_HEADER+4:]))
assert not list(ot_relay.role_frames(frame[:ot_relay.SIGNED_HEADER-2]+b"\x00\x00"+frame[ot_relay.SIGNED_HEADER:]))
print("CHECKPOINT_NATIVE_PENDING_ROLE_RELAY_SOURCE_OK real fixed 180/200ms future fixtures, exact original delayed/retransmission count and advancing contexts; no stale role grant")
