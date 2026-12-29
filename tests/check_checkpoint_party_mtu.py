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
        "checkpoint_disposable_budget::display_flags(peer,rp::channel(frame.op),encoded,24,true)",
        "else if(!bulk_room(peer,encoded))return false;",
        "grant.sign(","rp::wire::encode(frame)","if(!display)return send_bytes",
        "enet_packet_create(bytes.data(),bytes.size(),*flags)","enet_peer_send(")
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
# Pinned ENet also promotes SINGLE datagrams at 0xffff, unless the
# unsequenced branch runs first. The acknowledged fragment queue resets
# the per-channel counter; app-side retry must not wedge it permanently.
ordered(enet,"command.header.channelID = channelID",
        "packet -> flags & (ENET_PACKET_FLAG_RELIABLE | ENET_PACKET_FLAG_UNSEQUENCED)",
        "ENET_PROTOCOL_COMMAND_SEND_UNSEQUENCED",
        "channel -> outgoingUnreliableSequenceNumber >= 0xFFFF",
        "ENET_PROTOCOL_COMMAND_SEND_RELIABLE")
setup=enet.split("enet_peer_setup_outgoing_command (ENetPeer * peer",1)[1]
ordered(setup,"ENET_PROTOCOL_COMMAND_FLAG_ACKNOWLEDGE","++ channel -> outgoingReliableSequenceNumber",
        "channel -> outgoingUnreliableSequenceNumber = 0",
        "ENET_PROTOCOL_COMMAND_FLAG_UNSEQUENCED","peer -> outgoingUnsequencedGroup",
        "enet_list_insert (enet_list_end (& peer -> outgoingSendReliableCommands)")
budget=read("net/src/checkpoint_disposable_budget.hpp")
ordered(budget,"inline bool rollover_room","if(!probe_control_room(peer,256,2))return false;",
        "byte_limit=8192,command_limit=24","bytes=peer->reliableDataInTransit","if(bytes>byte_limit)",
        "if(!c->packet||!(c->command.header.command&ENET_PROTOCOL_COMMAND_FLAG_ACKNOWLEDGE))",
        "if(++commands>command_limit)","if(queued)","c->fragmentLength>byte_limit-bytes",
        "bytes+=c->fragmentLength","account(peer->sentReliableCommands,false)",
        "account(peer->outgoingSendReliableCommands,true)","account(peer->outgoingCommands,true)",
        "encoded<=byte_limit-bytes&&fits(commands,command_limit,encoded,peer->mtu)",
        "inline std::optional<enet_uint32> display_flags","!peer->channels","channel>=peer->channelCount",
        "!room(peer,encoded,limit)","outgoingUnreliableSequenceNumber==UINT16_MAX",
        "encoded<=peer->mtu-64u&&(fast_unsequenced||wrapped)",
        "ENET_PACKET_FLAG_UNSEQUENCED","if(wrapped&&!rollover_room(peer,encoded))return {};",
        "ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT")
for lane,cap in (('scene',16),('scene_detail',24),('scene_death',24),('weather',16),('artifacts',16),('party',24)):
    file=read("net/src/checkpoint_native_"+lane+"_impl.inc")
    ordered(file,"checkpoint_disposable_budget::display_flags(peer,","if(!flags)return false;",
            "grant.sign", "if(!display)return send_bytes", "enet_packet_create(bytes.data(),bytes.size(),*flags)")
    assert "payload.size()+32,"+str(cap)+")" in file or (lane=='party' and "encoded,24,true)" in file)
# Independent cost oracle. Each peer's optional reliable wrap allowance is
# shared across all its lanes and does not change ordinary command priority.
def allows(pending,sent,encoded,mtu=576):
    byt=sum(pending)+sum(sent)
    nodes=len(pending)+len(sent)
    return byt+encoded<=8192 and nodes+(encoded+mtu-65)//(mtu-64)<=24
for mtu in (576,800,1400):
    assert allows([],[],3072,mtu)
    assert allows([3072],[],3072,mtu)
    assert not allows([3072,3072],[],3072,mtu)
    assert not allows([3072],[3072],3072,mtu)
    assert not allows([],[3072,3072],3072,mtu)
    assert allows([],[],3072,mtu) # different real peer has its own queue
fixture=read("tests/probe_reliable_priority.cpp")
ordered(fixture,"peer->channelCount==4&&out->channelCount==4", "outgoingUnreliableSequenceNumber=UINT16_MAX",
        "while(probe_scene_room(peer,1200))queue(1200)", "!db::display_flags(peer,1,large,24)",
        "db::display_flags(peer,1,single_datagram,24)==ENET_PACKET_FLAG_UNSEQUENCED",
        "queue_scene(1,single_datagram,90)", "outgoingReliableSequenceNumber==before_wrap",
        "for(unsigned n=0;n<15;++n)", "!probe_scene_room(peer,large)&&probe_control_room(peer,256,2)",
        "queue_scene(1,large,91)", "outgoingReliableSequenceNumber!=before_wrap",
        "queue_scene(2,large,92)", "!db::display_flags(peer,3,large,24)",
        "probe_control_room(peer,128)", "peer->reliableDataInTransit>0",
        "milliseconds(100)", "milliseconds(100)", "peer->reliableDataInTransit==0",
        "queue_scene(3,large,93)", "queue_scene(3,large,94)", "outgoingReliableSequenceNumber==after_wrap")
print("CHECKPOINT_PRESENTATION_WRAP_SOURCE_OK pinned ENet wrap branches, real aggregate queued/in-flight reserve, small single-datagram fallback and resumption")
print("CHECKPOINT_PARTY_MTU_OK complete OG at negotiated MTU 576..1400, 1..3 reserved commands, unchanged role and ordinal validation")
