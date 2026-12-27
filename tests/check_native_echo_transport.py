#!/usr/bin/env python3
"""Read-only native passive detector receipt, distinct from equipment or detector activation."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/native_guest_action.hpp")
ordered(core,"drop_jacket,subscribe_echo,pickup_echo","echo_verb(Verb v)","echo_known{},echo_carried{},echo_pickup_available{},native_echo_pickup{}",
        "unsigned(o.echo_known&&o.echo_carried)","!o.echo_known&&(o.echo_carried||o.echo_pickup_available||o.native_echo_pickup)",
        "o.echo_pickup_available&&(o.echo_carried||extended_units(o)>=personal::capacity)","o.native_echo_pickup&&(o.status!=Status::applied||!o.echo_carried",
        "echo_available(Verb v,const Outcome& o)","echo_verb(v)?echo_available(v,o)","o.native_echo_pickup&&!echo_verb(v)","o.status==Status::applied&&echo_verb(v)",
        "if(r.echo&&!r.jacket_drop)","if(!r.echo&&","echo_candidate(unsigned attempt)","echo_upgrade_candidate","!previous.echo&&next.echo",
        "echo_receipt_follows","reply.echo","request.ordinal==reply.ordinal","echo_available(request.verb,before)","echo?61:jacket_drop?60","start(r.jacket_active?17:r.medusa?16:r.echo_active?15:r.echo_drop?14:r.echo?13:r.jacket_drop?12",
        "if(r.echo)c::put","if(!ack){ack=read(d,n,13)","eflags>15","native_echo_pickup=bool(eflags&8u)")
ep=read("net/src/native_guest_action_endpoint.inc")
impl=read("net/src/native_guest_action_impl.inc")
ordered(ep,"set_native_guest_echo_host","lease.same_lifetime","echo_ready_at={}","native_guest_role_current(lease)","echo_ready_at=Clock::now()",
        "prior->jacket_active","native_guest_action_upgrade_attempts>=30","na::jacket_active_candidate(attempts)","value.echo_pickup_available=false",
        "action_echo_current(row.first,row.second,now)","!value.echo_known&&!value.echo_carried&&!value.echo_pickup_available&&!value.native_echo_pickup")
ordered(impl,"action_echo_current","a.echo_protocol&&!a.recovery","now-a.echo_ready_at<std::chrono::milliseconds(250)","action_host_ack(peer,p,now)",
        "value.echo_pickup_available=value.echo_known&&!value.echo_carried","if(!a.echo_protocol)","a.jacket_drop_protocol,a.echo_protocol","!a.seen&&req->verb==na::Verb::subscribe_echo",
        "a.jacket_drop_protocol=true;a.echo_protocol=true","req->ordinal!=a.seen+1","action_verb_current(e.peer,p,now,req->verb)","echo_receipt_follows")
ordered(read("adapters/openxray16/managed_action_panel.hpp"),"echo_held_","echo_key(bool down)","if(echo_held_)return","allowed(Verb::pickup_echo)&&!queued_")
ordered(read("adapters/openxray16/static_surface_native.inc"),"key==SDL_SCANCODE_RIGHTBRACKET","motion_receipt()||dialogue_.active()","echo_key(down);return;")
assert "]: pick up nearby Echo" in read("adapters/openxray16/managed_action_display.hpp")
fixture=read("tests/native_guest_action.cpp")
for phrase in ('echo_bytes[3]==13','bad_echo.echo=false','bad_echo.ack.scope.identity.birth','ending dialogue cannot submit held key','na::wire::encode(jacket_drop_reply)==jacket_drop_bytes'):
    assert phrase in fixture,phrase
party=read("tests/native_guest_party_enet.cpp")
assert 'custody_round(na::Verb::pickup_echo)' in party and '!host.set_native_guest_echo_host(old_lease,true)' in party
assert 'if(na::echo_verb(verb))return action_echo_current(peer,p,now)' in impl
print("NATIVE_ECHO_TRANSPORT_SOURCE_OK separate actual passive Echo custody, no activation, exact optional owner receipt and dedicated independent physical key edge")
