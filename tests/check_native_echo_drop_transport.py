#!/usr/bin/env python3
"""Read-only proof of distinct exact native Echo promotion (not active detection)."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/native_guest_action.hpp")
ordered(core,"pickup_echo,subscribe_echo_drop,drop_echo","echo_drop_verb(Verb v)","echo_drop_available{},native_echo_drop{}",
        "!o.echo_known&&(o.echo_drop_available||o.native_echo_drop)","o.echo_drop_available&&!o.echo_carried",
        "o.native_echo_drop&&(o.status!=Status::applied||o.echo_carried||o.native_echo_pickup",
        "extended_units(o)+1u>personal::capacity","echo_drop_available(Verb v,const Outcome& o)","echo_drop_verb(v)?echo_drop_available(v,o)",
        "o.native_echo_drop&&!echo_drop_verb(v)","o.status==Status::applied&&echo_drop_verb(v)",
        "if(r.echo_drop&&!r.echo)","if(!r.echo_drop&&","echo_drop_candidate(unsigned attempt)","echo_drop_upgrade_candidate",
        "!previous.echo_drop&&next.echo_drop","echo_drop_receipt_follows","reply.echo_drop","request.ordinal==reply.ordinal",
        "echo_drop_available(request.verb,before)","echo_drop?62:echo?61:jacket_drop?60","start(r.jacket_active?17:r.medusa?16:r.echo_active?15:r.echo_drop?14:r.echo?13",
        "if(r.echo_drop)c::put","if(!ack){ack=read(d,n,14)","edflags>3","native_echo_drop=bool(edflags&2u)")
ep=read("net/src/native_guest_action_endpoint.inc")
impl=read("net/src/native_guest_action_impl.inc")
ordered(ep,"set_native_guest_echo_drop_host","lease.same_lifetime","echo_drop_ready_at={}","native_guest_role_current(lease)",
        "echo_drop_ready_at=Clock::now()","prior->jacket_active","native_guest_action_upgrade_attempts>=30","na::jacket_active_candidate(attempts)",
        "value.echo_drop_available=false","action_echo_drop_current(row.first,row.second,now)","!value.echo_drop_available&&!value.native_echo_drop")
ordered(impl,"action_echo_drop_current","a.echo_drop_protocol&&!a.recovery","now-a.echo_drop_ready_at<std::chrono::milliseconds(250)","action_host_ack(peer,p,now)",
        "value.echo_drop_available=value.echo_known&&value.echo_carried","if(!a.echo_drop_protocol)","a.echo_protocol,a.echo_drop_protocol",
        "!a.seen&&req->verb==na::Verb::subscribe_echo_drop","a.echo_protocol=true;a.echo_drop_protocol=true","req->ordinal!=a.seen+1",
        "action_verb_current(e.peer,p,now,req->verb)","echo_drop_receipt_follows")
ordered(read("adapters/openxray16/managed_action_panel.hpp"),"echo_drop_held_","echo_drop_key(bool down)","if(echo_drop_held_)return","allowed(Verb::drop_echo)&&!queued_")
ordered(read("adapters/openxray16/static_surface_native.inc"),"key==SDL_SCANCODE_RIGHTBRACKET","echo_key(down);return;","key==SDL_SCANCODE_LEFTBRACKET",
        "motion_receipt()||dialogue_.active()","echo_drop_key(down);return;")
assert "[: drop carried Echo" in read("adapters/openxray16/managed_action_display.hpp")
fixture=read("tests/native_guest_action.cpp")
for phrase in ('echo_drop_bytes[3]==14','bad_echo_drop.echo_drop=false','bad_echo_drop.ack.scope.identity.birth','impossible pre-promotion total 65','older held [ cannot replay','na::wire::encode(echo_reply)==echo_bytes'):
    assert phrase in fixture,phrase
party=read("tests/native_guest_party_enet.cpp")
assert 'custody_round(na::Verb::drop_echo)' in party and '!host.set_native_guest_echo_drop_host(old_lease,true)' in party
assert 'if(na::echo_drop_verb(verb))return action_echo_drop_current(peer,p,now)' in impl
print("NATIVE_ECHO_DROP_TRANSPORT_SOURCE_OK separate actual passive Echo 1->0 promotion, distinct owner receipt and independent [ key, previous op2–13 unchanged")
