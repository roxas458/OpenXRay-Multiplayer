"""Static regression: closed signed managed movement, exact prior native lease and proof."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/remote_native_motion.hpp")
wire=read("net/src/checkpoint_transfer_impl.inc")
ep=read("net/src/checkpoint_native_motion_endpoint.inc")
take=read("net/src/native_guest_role_endpoint.inc")
decl=read("net/include/oxrmp/endpoint.hpp")
ordered(core,"enum class Op","subscribe=1,feedback,ack,wish","struct Feedback","nr::Op::grant","ns::Op::snapshot","nm::exact_scope","grant.solved==f.body.solved","matched_offer(","Basis::live_after_save","selected.base==admitted.base","struct Frame","checkpoint,native","request","case Op::subscribe","case Op::feedback","case Op::ack","case Op::wish","host_to_guest(","channel(","wire","limit=512","nr::wire::encode","ns::wire::encode","nm::wire::encode","decode(","nr::wire::decode","ns::wire::decode","nm::wire::decode","canonical.size()!=n-32","std::equal")
assert "OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT" in decl
# Only established OR feedback is faster; pending OT cadence/source TTL and
# bounded reliable sequence span stay unchanged. Ring covers every fresh ACK.
for token in ('source_ttl=std::chrono::milliseconds(750)','feedback_period=std::chrono::milliseconds(250)',
              'active_feedback_period=std::chrono::milliseconds(100)','active_feedback_receipts=10',
              'static_assert((active_feedback_receipts-1)*active_feedback_period.count()>=source_ttl.count()'):
    assert token in core,token
assert 'std::array<std::optional<Issued>,remote_native_motion::active_feedback_receipts> issued{}' in wire
assert 'now-lane.sent_at<rm::active_feedback_period' in wire
assert 'now-issued->at<rm::source_ttl' in wire and 'bulk_room(peer,payload.size()+32)' in wire
assert 'rm::descriptor_period(active_ack,stage.requested.has_value())' in read("net/src/checkpoint_native_role_endpoint.inc")
assert 'return active_ack?active_feedback_period:(requested?std::chrono::milliseconds(50):feedback_period)' in core
assert 'now-stage.role_sent_at<rm::feedback_period' in read("net/src/checkpoint_native_role_endpoint.inc")
assert 'rm::feedback_period' in read("net/src/checkpoint_native_pending_endpoint.inc")
ordered(wire,"struct CheckpointMotionHostLane","observer_control::Lease lease","HostSource role","HostSource body","native_guest_motion::Buffer motion","bool current(","lease.alive()","role.alive()","body.alive()","source_ttl","checkpoint_motion_guest_open(","owner.socket.same","owner.scene.same","checkpoint_motion_host_open(","checkpoint_attached_current()","CheckpointNativePhase::active","lane.lease.control_lifetime()","role.role_lifetime_matches","body.role_lifetime_matches","matched_offer(","checkpoint_motion_send(","grant.sign(","checkpoint_motion_verify(","grant.verify(")
ordered(wire,"checkpoint_motion_host_frame(","checkpoint_attached_current()","CheckpointNativePhase::active","frame.request!=row.native.request_serial","checkpoint_motion_verify(*grant,frame,true)","frame.op==rm::Op::wish","frame.serial<=transport.received_wish","transport.received_wish=frame.serial","transport.lane","rm::confirmed_wish(lane.confirmed_acks,input,now)","lane.motion.push","stage_before_ack","frame.serial!=transport.received_reliable+1","rm::Op::subscribe","transport.subscribed=frame.native","rm::Op::ack","rm::classify_ack(ack,lane.scope,lane.solved","rm::AckDisposition::invalid","rm::AckDisposition::fresh","lane.acknowledged=*issued","lane.motion.confirm_ack")
ordered(wire,"checkpoint_motion_guest_frame(","checkpoint_motion_guest_open(now)","frame.op!=rm::Op::feedback","checkpoint_motion_verify(*grant,frame,false)","frame.serial!=local.received_reliable+1","nr::follows(local.local_scope","incoming.grant.sequence<=local.feedback->grant.sequence","local.mirror.apply","local.feedback=incoming")
ordered(wire,"service_checkpoint_transfer(","e.peer->host!=checkpoint_socket()","remote_native_motion::wire::prefix","service_checkpoint_motion","if(e.channelID!=0)")
ordered(ep,"publish_checkpoint_native_motion(","receipt.side()!=checkpoint_transfer::NativeSide::host","!receipt.live()","role.lease_.same_lifetime(body.lease_)","receipt.link_lifetime().same(role.lease_.control_lifetime())","rm::matched_offer","observer_action::same(receipt.member(),role.member_)","role.source_.role_lifetime_matches","body.source_.role_lifetime_matches","body.source_.native(role.source_.native_source())","auto target","row.link.mark().same(receipt.link_)","checkpoint_host_grant(row)","row.native.proof!=receipt.proof_.lock()","row.control.subscribed","auto* peer=target()","role.read()","body.read()","actual_role==actual_body->solved","target()!=peer","checkpoint_motion_publish_verified")
ordered(wire,"checkpoint_motion_publish_verified(","CheckpointNativePhase::active","checkpoint_actor_eligible","role.role_lifetime_matches(row.native.owner)","body.role_lifetime_matches(row.native.owner)","body.native(role.native_source())","pre.role_source->same(role)","pre.solved_source->same(body)","pre.role_sample==actual","actual==pre.solved_sent->frame.solved","for(const auto& local:probes)","overlaps_native_role","for(const auto& other:checkpoint_peers)","transport.lane.emplace","lane.role.same","lane.body.same","lane.motion.retire()","checkpoint_motion_host_open","native_party_sleep_active()","rm::active_feedback_period","nr::Frame grant_frame","ns::Frame solved_frame","checkpoint_motion_send","lane.issued")
ordered(ep,"bind_checkpoint_native_motion_guest(","checkpoint_native_guest_receipt()","!receipt.live()","receipt.link_.same","receipt.proof_.lock()","rm::matched_offer","owner.scene.same(receipt.install_lifetime())","owner.socket.same(receipt.link_lifetime())","local_role.token==admitted.token","rm::Op::subscribe","checkpoint_motion_send","checkpoint_motion_guest.emplace","checkpoint_native_motion_view(","owner.same(owner)","checkpoint_native_guest_receipt()","acknowledge_checkpoint_native_motion(","rm::same(*actual,installed)","ack.op=nr::Op::acknowledge","checkpoint_motion_send","local.acknowledged=installed","submit_checkpoint_native_motion(","local.acknowledged","rm::source_ttl","rm::wish_period","packet.wish=nm::Frame","checkpoint_motion_send")
ordered(take,"take_native_guest_motion(","lease.alive()","p_->checkpoint_peers","lease.same_lifetime(lease)","checkpoint_motion_host_open","checkpoint_host_grant(row)","native_party_sleep_active()","lane.motion.suspend_through","lane.acknowledged","lane.motion.take","nm::AcceptedWish(lease,*sample)","p_->probes")
assert 'observer_loopback' not in ep and 'session->join' not in ep and 'probe_host.emplace' not in ep
fixture=read("tests/native_guest_motion_input.cpp")
ordered(fixture,"rm::Feedback feedback","rm::wire::encode(outer)","rm::same(*decoded_body->feedback,feedback)","wrong_feedback.feedback->body.solved.step++","rm::Op::subscribe","rm::Op::ack","rm::Op::wish","nm::exact_ack(*decoded_wish->wish,grant)")
ordered(read("tests/checkpoint_transfer_enet.cpp"),"const auto delayed_or=",
        "reader.acknowledge_checkpoint_native_motion(source_local,*delayed_or)",
        "std::chrono::milliseconds(200)","primary.pump_attached_checkpoint_transfer_listener",
        "native_tick();std::this_thread::sleep_for","ack->sequence==delayed_or->grant.sequence",
        "native_guest_motion::exact_scope(ack->scope,delayed_or->grant.scope)",
        "next->grant.sequence>delayed_or->grant.sequence", "const auto continued_or=")
print("CHECKPOINT_NATIVE_MOTION_SOURCE_OK typed signed feedback/ACK/disposable wish, private actual same-link native evidence, existing controller exact Lease consumption")
