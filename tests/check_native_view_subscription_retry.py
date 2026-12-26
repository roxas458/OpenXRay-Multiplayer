#!/usr/bin/env python3
"""Source-only regression: retries await accepted exact-role scene projections."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(path):return (r/path).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/native_npc_perception.hpp")
ep=read("net/src/native_npc_perception_endpoint.inc")
state=read("net/src/native_guest_actor_state.inc")
ticket=read("adapters/openxray16/static_surface_ticket.hpp")
ordered(core,"class SubscribeRetry final", "rank<=seen", "a.count<4","now>=a.at","std::chrono::milliseconds(700)")
assert "projection_rank()const" in core
ordered(ep,"native_guest_actor_view(verified,local,grant)","same_owner(*p_->native_npc_perception_request,scope)", "native_npc_perception_mirror.projection_rank()", "retry.due(op,seen,now)", "probe_control_room(p_->remote)", "send_bytes(p_->remote,bytes)", "retry.sent(op,now)")
assert "perception_sent_" not in ticket
assert "socket_->request_native_npc_perception(offer_,local,grant);" in ticket
assert "native_npc_perception_retry={};" in state
props=read("core/include/oxrmp/native_world_props.hpp")
names=read("core/include/oxrmp/native_npc_identity.hpp")
assert "native_world_props_mirror.seen()" in read("net/src/native_world_props_endpoint.inc")
assert "native_npc_identity_mirror.seen()" in read("net/src/native_guest_actor_endpoint.inc")
ordered(props,"bool seen()const noexcept", "if(p.op==Op::incomplete){image_.reset();seen_=true;", "if(staged_.size()==expected_)", "seen_=true")
ordered(names,"if(p.op==Op::pulse)", "received_=now;seen_=true;", "if(p.op==Op::withdraw)", "seen_=true;", "if(work_.size()==size_)", "received_=started_;", "seen_=seen_||", "bool seen()const noexcept")
assert "native_world_props_mirror.sequence()||" not in read("net/src/native_world_props_endpoint.inc")
assert "native_npc_identity_mirror.sequence()||" not in read("net/src/native_guest_actor_endpoint.inc")
print("NATIVE_VIEW_SUBSCRIPTION_RETRY_SOURCE_OK exact role bounded read-only retry; accepted complete or unavailable projection, not queued request/prefix")

assert 'native_npc_identity_repair_attempts=0' in state
assert 'native_npc_identity_mirror.needs_repair()' in read("net/src/native_guest_actor_endpoint.inc")
