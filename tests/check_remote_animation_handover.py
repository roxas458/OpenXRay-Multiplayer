"""Read-only source guard for renderer-only exact action/gear/partition handover."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/visual_overlay.hpp').read_text()
mesh=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
assert 'class RenderHandover' in codec and 'GearKey' in codec and 'authored_parts' in codec
assert '(requested&all_parts)&~active_' in codec and 'presentation_key' in codec
assert 'visual_overlay::RenderHandover observed_' in mesh and 'previous_gear_' in mesh
assert 'LL_GetMotionDef' in mesh and 'def->bone_or_part' in mesh and 'part.bones' in mesh
assert 'LL_CloseCycle' in mesh and 'observed_.replace' in mesh and 'observed_.gait_parts' in mesh
assert 'PlayCycle(part,motion,mixing,nullptr,nullptr)' in mesh and 'active_parts()' in mesh
assert 'last_actual_shot_' in mesh and 'observed_started_' in mesh
assert 'same-slot equipment handover' in (r/'tests/visual_overlay_enet.cpp').read_text()
if len(sys.argv)>1:
    source=(Path(sys.argv[1])/'src/Layers/xrRender/SkeletonAnimated.cpp').read_text()
    assert 'LL_PlayCycle(m_def->bone_or_part, motion_ID' in source
    assert 'if (BI_NONE == part)' in source and 'LL_FadeCycle(part, blendFalloff, 1 << channel)' in source
print('REMOTE_ANIMATION_HANDOVER_SOURCE_OK exact local prop/clip identity, stock partition-disjoint gait, retirement and no heartbeat replay')
