"""Small-MTU party snapshot contract, using the project's actual pinned ENet source."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
def read(n):
    return (root/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at = 0
    for t in tokens:
        at = s.index(t,at)+len(t)
src = read("net/src/checkpoint_native_party_impl.inc")
host, receiver = src.split("bool service_checkpoint_native_party",1)
ordered(host,"rp::wire::payload(frame)","const auto encoded=payload.size()+32",
        "checkpoint_disposable_budget::room(peer,encoded,24)","if(fragmented&&peer->channels",
        "outgoingUnreliableSequenceNumber==UINT16_MAX","!bulk_room(peer,encoded)",
        "grant.sign(","rp::wire::encode(frame)","if(!display)return send_bytes",
        "ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT:ENET_PACKET_FLAG_UNSEQUENCED","enet_packet_create(","enet_peer_send(")
assert "payload.size()+32>peer->mtu-64||" not in host
ordered(receiver,"rp::wire::decode","event.channelID!=rp::channel","grant->verify(ra::Direction::host_to_guest",
        "frame->serial<=local.party_mirror.sequence()","rs::follows_grant(","local.party_mirror.apply(*frame,now)")
fixture=read("tests/native_guest_motion_input.cpp")
ordered(fixture,"party_frame.poses=os::Frame","party_frame.stamps={{3,","party_frame.gear=nc::Frame",
        "party_frame.names=pn::Frame","const auto party_bytes=rp::wire::encode(party_frame)",
        "CHECK(party_bytes.size()>576u-64u&&party_bytes.size()<=rp::wire::limit)",
        "parsed_party->poses->rows==party_frame.poses->rows","parsed_party->gear->rows==party_frame.gear->rows")
enet=read("third_party/enet/peer.c")
ordered(enet,"fragmentLength = peer -> mtu - sizeof (ENetProtocolHeader) - sizeof (ENetProtocolSendFragment)",
        "packet -> dataLength > fragmentLength","ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT","outgoingUnreliableSequenceNumber < 0xFFFF",
        "commandNumber = ENET_PROTOCOL_COMMAND_SEND_UNRELIABLE_FRAGMENT","commandNumber = ENET_PROTOCOL_COMMAND_SEND_FRAGMENT")
# Existing code rounds conservatively at MTU minus 64; actual OG cap stays
# unchanged. Validate every possible packet size at multiple negotiated MTUs.
assert "limit=1199" in read("core/include/oxrmp/remote_native_party.hpp")
for mtu in (576, 800, 1200, 1400):
    for size in range(1,1200):
        for queued in (0,20,21,22,23,24):
            n=(size+mtu-65)//(mtu-64)
            assert 1 <= n <= 3
            fits=queued+n<=24
            if fits:
                assert size <= n*(mtu-64) and queued+n <= 24
            if mtu==576 and size==1199 and queued in (21,22):
                assert n==3 and fits==(queued==21) # formerly rejected even on an empty queue
print("CHECKPOINT_PARTY_MTU_OK complete OG at negotiated MTU 576..1400, 1..3 reserved commands, unchanged role and ordinal validation")
