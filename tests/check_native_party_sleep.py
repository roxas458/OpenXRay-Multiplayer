#!/usr/bin/env python3
"""Verify native sleep consent is a separate, once-only host-owner route."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
corepath=r/"core/include/oxrmp/native_party_sleep.hpp"
assert corepath.exists(), "missing actual bounded native sleep vote contract"
core=corepath.read_text()
ordered(core,"class Ballot","request(","answer(","begin(","finish(")
assert "std::chrono::seconds(30)" in core and "hours<=24" in core
impl=read("net/src/native_party_sleep_impl.inc")
ordered(impl,"sleep_only_socket","host->peerCount","ENET_PEER_STATE_DISCONNECTED")
# Reliable vote retention crosses only a transient issued-ACK gap. New
# subscription still needs current ACK; the retained decision is one exact
# actual issued copy and must wait for an independent fresh admitted ACK.
ordered(core,"class Ballot","retain_answer(","confirm_answer(")
ordered(impl,"sleep_answer_issued","sleep_only_socket","host_role_live","role.issued")
ordered(impl,"flush_native_party_sleep","ballot.expire","sleep_host_ack","ballot.confirm_answer")
ordered(impl,"service_native_party_sleep","sleep_host_ack","Op::subscribe","same_ack","sleep_answer_issued","ballot.retain_answer")
assert "Ballot" in core and "pending_answer_.reset()" in core
assert "action_guest_retained" in impl and "probe_control_room(peer" in impl
ep=read("net/src/native_party_sleep_endpoint.inc")
ordered(ep,"request_native_party_sleep","native_guest_only_party_member","sleep_mutation_clear","ballot.request")
ordered(ep,"begin_native_party_sleep","native_guest_only_party_member","sleep_mutation_clear","ballot.begin")
ordered(ep,"finish_native_party_sleep","same_lifetime(lease)","ballot.finish")
assert "native_party_sleep_mirror={}" in read("net/src/native_guest_actor_state.inc")
assert "flush_native_party_sleep(peer,m,now)" in read("net/src/dropin_impl.inc")
assert "native_party_sleep::wire::prefix(d,n)" in read("net/src/native_guest_actor_impl.inc")
for p in ("native_guest_action_endpoint.inc","native_guest_action_impl.inc","native_guest_dialogue_endpoint.inc","native_guest_dialogue_impl.inc"):
    assert "sleep_blocks_" in read("net/src/"+p)
viewer=read("adapters/openxray16/static_surface_native.inc")
assert "SDL_SCANCODE_F8" in viewer and "SDL_SCANCODE_F9" in viewer and "native_party_sleep" in viewer
assert "begin_native_party_sleep" not in viewer and "finish_native_party_sleep" not in viewer
print("NATIVE_PARTY_SLEEP_SOURCE_OK exact host ticket and one explicit guest vote; only native owner may begin and finish")
fixture=read("tests/native_guest_party_enet.cpp")
for name in ("OV16 exact sleep subscription","one deliberate guest decline","owner consumes consent exactly once","guest sees genuine owner terminal receipt"):
    assert name in fixture
pure=read("tests/native_party_sleep.cpp")
assert "ballot.expire(time+seconds(90),false);CHECK(ballot.blocked())" in pure
assert "!ballot.answer(answer.state,time+seconds(101))" in pure

assert 'delayed.retain_answer' in pure and 'delayed.confirm_answer' in pure and 'seconds(40)' in pure

# An active exact sleep reserves only the original already-admitted probe.
# Reject unadmitted connecting slots before current role polling; restore
# ordinary joins at terminal/expired/retired role, never weaken party count.
ordered(impl,"sleep_admission_owner","probes.size()!=1","ballot.current(now)","host_role_live")
ordered(impl,"discard_sleep_handshakes","sleep_admission_owner(now)","peer!=owner","probes.find(peer)==probes.end()","enet_peer_disconnect_now(peer,0)")
dropin=read("net/src/dropin_impl.inc")
ordered(dropin,"bool service_probe","discard_sleep_handshakes(now,e.peer)","ENET_EVENT_TYPE_CONNECT","sleep_admission_owner(now)","drop_probe(e.peer)","probes[e.peer]")
ordered(dropin,"void flush_probes","discard_sleep_handshakes(now)","flush_native_party_sleep(peer,m,now)")
assert 'joining_during_sleep' in fixture and 'ordinary late join resumes after sleep' in fixture
