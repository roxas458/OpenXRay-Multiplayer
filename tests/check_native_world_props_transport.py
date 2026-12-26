#!/usr/bin/env python3
"""Read-only composition oracle for exact OV13 physical palette delivery."""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(path):return (R/path).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/native_world_props.hpp")
host=read("net/src/native_world_props_impl.inc")
ep=read("net/src/native_world_props_endpoint.inc")
state=read("net/src/native_guest_actor_state.inc")
ticket=read("adapters/openxray16/static_surface_ticket.hpp")
path=read("net/src/native_guest_actor_impl.inc")
schedule=read("net/src/dropin_impl.inc")
fixture=read("tests/native_npc_identity_enet.cpp")
ordered(host,"native_guest_source_current(c,now)","req->world==ground_generation","native_npc_identity::matches","native_world_props_guest_current(","native_world_props_host_current(peer,p,now)","native_world_props_world==ground_generation","native_world_props_sampled<std::chrono::milliseconds(np::source_ttl_ms)","stage.pending.reset();if(stage.sent_incomplete","np::Op::incomplete","probe_scene_room(peer,bytes.size())","stage.sent_incomplete=true")
ordered(host,"np::contains_exact_source(source,image.rows)","exact?1100:np::source_ttl_ms","np::contains_source_identity(source,image.rows)","np::recipient_rows(source,actor.identity->body.position)","np::Op::page,image.scope,stage.sequence,image.source_age","probe_scene_room(peer,bytes.size())","send_bytes(peer,bytes)","stage.last=std::move(image.rows)")
ordered(ep,"native_world_props_interests()","native_world_props_host_current(peer,probe,now)","corpse_pose::valid_position(position)","observe_native_world_props(","world!=ground_generation()","native_world_props_sampled=Clock::now()","!complete||!capture_native_world_props()","np::valid(rows)","native_world_props_source=std::move(rows)")
ordered(core,"contains_source_identity(","i->pose.model!=row.pose.model","i->pose.visible!=row.pose.visible","now<started_||now<received_","p.scope.actor_sequence!=scope_->actor_sequence","p.source_age_ms!=source_age_","if(discarded_)return true;","discarded_=true;staged_.clear();return true;","received_=started_;received_age_=source_age_")
assert "native_world_props_request.reset();native_world_props_mirror={};" in state
assert "if(native_persistent_requested())socket_->request_native_world_props" in ticket
assert "if(native_world_props::wire::prefix(d,n))return service_native_world_props" in path
assert "case probe_scene_schedule::Stream::world_props:return flush_native_world_props" in schedule
assert "native_world_props_source.reset();native_world_props_world=0;native_world_props_sampled={};" in schedule
assert "perception,world_props,end" in read("net/src/probe_scene_schedule.hpp")
for phrase in ("OV13 own near complete native props","OV13 incomplete source withdraws","OV13 actual moved source repaired","OV13 actual recipient changes relevance","OV13 late current actual near source"):
    assert phrase in fixture,phrase
print("NATIVE_WORLD_PROPS_TRANSPORT_SOURCE_OK exact optional current recipient, immutable bounded source palette, age from first arrival, withdrawal and late join, no stock mutation")
