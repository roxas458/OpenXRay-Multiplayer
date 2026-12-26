"""Read-only source proof for genuine stock humanoid leg pair and known phase age."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_npc_perception.hpp').read_text()
endpoint=(r/'net/src/native_npc_perception_endpoint.inc').read_text()
impl=(r/'net/src/native_npc_perception_impl.inc').read_text()
source=(r/'adapters/openxray16/native_npc_perception_capture.hpp').read_text()
play=(r/'adapters/openxray16/native_creature_cycle.hpp').read_text()
mesh=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
assert 'subscribe_stalker=5,stalker_snapshot=6' in codec
assert 'r.cycle&&r.cycle->part&&f.op!=Op::stalker_snapshot' in codec and 'f.op==Op::cycle_snapshot&&flags>1' in codec
assert 'cycles&&(!source.cycle||!source.cycle->part||stalker)' in codec
assert 'stalker_&&f.op!=Op::stalker_snapshot' in codec
assert 'queue(np::Op::subscribe_stalker)' in endpoint and 'stage.stalker?np::Op::stalker_snapshot' in impl
assert 'row.cycle->part?AgentKind::stalker:AgentKind::mutant' in endpoint
capture=source[source.index('observe_stalker_legs'):source.index('// This pass runs')]
for token in ('manager.legs()','manager.global().animation().valid()','manager.script().animation().valid()', 'legs.actual()', 'legs.animation().valid()', 'legs.blend()', 'observed_token(anim,motion)', 'def->bone_or_part', 'dominant(anim,part)', 'b!=legs.blend()','b->motionID!=motion','std::uint8_t(part+1)'):
    assert token in capture,token
for token in ('PlayCycle(', 'LL_CloseCycle(', '->timeCurrent=', '->speed='):
    assert token not in capture,token
assert 'npc.incarnation->kind==AgentKind::stalker' in source and 'cycle=observe_stalker_legs(*stalker,*anim,*bones)' in source
assert 'def->bone_or_part==part-1' in play and '(parts&forbidden)' in play
assert 'observed_.gait_parts(authored)&~creature_cycle_.active_parts()' in mesh and 'observed_.active_parts());' in mesh
assert 'native_full=native_cycle&&monster_model_' in mesh and 'if(!native_full&&!death' in mesh
assert '!monster_model_&&cycle->part&&!death' in mesh
assert 'now-received_+std::chrono::milliseconds(view_->source_age_ms)' in codec
assert 'age>=std::chrono::milliseconds(cycle_ttl_ms)' in codec and 'cycle_age(Clock::now())' in endpoint
assert 'speed*float(known_age_ms)/1000.f' in codec and 'std::fmod(advanced,usable)' in codec and 'known_age_ms>=cycle_ttl_ms' in codec
assert 'np::advance_phase(*cycle,usable,known_age_ms)' in play and 'b->dwFrame=frame;' in play and 'sequence!=corrected_' in play
if len(sys.argv)>1:
    engine=Path(sys.argv[1])/'src'
    pair=(engine/'xrGame/stalker_animation_pair.cpp').read_text()
    manager=(engine/'xrGame/stalker_animation_manager_update.cpp').read_text()
    skeletal=(engine/'Layers/xrRender/SkeletonAnimated.cpp').read_text()
    assert 'm_blend = skeleton_animated->PlayCycle(animation(), TRUE, callback, m_object)' in pair
    assert 'legs().animation(assign_legs_animation())' in manager and 'legs().play(m_skeleton_animated, legs_play_callback' in manager
    assert 'if (play_script())' in manager and 'if (play_global())' in manager
    assert 'if (!b_force && B.dwFrame == Device.dwFrame)' in skeletal and 'LL_UpdateTracks(dt, false, false);' in skeletal
print('NATIVE_STALKER_CYCLE_SOURCE_OK exact stock legs pair + disjoint action parts, independently negotiated legacy compatibility, actual known age phase correction')
