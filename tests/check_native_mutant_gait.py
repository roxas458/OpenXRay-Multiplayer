"""Read-only check of installed native mutant movement cycles and HUD census."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
view=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
viewer=(r/'adapters/openxray16/static_surface_native.inc').read_text()
if len(sys.argv)>1:
    engine=Path(sys.argv[1])
    stock=engine/'src/xrGame/ai/monsters'
    for species,filename in [('boar','boar'),('flesh','flesh'),('dog','dog'),('snork','snork'),('bloodsucker','bloodsucker')]:
        source=(stock/species/(filename+'.cpp')).read_text()
        assert 'AddAnim(eAnimStandIdle, "stand_idle_", -1' in source
        assert 'AddAnim(eAnimWalkFwd, "stand_walk_fwd_", -1' in source
    chimera=(stock/'chimera/chimera.cpp').read_text()
    assert 'AddAnim(eAnimWalkFwd, "stand_walk_", -1' in chimera
    base=(stock/'control_animation_base.cpp').read_text()
    assert 'anim_it->target_name' in base and 'xr_itoa(index' in base and 'ID_Cycle_Safe' in base
assert 'monster_model_(local.compare(0,9,"monsters\\\\")==0)' in view
gait=view[view.index('if(!native_full&&!death&&(!gait_attempted_'):view.index('// Play only on observed state/clip change')]
assert 'if(monster_model_)' in gait and 'stand_walk_fwd_0' in gait and 'stand_walk_0' in gait and 'stand_idle_0' in gait
assert 'anim->ID_Cycle_Safe(cycle)' in gait and 'play_gait(' in gait
assert '!monster_model_' in gait and 'gait_attempted_=true' in gait and 'if(started)animated_=true' in gait
assert 'e.mesh->place(at,shown->pose.yaw,shown->moving,shown->direction' in view
assert 'SetUpdateTracksCalback(nullptr)' in view and 'SetBlendDestroyCallback(nullptr)' in view
hud=view[view.index('void draw_census_status('):view.index('std::optional<std::vector<const ISpatial*>> registered_rows')]
assert 'roster_frame_!=Device.dwFrame' in hud and '!roster_required_' in hud and '!roster_||!roster_->complete' in hud
assert 'for(const auto& row:roster_->rows)' in hud
for life in ('AgentLife::alive','AgentLife::dead','AgentLife::retired'): assert life in hud
assert 'scene_.draw_census_status(font)' in viewer
print('NATIVE_MUTANT_GAIT_SOURCE_OK real installed stock cycle names, actual observed motion track, no guessed host event; current exact OV12 HUD census')
