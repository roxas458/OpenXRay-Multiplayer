#!/usr/bin/env python3
"""Independent exact native detector active slot receipt; no guest-selected target or fake scan."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for t in tokens:at=s.index(t,at)+len(t)
core=read("core/include/oxrmp/native_guest_action.hpp")
assert "subscribe_echo_active,activate_echo,deactivate_echo" in core, "missing distinct active detector vocabulary"
ordered(core,"echo_active{},echo_activation_available{},native_echo_activate{},native_echo_deactivate{}",
        "o.echo_active&&(!o.echo_known||!o.echo_carried||o.weapon.hand",
        "o.native_echo_activate&&o.native_echo_deactivate",
        "echo_active_available(Verb v,const Outcome& o)","echo_active_verb(v)?echo_active_available(v,o)",
        "o.native_echo_activate&&v!=Verb::activate_echo","o.status==Status::applied&&echo_active_verb(v)")
ordered(core,"if(r.echo_active&&!r.echo_drop)","if(!r.echo_active&&","echo_active_candidate(unsigned attempt)","echo_active_upgrade_candidate","!previous.echo_active&&next.echo_active",
        "echo_active_receipt_follows","reply.echo_active","echo_active_available(request.verb,before)","echo_active?63:echo_drop?62:echo?61","start(r.jacket_active?17:r.medusa?16:r.echo_active?15:r.echo_drop?14",
        "if(r.echo_active)c::put","if(!ack){ack=read(d,n,15)","eaflags>15")
ep=read("net/src/native_guest_action_endpoint.inc");impl=read("net/src/native_guest_action_impl.inc")
ordered(ep,"set_native_guest_echo_active_host","lease.same_lifetime","echo_active_ready_at={}","native_guest_role_current(lease)","echo_active_ready_at=Clock::now()",
        "prior->jacket_active","native_guest_action_upgrade_attempts>=30","na::jacket_active_candidate(attempts)",
        "value.echo_activation_available=false","action_echo_active_current(row.first,row.second,now)")
ordered(impl,"action_echo_active_current","a.echo_active_protocol&&!a.recovery","now-a.echo_active_ready_at<std::chrono::milliseconds(250)",
        "value.echo_activation_available=","if(!a.echo_active_protocol)","!a.seen&&req->verb==na::Verb::subscribe_echo_active","a.echo_active_protocol=true","action_verb_current(e.peer,p,now,req->verb)","echo_active_receipt_follows")
panel=read("adapters/openxray16/managed_action_panel.hpp")
ordered(panel,"echo_active_key(bool down)","if(echo_active_held_)return","view_->echo_active?Verb::deactivate_echo:Verb::activate_echo","allowed(verb)&&!queued_")
viewer=read("adapters/openxray16/static_surface_native.inc")
assert "SDL_SCANCODE_BACKSLASH" in viewer and "echo_active_key(down)" in viewer
fixture=read("tests/native_guest_action.cpp")
assert "echo_active_bytes[3]==15" in fixture and "!na::echo_active_receipt_follows" in fixture
party=read("tests/native_guest_party_enet.cpp")
assert "one actual owner Echo toggle callback" in party and "!host.set_native_guest_echo_active_host(old_lease,true)" in party
assert 'if(na::echo_active_verb(verb))return action_echo_active_current(peer,p,now)' in impl
print("NATIVE_ECHO_ACTIVE_TRANSPORT_SOURCE_OK separate actual carried detector slot state, scoped current provider and once-only backslash toggle")
