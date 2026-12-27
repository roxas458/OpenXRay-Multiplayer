"""Read-only source regression: exact host mutant base cycle, legacy OV10 unchanged."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_npc_perception.hpp').read_text()
impl=(r/'net/src/native_npc_perception_impl.inc').read_text()
endpoint=(r/'net/src/native_npc_perception_endpoint.inc').read_text()
source=(r/'adapters/openxray16/native_npc_perception_capture.hpp').read_text()
native=(r/'adapters/openxray16/native_creature_cycle.hpp').read_text()
renderer=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
assert 'subscribe=1,snapshot=2,subscribe_cycles=3,cycle_snapshot=4' in codec
assert 'width=18,cycle_width=width+15' in codec and 'static_assert(limit<1200' in codec
assert 'f.op==Op::snapshot&&(r.cycle||r.engagement==Engagement::unknown)' in codec
assert 'has_cycles(r.cycle,r.extra)&&f.source_age_ms>=cycle_ttl_ms' in codec
assert 'cycles_&&!cycle_snapshot(f.op)' in codec and 'fresh_cycles' in codec
assert 'queue(np::Op::subscribe)' in endpoint and 'queue(np::Op::subscribe_cycles)' in endpoint
assert 'same_owner(*stage.request,f->scope)' in impl and 'stage.cycles=true' in impl
assert 'stage.cycles?np::Op::cycle_snapshot:np::Op::snapshot' in impl
assert 'if(!np::valid(projected))continue' in impl and 'np::cycle_only(source)' in impl
assert 'row.cycle&&a->kind!=(row.cycle->part?AgentKind::stalker:AgentKind::mutant)' in endpoint and 'cycle_age(Clock::now())' in endpoint
assert 'scan.local_scan_complete' in source and 'source->birth(*obj' in source and 'scan.agents.same_birth' in source and 'campaign_native::visible_model(*obj)' in source
assert 'npc.incarnation->kind==AgentKind::mutant' in source and 'native_creature_cycle::observe(*anim,*bones)' in source
assert 'np::Target::unknown,false,{},cycle' in source
capture=native[:native.index('class Playback')]
for token in ('LL_PartBlendsCount','LL_PartBlend','b->channel!=0','CBlend::eAccrue','best->playing','best->blendAmount-next>.05f','covered==count','observed_token','resolve(model,token)==current','LL_PartID("default")','b->timeCurrent,b->timeTotal,b->speed,b->stop_at_end'):
    assert token in capture,token
for token in ('PlayCycle(', 'LL_CloseCycle(', '->timeCurrent=', '->speed='):
    assert token not in capture,token
play=native[native.index('class Playback'):]
for token in ('LL_GetRootMotion','root->GetLength()','actual->total_ms!=cycle->total_ms','actual->stop!=cycle->stop','anim.PlayCycle(part,motion_,FALSE,nullptr,nullptr)','b->Callback||b->CallbackParam','sequence!=corrected_','np::pace_phase','b->timeCurrent=correction->phase','b->speed=speed','LL_CloseCycle(part,1)'):
    assert token in play,token
for token in ('m_data.global','CControlAnimation','notify(','check_events(','GE_HIT','SetActor','net_Spawn'):
    assert token not in play,token
assert 'native_npc_perception_cycle_view(verified,&cycle_age_ms)' in renderer and 'native_npc_perception::match(creature_cycles,r.id,r.model)' in renderer
assert 'monster_model_&&!cycle->part&&!overlay' in renderer and 'retired_native' in renderer and 'if(!native_full&&!death' in renderer
assert renderer.index('if(!current_life(r.id,LifePhase::living))continue;')<renderer.index('native_npc_perception::match(creature_cycles,r.id,r.model)')
if len(sys.argv)>1:
    engine=Path(sys.argv[1])/'src'
    control=(engine/'xrGame/ai/monsters/control_animation.cpp').read_text()
    skeletal=(engine/'Layers/xrRender/SkeletonAnimated.cpp').read_text()
    blend=(engine/'Include/xrRender/animation_blend.h').read_text()
    assert 'bone_or_part = m_skeleton_animated->LL_PartID("default")' in control
    assert 'm_skeleton_animated->LL_PlayCycle(bone_or_part, part.get_motion(), TRUE, callback, this)' in control
    assert 'm_data.global.blend->speed = m_data.get_speed()' in control
    assert 'B.timeTotal = m_Motions[B.motionID.slot].bone_motions[LL_GetBoneRoot()]->at(motion_ID.idx).GetLength()' in skeletal
    assert 'bool StopAtEnd();' in (engine/'xrCore/Animation/SkeletonMotions.hpp').read_text()
    assert 'auto* def=anim.LL_GetMotionDef(motion_)' in play
    assert 'if (DT > 66)' in skeletal and 'DT = 66' in skeletal
    assert 'float const END_EPS_l = SAMPLE_SPF + EPS;' in blend and 'timeCurrent -= (timeTotal - END_EPS_l)' in blend
print('NATIVE_CREATURE_CYCLE_SOURCE_OK exact observed stock dominant actual full-body cycle, bounded local native phase, explicit backward-compatible scoped OV10 upgrade')
