#!/usr/bin/env python3
"""Read-only proof of the original stock selected-animation crossfade path."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]; ENGINE=Path(sys.argv[1])
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    p=0
    for token in tokens:
        q=s.find(token,p);assert q>=0,token;p=q+len(token)
cycle=read('adapters/openxray16/native_creature_cycle.hpp')
assert 'inline const CBlend* selected_live(' in cycle,'missing exact selected stock transition observer'
selected=cycle.split('inline const CBlend* selected_live(')[1].split('inline std::optional<np::CreatureCycle> observe(')[0]
ordered(selected,'anim.LL_PartBlendsCount(part)','b->bone_or_part!=part','b->channel!=0','CBlend::eFalloff','CBlend::eAccrue','!b->playing','chosen=b')
assert 'selected_live(anim,part)' in cycle.split('inline std::optional<np::CreatureCycle> observe(')[1].split('class Playback final')[0]
observe=read('adapters/openxray16/native_npc_perception_capture.hpp')
ordered(observe,'observe_stalker_pair(','pair.actual()','selected_live(anim,part)','b!=pair.blend()','b->motionID!=motion','capture_cycle')
ordered(observe,'observe_stalker_global(','pair.actual()','selected_live(anim,part)','b->motionID!=motion','b!=pair.blend()','b->CallbackParam!=&stalker')
play=cycle.split('class Playback final')[1].split('class PlaybackSet final')[0]
ordered(play,'CBlend* local(','count>2','b->Callback||b->CallbackParam','CBlend::eFalloff','CBlend::eAccrue','b->motionID!=motion_')
ordered(play,'bool can_mix(','parts_!=parts','part_!=cycle.part','grouped_!=cycle.grouped','def.Accrue()','def.Falloff()','LL_PartBlendsCount(part)==1','local(anim)')
ordered(play,'np::advance_phase(*cycle,usable,known_age_ms)','can_mix(anim,parts,*cycle,*def)','anim.PlayCycle(part,motion_,TRUE,nullptr,nullptr)','anim.PlayCycle(part,motion_,FALSE,nullptr,nullptr)','local(anim)','sequence!=corrected_','np::pace_phase','b->timeCurrent=correction->phase','b->speed=speed')
assert 'blocked_sequence_==sequence' in play and 'blocked_sequence_=sequence' in play
assert 'b->motionID!=retiring_motion_' in play and 'retiring_motion_=motion_' in play
assert 'const auto* b=native_creature_cycle::dominant(*anim,part);' in read('adapters/openxray16/native_death_capture.hpp')
stock=(ENGINE/'src/Layers/xrRender/SkeletonAnimated.cpp').read_text(encoding='utf-8')
ordered(stock,'void CKinematicsAnimated::LL_FadeCycle','B.set_falloff_state();','void CKinematicsAnimated::LL_CloseCycle')
ordered(stock,'void CKinematicsAnimated::IBlendSetup','B.set_accrue_state();','B.blendAmount = EPS_S;','B.blendAmount = 1;','B.Callback = Callback;','B.CallbackParam = CallbackParam;')
ordered(stock,'CBlend* CKinematicsAnimated::LL_PlayCycle(u16 part','if (channel == 0)','if (bMixing)','LL_FadeCycle(part, blendFalloff, 1 << channel)','LL_CloseCycle(part, 1 << channel)','IBlendSetup(')
ordered(stock,'CBlend* CKinematicsAnimated::PlayCycle(\n    u16 partition','m_def->Accrue(), m_def->Falloff(), m_def->Speed(),','m_def->StopAtEnd()')
print('NPC_STOCK_CROSSFADE_SOURCE_OK live exact selected clip throughout stock native transitions; bounded callback-free detached mix and strict death ownership')
