#!/usr/bin/env python3
"""Read-only source proof for genuine stock global/script visual cycles."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
def read(p):return (r/p).read_text()
def stock(p):return (engine/'src'/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.find(token,start)
        assert start>=0,token
        start+=len(token)
manager=stock('xrGame/stalker_animation_manager_update.cpp')
reload=stock('xrGame/stalker_animation_manager.cpp')
pair=stock('xrGame/stalker_animation_pair.cpp')
names=stock('xrGame/stalker_animation_names.cpp')
assert 'head_names[] = {"head_idle_0", "head_talk_0", 0}' in names
assert 'm_script_bone_part_mask = CStalkerAnimationPair::all_bone_parts ^ (1 << bone_part)' in reload
assert 'm_head_animations.A.front())->bone_or_part' in reload
assert 'script().play(m_skeleton_animated, script_play_callback' in manager
assert 'global().play(m_skeleton_animated, global_play_callback' in manager
assert 'if (!(bone_part & (1 << i)))' in pair and 'if (!m_blend)' in pair
assert 'LL_PlayCycle(i, animation(), mix_animations ? TRUE : FALSE, callback, m_object)' in pair
assert 'LL_PlayCycle(i, animation(), mix_animations ? TRUE : FALSE, 0, 0)' in pair
codec=read('core/include/oxrmp/native_npc_perception.hpp')
assert 'subscribe_global=9,global_snapshot=10' in codec
assert 'bool grouped' in codec and 'valid_group' in codec
assert 'r.cycle&&r.cycle->grouped&&!global_snapshot(f.op)' in codec and 'return op==Op::global_snapshot||sight_snapshot(op);' in codec
assert 'wire::row_size(f.op,r)' in codec and 'bytes>wire::limit' in codec
assert 'global_&&!global_snapshot(f.op)' in codec
source=read('adapters/openxray16/native_npc_perception_capture.hpp')
assert 'observe_stalker_global' in source
capture=source[source.index('observe_stalker_global'):source.index('// This pass runs')]
ordered(capture,'pair.global_animation()','pair.actual()','pair.animation().valid()','pair.blend()',
        'global_parts(anim,bones)','def->bone_or_part!=BI_NONE','selected_live(anim,part)',
        'b->motionID!=motion','b!=pair.blend()','capture_cycle','observe_stalker_pair(head,anim,all)','valid_cycles')
assert 'manager.script()' in source and 'manager.global()' in source
for forbidden in ('PlayCycle(', 'LL_CloseCycle(', '->timeCurrent=', '->speed='):
    assert forbidden not in source,forbidden
play=read('adapters/openxray16/native_creature_cycle.hpp')
assert 'ID_Cycle_Safe("head_idle_0")' in play
assert 'def->bone_or_part==BI_NONE' in play and '(parts&forbidden)' in play
assert 'grouped_body_=global_parts(anim,bones)' in play and 'grouped_layout_checked_' in play
assert 'grouped_parts' in play and 'grouped_parts!=grouped_body_' in play
assert 'if(grouped&&active_parts()!=all)' in play
assert 'sequence==rejected_group_sequence_' in play and 'rejected_group_sequence_=sequence' in play
assert 'anim.PlayCycle(part,motion_,FALSE,nullptr,nullptr)' in play
assert 'b->Callback||b->CallbackParam' in play
impl=read('net/src/native_npc_perception_impl.inc')
endpoint=read('net/src/native_npc_perception_endpoint.inc')
state=read('net/src/native_guest_actor_state.inc')
assert 'stage.global?np::Op::global_snapshot' in impl
assert 'native_npc_perception_global_requested' in impl
assert 'queue(np::Op::subscribe_global)' in endpoint and 'native_npc_perception_global_requested=true' in endpoint
assert 'native_npc_perception_global_requested=false' in state
print('NATIVE_STALKER_GLOBAL_SOURCE_OK exact stock script/global selected pair and head, native local callbackless group, bounded optional format')
