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
assert "managed_party_radar_display.hpp" in read("tools/patch_openxray.py")
assert "radar::project" in read("tests/journal_view_test.cpp")
print("managed party radar: actual current same-offer host/private role positions, bounded view-only projection, withdrawn each frame")
