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
assert 'now-issued->at<rm::source_ttl' in wire and 'bulk_room(peer,payload.size()+32,ReliableUse::native_proof)' in wire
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
# The pinned ENet transport promotes an ordinary unreliable packet to
# reliable at its 16-bit sequence ceiling. The 20Hz OR wish stream must
# instead stay a single bounded unsequenced packet for a long campaign.
enet=read("third_party/enet/peer.c")
ordered(enet,"if (packet -> dataLength > fragmentLength)","ENET_PROTOCOL_COMMAND_SEND_FRAGMENT | ENET_PROTOCOL_COMMAND_FLAG_ACKNOWLEDGE",
        "packet -> flags & (ENET_PACKET_FLAG_RELIABLE | ENET_PACKET_FLAG_UNSEQUENCED)",
        "ENET_PROTOCOL_COMMAND_SEND_UNSEQUENCED","channel -> outgoingUnreliableSequenceNumber >= 0xFFFF",
        "ENET_PROTOCOL_COMMAND_SEND_RELIABLE")
sender=wire[wire.index("bool checkpoint_motion_send("):wire.index("bool checkpoint_motion_publish_verified(")]
ordered(sender,"const bool wish=frame.op==rm::Op::wish","channel>=peer->channelCount","peer->mtu<=64",
        "payload.size()+32>peer->mtu-64","bulk_room(peer,payload.size()+32,ReliableUse::native_proof)","grant.sign",
        "rm::wire::encode(frame)","if(!wish)return send_bytes(peer,bytes,channel)",
        "enet_packet_create(bytes.data(),bytes.size(),ENET_PACKET_FLAG_UNSEQUENCED)","enet_peer_send","enet_packet_destroy")
assert "ENET_PACKET_FLAG_RELIABLE" not in sender
assert "rm::wire::limit+64<=ENET_PROTOCOL_MINIMUM_MTU" in sender
assert "sizeof(ENetProtocolHeader)+sizeof(ENetProtocolSendFragment)+sizeof(enet_uint32)<=64" in sender
assert "ENET_PROTOCOL_MINIMUM_MTU             = 576" in read("third_party/enet/include/enet/protocol.h")
ordered(enet,"++ peer -> outgoingUnsequencedGroup","outgoingCommand -> unreliableSequenceNumber = 0",
        "outgoingCommand -> command.sendUnsequenced.unsequencedGroup")
rx=read("third_party/enet/protocol.c")
rx=rx[rx.index("enet_protocol_handle_send_unsequenced ("):rx.index("enet_protocol_handle_send_unreliable (")]
ordered(rx,"command -> header.channelID >= peer -> channelCount","unsequencedGroup < peer -> incomingUnsequencedGroup",
        "unsequencedGroup += 0x10000","unsequencedGroup &= 0xFFFF","memset (peer -> unsequencedWindow, 0",
        "peer -> unsequencedWindow [index / 32] &","ENET_PACKET_FLAG_UNSEQUENCED","peer -> unsequencedWindow [index / 32] |=")
# Independent Python oracle for the pinned ENet unsequenced receive
# window, then the OR signed-serial highwater. Exercise each of three peers
# for two hours at 20Hz, with delayed arrivals, duplicates and deliberate
# drops. Outer group wrap does not reset application order or another peer.
# This source regression is not an ENet session or native runtime test.
class PeerWindow:
    def __init__(self):
        self.base=self.highwater=0
        self.window=set()
    def deliver(self,serial):
        group=serial%65536
        index=group%1024
        if group<self.base:group+=65536
        if group>=self.base+32*1024:return False
        group%=65536
        if group-index!=self.base:
            self.base=group-index
            self.window.clear()
        if index in self.window:return False
        self.window.add(index)
        if serial<=self.highwater:return False
        self.highwater=serial
        return True
peers=[PeerWindow() for _ in range(3)]
for serial in range(1,144001):
    for peer_index,peer in enumerate(peers):
        # Lose different packets in each peer's window. Leave them missing
        # until the next movement wish passes the highwater.
        if (serial+peer_index)%7==0 and serial<144000:continue
        assert peer.deliver(serial)
        assert not peer.deliver(serial)
        if serial>1:assert not peer.deliver(serial-1)
assert [peer.highwater for peer in peers]==[144000]*3
assert [peer.base for peer in peers]==[144000%65536//1024*1024]*3
print("CHECKPOINT_NATIVE_MOTION_SOURCE_OK typed signed feedback/ACK/disposable wish, private actual same-link native evidence, existing controller exact Lease consumption")
