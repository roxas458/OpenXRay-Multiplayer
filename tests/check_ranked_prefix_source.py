#!/usr/bin/env python3
"""Nearest immutable ID-ranked presentation prefixes avoid sorting discarded tails."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
helper=root/"core/include/oxrmp/ranked_prefix.hpp"
assert helper.exists(), "bounded sorted prefix helper is missing"
s=helper.read_text()
assert "std::partial_sort" in s and "rows.resize(count)" in s
for name, text in {
    "core/include/oxrmp/remote_native_scene.hpp":"ranked_prefix(nearby,max_living,",
    "adapters/openxray16/native_npc_perception_capture.hpp":"ranked_prefix(ranked,16",
    "adapters/openxray16/remote_npc_display.hpp":"ranked_prefix(nearby,living_limit",
    "adapters/openxray16/campaign_view.hpp":"ranked_prefix(nearby,3",
    "net/src/native_npc_identity_impl.inc":"ranked_prefix(nearby,names::max_rows",
    "net/src/native_npc_perception_impl.inc":"ranked_prefix(ranked,np::max_rows",
    "core/include/oxrmp/native_combat.hpp":"ranked_prefix(rows,max_rows",
    "core/include/oxrmp/corpse_pose.hpp":"ranked_prefix(nearby,source_per_recipient",
    "adapters/openxray16/host_identity.hpp":"ranked_prefix(out,6",
    "adapters/openxray16/visual_proxy.hpp":"ranked_prefix(lamps,3",
    "net/src/npc_scene_endpoint.inc":"ranked_prefix(rows,visual_overlay::max_rows",
}.items():
    assert text in (root/name).read_text(), name
assert "ranked_prefix(nearby,max_rows" in (root/"core/include/oxrmp/corpse_pose.hpp").read_text()
scene=(root/"core/include/oxrmp/remote_native_scene.hpp").read_text()
rank=scene.split('inline npc_scene::Rows nearest_living(',1)[1].split('enum class Op',1)[0]
assert 'corpse_pose::distance_cm2(center,row.cm)' in rank
assert 'std::tie(a.first,a.second->id)<std::tie(b.first,b.second->id)' in rank
assert rank.index('ranked_prefix(nearby,max_living,') < rank.index('std::sort(out.begin()')
endpoint=(root/"net/src/checkpoint_native_scene_endpoint.inc").read_text()
assert 'rs::nearest_living(actual,lane.sample.body.position)' in endpoint
assert 'std::sort(nearest.begin()' not in endpoint
assert 'distance ties across all 256 rows' in (root/"tests/native_guest_motion_input.cpp").read_text()
print("Nearest presentation prefixes use bounded ranking with existing distance/ID tie order")
