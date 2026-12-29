#!/usr/bin/env python3
"""Read-only proof of a managed guest's transient, exact party position HUD."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p):return (root/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for t in tokens:
        at=s.index(t,at)+len(t)
math=read("adapters/openxray16/managed_party_radar.hpp")
assert "range_m=40." in math and "double(to[0])-from[0]" in math
assert "std::max(range_m,dist)" in math and "dx*std::cos(angle)-dz*std::sin(angle)" in math
# Inspect the actual expressions: the ring uses only XZ while the number
# shown to the player includes the Y separation of e.g. two Skadovsk decks.
ordered(math,"double(to[1])-from[1]","dist=std::hypot(dx,dz)","std::max(range_m,dist)",
        "dist,dist>range_m,dy,std::hypot(dist,dy)")
assert 'point.height_m>=elevation_hint_m?"^":point.height_m<=-elevation_hint_m?"v":""' in math
ordered(math,"std::string legend(","const auto essentials=role+","measure(essentials)>pixels",
        "pixels-measure(role+","fit(nickname,budget)","measure(full)<=pixels?full:essentials")
native=read("adapters/openxray16/managed_party_radar_display.hpp")
ordered(native,"Rows capture(","ng::valid(own)","!own.body.health","role.op!=nr::Op::grant",
        "verified.token==own.offer","role.scope.grant!=own.grant","role.scope.actor_sequence>own.sequence",
        "role.scope.identity==ng::game_identity(own)","if(!inside(own.body.position))","peer.npc_host_view(verified)",
        "npc_scene::valid_host(host->actor)","inside(host->actor.cm)","project(own.body.position,own.body.yaw,host->actor.cm)",
        "peer.native_player_name(verified,0,host->actor.model)","peer.observer_scene_view(verified)",
        "observer_scene::valid(*others)","others->grant==own.grant","row.visual!=own.grant","inside(row.cm)")
# All four participants need distinct remote marks, not overlapping P labels.
# Rank the actual sorted visual serials including our own grant, before local
# visibility filtering. Use a bounded three-row legend for the four-player view.
assert 'companion_rank(own.grant,others->rows,row.visual)' in native
assert 'row.marker' in native and 'std::to_string(rank)' in native
assert 'legend_limit' in native and 'row.nickname' in native.split('legend_limit',1)[1]
ordered(native,"const auto marker=row.marker+elevation_hint(row.point)","bounded_format(distance",
        "row.point.distance_m","const auto role=row.marker+elevation_hint(row.point)",
        "journal_view::fit(t,limit,width)","legend(role,name,range,2*r+40,width,fit)")
assert "font->SetAligment(align);font->SetColor(old)" in native
assert "AddMapLocation(" not in native and "SetTaskState(" not in native and "RayPick(" not in native
host=read("net/src/npc_scene_endpoint.inc").split("Endpoint::npc_host_view")[1]
assert "bootstrap::same(*live,verified)" in host and "milliseconds(750)" in host
others=read("net/src/observer_control_endpoint.inc").split("Endpoint::observer_scene_view")[1]
assert "view->token==verified.token" in others and "milliseconds(750)" in others
viewer=read("adapters/openxray16/static_surface_native.inc")
ordered(viewer,"void OnFrame()override","party_radar_.clear();","const auto managed_receipt=",
        "if(managed_receipt)","!dialogue_.active()&&!journal_.visible()","source_.link->visit","managed_party_radar::capture",
        "if(!dialogue_.active())managed_party_radar::draw")
# Real remote checkpoint join uses the independently signed party stream,
# not the legacy local ON scene. Use stable host-assigned slots (not ranking
# whichever two bodies happen to be present) and no own-body duplicate.
checkpoint=native.split("Rows capture_checkpoint(")[1].split("#endif",1)[0]
ordered(checkpoint,"owner.alive()","rm::valid(own)","!own.body.sample->body.health",
        "peer.checkpoint_native_motion_view(owner)","rm::same(*fresh,own)",
        "peer.checkpoint_native_scene_view(owner)","peer.checkpoint_native_party_view(owner)",
        "native_player_names::match(names,visual,model)","scene->host","!party||!party->poses","image.token==scope.token",
        "nr::follows(names->ack.scope,scope)","row.visual==scope.grant","party->stamps.find(row.visual)",
        "party->slots.find(row.visual)","slot->second!=stamp->second.slot","project(body.position,body.yaw,row.cm)",
        '"P"+std::to_string(slot->second)')
assert "companion_rank" not in checkpoint and "peer.observer_scene_view" not in checkpoint
remote=read("adapters/openxray16/remote_checkpoint_scene_owner.inc")
ordered(remote,"persistent_.remote_acknowledged(exact->grant,exact->body)",
        "persistent_.publish_scene_rows(*rows)","party_radar_=managed_party_radar::capture_checkpoint",
        "void OnFrame()override","party_radar_.clear()")
ordered(remote,"if(scope_mask_.draw(input_.precision_held()))return;","if(journal_.visible())",
        "!dialogue_.active()","!watch_.joined()","!inventory_actions_.box_visible()",
        "managed_party_radar::draw(font,party_radar_,vitals_drawn?")
assert "float(Device.dwHeight)-r-bottom_margin-" in native
assert "legend_step=height+3.f" in native and "float(legend_limit)+.5f" in native
assert "managed_party_radar_display.hpp" in read("tools/patch_openxray.py")
fixture=read("tests/journal_view_test.cpp")
assert "radar::project" in fixture
# Native guest includes may expose a separate oxrmp::Action. Do not rely
# on unqualified lookup after importing both namespaces in this fixture.
import re
assert "namespace jv=oxrmp::journal_view;" in fixture and fixture.count("jv::Action::")>=19
assert not re.search(r"(?<!::)\bAction::",fixture)
assert "auto radar_glyphs=" in fixture and "auto glyphs=[]" not in fixture
print("managed party radar: actual current same-offer host/private role positions, bounded view-only projection, withdrawn each frame")

# Host's stock minimap/PDA used to take positions only from native::visible(),
# which is the ordinary Ready roster, not the remote checkpoint owner bank.
mapdraw=read("adapters/openxray16/coop_map_draw.hpp")
capture=read("adapters/openxray16/native_combat_capture.hpp")
runtime=read("adapters/openxray16/runtime_impl.hpp")
markers=read("adapters/openxray16/host_checkpoint_map.hpp")
ordered(capture,"const bool broadcast=endpoint.capture_checkpoint_native_party()","if(!broadcast&&!map_host)return;",
        "visit_visuals(","actor.ID()!=pose.id","checkpoint_native_member_slot(lease,member)","pose.body.position",
        "lease.control_lifetime()","lease.body_lifetime()","role,remote_live_scene::Clock::now()","if(!broadcast)return",
        "rp::valid(source)","if(!current)rows.clear()","if(current&&map_ok)","host_checkpoint_map::publish(",
        "if(broadcast)endpoint.publish_checkpoint_native_party")
ordered(runtime,"void frame(CActor* actor,const char* level)","host_checkpoint_map::clear()","if(!playtest_enabled())")
ordered(mapdraw,"host_checkpoint_map::view(","Device.dwFrame","draw_peer","GEnv.UIRender->FlushPrimitive()",
        "draw_peer(f.peers[i])","draw_peer(*mark)")
ordered(markers,"first_slot=2","last_slot=4","slot<first_slot","!link.alive()","!body.alive()","!role.alive()",
        "entries[slot-first_slot]","same(","frame!=frame","link.alive()","body.alive()","role.alive()")
assert "host_checkpoint_map.hpp" in read("tools/patch_openxray.py")
for path in ("coop_transfer_preview.hpp","handoff_item.hpp"):
    assert "host_checkpoint_map" not in read("adapters/openxray16/"+path)
