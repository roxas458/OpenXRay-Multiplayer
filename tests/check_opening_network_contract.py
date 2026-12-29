#!/usr/bin/env python3
"""Source-only regression: private NPC opening version, budgets, and ownership.

No build, native network session, or gameplay. The native codec fixtures are
separate and must be run only on a developer-requested test/build.
"""
from pathlib import Path
import math
import sys

root=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)

cp=read("core/include/oxrmp/checkpoint_transfer.hpp")
auth=read("core/src/remote_member_auth.cpp")
assert "capability=0x4f435042u" in cp
assert '"OXRMP-REMOTE-MEMBER-OCPB-v1"' in auth
assert "domain(out,purpose)" in auth and 'domain(out,"application-frame")' in auth
assert "e.data!=ct::capability" in read("net/src/checkpoint_transfer_impl.inc")
assert "ct::capability,ct::channel_count" in read("net/src/checkpoint_transfer_endpoint.inc")

actor=read("core/include/oxrmp/native_guest_actor.hpp")
assert "previous_capability=0x4e505342" in actor and "capability=0x4e505343" in actor
dropin=read("net/src/dropin_impl.inc")
ordered(dropin,"e.data==native_guest_actor::previous_capability","drop_probe(e.peer)",
        "e.data==native_guest_actor::capability","peer.native_guest_capable=managed")
assert "native_actor_observer?native_guest_actor::capability" in read("net/src/dropin_endpoint.inc")
assert "!peer.native_guest_capable" in read("net/src/native_guest_actor_endpoint.inc")
assert "d[2]!=1" in actor # generic OV fallback is not a permissive actor decoder

inner=read("core/include/oxrmp/native_guest_dialogue.hpp")
outer=read("core/include/oxrmp/remote_native_dialogue.hpp")
assert "d[1]=='V'&&d[2]==17" in inner and "Bytes out{'O','V',17,op}" in inner
for path in (root/"core/include/oxrmp").glob("*.hpp"):
    if path.name=="native_guest_dialogue.hpp":continue
    body=path.read_text(encoding="utf-8-sig")
    assert "d[1]=='V'&&d[2]==17" not in body and "'O','V',17" not in body,path.name
assert "opening_text_max=768,reply_limit=1200,opening_reply_limit=2048" in inner
assert "if(r.value.status==Status::offered)put_opening" in inner
assert "if(f.value.status==Status::offered){if(!get_opening" in inner
assert "if(n>receipt_budget(f.value))return {};" in inner
assert "return o.status==Status::offered&&!o.npc_reply.empty()?limit:ordinary_limit;" in inner
assert "if(n>ordinary_limit)return {};" in inner and "n!=header+14" in inner
assert "valid_dialogue_label(o.npc_reply,opening_text_max)" in inner
assert "if(!o.selected.empty())return false;" in inner
assert "o.wallet&&((o.status!=Status::committed&&o.status!=Status::spoken)" in inner
assert "ordinary_limit=header+nd::wire::ordinary_limit+32,limit=header+nd::wire::limit+32" in outer
assert "nd::wire::reply(r.d,body)" in outer
assert "limit<=checkpoint_transfer::packet_limit" in outer
assert "limit<=remote_member_auth::authenticated_body_limit" in outer
assert "packet_limit=chunk_bytes+128" in cp and "chunk_bytes=4096" in cp
assert "authenticated_body_limit=64*1024" in read("core/include/oxrmp/remote_member_auth.hpp")
assert "native_guest_dialogue::wire::limit<=max_offer_packet" in read("net/src/native_guest_dialogue_impl.inc")
assert "rd::wire::limit:rd::wire::ordinary_limit" in read("net/src/checkpoint_native_dialogue_endpoint.inc")
assert "nd::wire::limit:nd::wire::ordinary_limit" in read("net/src/native_guest_dialogue_endpoint.inc")
assert "nd::wire::receipt_budget(d.response->second)" in read("net/src/native_guest_dialogue_impl.inc")
assert "probe_pose_room(peer,nd::wire::ordinary_limit)" in read("net/src/native_guest_dialogue_impl.inc")
assert "if(!bulk_room(peer,data.size()+32))" in read("net/src/checkpoint_native_dialogue_impl.inc")
assert "channel?0:ENET_PACKET_FLAG_RELIABLE" in read("net/src/endpoint.cpp")
watch=read("net/src/checkpoint_dialogue_watch_impl.inc")
assert "nd::accepted(d.current.status)&&!d.current.selected.empty()" in watch
assert "speech?d.current.npc_reply:std::string{}" in watch
assert "if(!nd::accepted(outcome.status)" in read("net/src/checkpoint_native_dialogue_impl.inc")
assert "if(!nd::accepted(result.status)" in read("net/src/native_guest_dialogue_impl.inc")

# Independent packet-size arithmetic for all legal ENet MTUs.
actual_inner=4+106+17+15+64+1+1+2+768+8*(1+96)
envelope=4+32+32+8+8+8+32
assert actual_inner==1754 and actual_inner+1==1755 and actual_inner+1<2048 # one explicit registry tag when numeric story is absent
assert envelope+2048==2172 and envelope+1200==1324
assert 2172<=4224<65536 and 2048<=42+64+64*(9+96)
for mtu in range(576,4097):
    per_fragment=mtu-64
    assert math.ceil(2048/per_fragment)<=min(24,32768//mtu)
    assert math.ceil(2172/per_fragment)<=32768//mtu
    assert 2048<12288<65536
print("OPENING_NETWORK_CONTRACT_SOURCE_OK OCPB/NPSC/OV17 exact; 1755B max tagged, 1754B numeric, 2048/2172 opening-only caps, ordinary 1200/1324; unchanged budgets and private speech")
