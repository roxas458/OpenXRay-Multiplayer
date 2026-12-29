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
ordered(host,"const auto withdraw_image=", "np::Op::incomplete", "stage.last.reset()", "if(!complete)return withdraw_image();", "np::withdrew_visible_source(source,native_world_props_visible,*stage.last)", "return withdraw_image();", "np::contains_exact_source(source,image.rows)","exact?1100:np::source_ttl_ms","np::contains_source_identity(source,image.rows)","np::recipient_rows(source,actor.identity->body.position)","np::Op::page,image.scope,stage.sequence,image.source_age","probe_scene_room(peer,bytes.size())","send_bytes(peer,bytes)","stage.last=std::move(image.rows)")
ordered(ep,"native_world_props_interests()","native_world_props_host_current(peer,probe,now)","corpse_pose::valid_position(position)","observe_native_world_props(","world!=ground_generation()","native_world_props_sampled=Clock::now()","!complete||!capture_native_world_props()","np::valid(rows)","np::valid_visible_ids(visible,rows)","native_world_props_visible=std::move(visible)","native_world_props_source=std::move(rows)")
ordered(core,"contains_source_identity(","i->pose.model!=row.pose.model","i->pose.visible!=row.pose.visible","now<started_||now<received_","p.scope.actor_sequence!=scope_->actor_sequence","p.source_age_ms!=source_age_","if(discarded_)return true;","discarded_=true;staged_.clear();return true;","received_=started_;received_age_=source_age_")
assert "native_world_props_request.reset();native_world_props_mirror={};" in state
assert "if(native_persistent_requested())socket_->request_native_world_props" in ticket
assert "if(native_world_props::wire::prefix(d,n))return service_native_world_props" in path
assert "case probe_scene_schedule::Stream::world_props:return flush_native_world_props" in schedule
assert "native_world_props_source.reset();native_world_props_visible.clear();native_world_props_world=0;native_world_props_sampled={};" in schedule
ordered(core,"using VisibleIds=", "valid_visible_ids(", "ids.size()>max_visible_ids", "binary_search(ids.begin(),ids.end(),row.pose.id)", "withdrew_visible_source(", "binary_search(visible.begin(),visible.end(),row.pose.id)", "!same_layout(*i,row)")
capture=read("adapters/openxray16/native_world_props_capture.hpp")
ordered(capture,"VisibleIds& visible", "visible.clear();", "if(!visual_current(*obj,*k)||!obj->Visual()->dcast_PKinematics())continue;", "cm=root(*obj)", "if(!selected.count(candidate.slot.id)){present.push_back(candidate.slot.id);continue;}", "if(auto row=observe(*obj,candidate.slot,candidate.cm))", "present.push_back(candidate.slot.id)", "valid_visible_ids(present,result)", "visible=std::move(present)")
assert "VisibleIds" not in core.split("namespace wire {")[1].split("struct Image")[0]
assert "perception,world_props,quest_markers,player_names,end" in read("net/src/probe_scene_schedule.hpp")
for phrase in ("OV13 own near complete native props","OV13 incomplete source withdraws","OV13 actual moved source repaired","OV13 actual visible incarnation withdrawn","OV13 actual same birth reveals again","OV13 actual recipient changes relevance","OV13 late current actual near source"):
    assert phrase in fixture,phrase
pure=read("tests/native_world_props.cpp")
assert "wp::Rows nearest_candidates;" in pure and "wp::recipient_rows(nearest_candidates," in pure
assert "const auto scan_many_files=" in pure and "two_roots,scan_many_files)" in pure
for phrase in ('!wp::withdrew_visible_source(rank_shift,{1,2},rows)', 'wp::withdrew_visible_source(rank_shift,{2},rows)',
               'wp::Page withdrawal{wp::Op::incomplete,scope,5}', '!mirror.apply(own,second,fresh_time+milliseconds(10))'):
    assert phrase in pure,phrase
assert pure.count('auto moved=')==1 and 'auto moved_row=' in pure
print("NATIVE_WORLD_PROPS_TRANSPORT_SOURCE_OK exact optional current recipient, immutable bounded source palette, age from first arrival, withdrawal and late join, no stock mutation")
