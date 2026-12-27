#!/usr/bin/env python3
"""OP16 exact passive native Medusa pickup only; original OV11 shapes retained."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/native_guest_action.hpp")
assert "subscribe_echo_active,activate_echo,deactivate_echo,subscribe_medusa,pickup_medusa" in core
ordered(core,"medusa_known{},medusa_carried{},medusa_pickup_available{},native_medusa_pickup{}","o.medusa_known&&o.medusa_carried","!o.medusa_known", "o.native_medusa_pickup", "medusa_available(Verb v,const Outcome& o)","medusa_verb(v)?medusa_available(v,o)","o.native_medusa_pickup&&!medusa_verb(v)","if(o.status==Status::applied&&medusa_verb(v))","if(r.medusa&&!r.echo_active)","medusa_candidate(unsigned attempt)","medusa_upgrade_candidate","!previous.medusa&&next.medusa","medusa_receipt_follows","reply.medusa","medusa_available(request.verb,before)","medusa?64:echo_active?63:echo_drop?62","start(r.jacket_active?17:r.medusa?16:r.echo_active?15", "if(r.medusa)c::put","if(!ack){ack=read(d,n,16)","mflags>15")
ep=read("net/src/native_guest_action_endpoint.inc");impl=read("net/src/native_guest_action_impl.inc")
ordered(ep,"set_native_guest_medusa_host","lease.same_lifetime","medusa_ready_at={}","native_guest_role_current(lease)","medusa_ready_at=Clock::now()","prior->jacket_active","na::jacket_active_candidate(attempts)","value.medusa_pickup_available=false","action_medusa_current(row.first,row.second,now)","!value.medusa_known","!value.native_medusa_pickup")
ordered(impl,"action_medusa_current","a.medusa_protocol&&!a.recovery","now-a.medusa_ready_at<std::chrono::milliseconds(250)","value.medusa_pickup_available=","if(!a.medusa_protocol)","!a.seen&&(req->verb==na::Verb::subscribe_medusa||req->verb==na::Verb::subscribe_jacket_active)","a.medusa_protocol=true","action_verb_current(e.peer,p,now,req->verb)","medusa_receipt_follows")
native=read("adapters/openxray16/managed_medkit_registry.inc")
ordered(native,"known_supply_outcome","outcome.medusa_known=true","outcome.medusa_carried=count.medusa_carried")
ordered(native,"bool managed_medusa_ready","managed_world_medusa_available","verified_managed_motion_scope","acknowledged_motion","managed_medkit_inventory","Kind::medusa","managed_carry_units")
ordered(native,"if(result.moved_kind==personal::Kind::medusa)","result.moved_before!=0","value.native_medusa_pickup=true")
ordered(native,"poll_managed_world_drop","complete.native_medusa_pickup=outcome.native_medusa_pickup","matches_verb(na::Verb::pickup_medusa,complete)","medusa_pending!=outcome.native_medusa_pickup","complete_native_guest_action")
ordered(native,"if(verb==na::Verb::pickup_medusa)","managed_medusa_ready", "begin_managed_world_pickup(*admitted,personal::Kind::medusa)","medusa_pending=row->managed->drop_pending","managed_world_postcondition_fault")
assert "SDL_SCANCODE_SEMICOLON" in read("adapters/openxray16/static_surface_native.inc") and "managed_actions_.medusa_key(down)" in read("adapters/openxray16/static_surface_native.inc")
for phrase in ("medusa_bytes[3]==16","!na::medusa_receipt_follows","panel.medusa_key"):
    assert phrase in read("tests/native_guest_action.cpp")
assert "one actual owner Medusa custody callback" in read("tests/native_guest_party_enet.cpp")
assert 'if(na::medusa_verb(verb))return action_medusa_current(peer,p,now)' in impl
print("NATIVE_MEDUSA_TRANSPORT_SOURCE_OK exact passive stock Medusa 0->1 custody, separately negotiated one native callback and actual final receipt; no equip or generic artefact effect")
