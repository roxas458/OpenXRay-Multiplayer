#!/usr/bin/env python3
"""Source-only oracle: real host stock physical objects to detached guest render rows."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrServerEntities/xrServer_Objects_ALife.h').read_text()
assert 'class CSE_ALifeObjectPhysic' in stock and 'class CSE_ALifeInventoryBox' in stock
assert (root/'core/include/oxrmp/native_world_props.hpp').exists(), 'no independent actual world prop presentation lane'
codec=(root/'core/include/oxrmp/native_world_props.hpp').read_text()
assert "'O','V',13" in codec and 'source_age_ms' in codec and 'received_=started_' in codec
assert 'corpse_pose::wire::encode' in codec and 'corpse_pose::wire::decode' in codec
assert 'recipient_rows(' in codec and 'max_source_rows=128' in codec and 'max_rows=12' in codec
capture=(root/'adapters/openxray16/native_world_props_capture.hpp').read_text()
assert 'CSE_ALifeObjectPhysic' in capture and 'CSE_ALifeInventoryBox' in capture and 'host_world_row(' in capture
assert 'HostAgentSource::bind' in capture and 'native_rig::signature(' in capture and 'LL_GetTransform(' in capture
assert 'net_Find(' in capture and 'story_objects().object(' in capture and 'spawn_time()' in capture
rig=(engine/'src/Include/xrRender/Kinematics.h').read_text()
assert 'virtual IRenderVisual* dcast_RenderVisual() = 0;' in rig
assert 'virtual IGameObject* Owner()' not in rig
assert 'k->dcast_RenderVisual()!=visual' in capture and 'k->Owner()' not in capture
assert 'CalculateBones(' not in capture and 'net_Spawn(' not in capture
render=(root/'adapters/openxray16/native_world_props_display.hpp').read_text()
assert 'native_rig::Override' in render and 'model_id(' in render and 'FS.file_list_open(' in render
assert 'spatial_unregister()' in render and 'place_bounds(' in render and 'net_Register' not in render
scene=(root/'adapters/openxray16/remote_npc_display.hpp').read_text()
assert 'world_props_.update(' in scene and 'world_props_.registered(' in scene and 'world_props_.clear()' in scene
assert 'Kind::prop' in scene and 'max_rows==115' in (root/'adapters/openxray16/prepared_guest_scene_rows.hpp').read_text()
assert 'native_world_props_capture.hpp' in (root/'adapters/openxray16/campaign_native.hpp').read_text()
print('NATIVE_WORLD_PROPS_SOURCE_OK actual stock physical pose, same-owner explicit visual-only stream, no guest stock object')
