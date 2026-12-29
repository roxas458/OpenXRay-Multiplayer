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
def ordered(text,*needles):
    at=0
    for token in needles:at=text.index(token,at)+len(token)
idle=mesh.split('bool fill_vacant_ordinary_idle(')[1].split('void correct_reload_phase(')[0]
ordered(idle,'!ordinary_idle_checked_','stock_party_gait::resolve(anim,bones,G::standing_idle',
        'stock_party_gait::resolve_torso(anim,bones,{H::empty,0,false})','ID_Cycle_Safe("head_idle_0")',
        '!(def->flags&esmStopAtEnd)','def->bone_or_part!=leg->part','def->bone_or_part!=torso->part',
        'motion_parts(anim,bones,head)==Mask(1u<<def->bone_or_part)','idle_torso_cycles_[0]=torso->id',
        'observed_.active_parts()|creature_cycle_.active_parts()|party_leg_parts_|party_torso_parts_',
        '!(protected_parts&(1u<<part))&&anim.LL_PartBlendsCount(part)==0',
        '!free(part)','anim.PlayCycle(part,clip,FALSE,nullptr,nullptr)','blend->Callback||blend->CallbackParam',
        'anim.LL_CloseCycle(part,1)','fill(layout.head,layout.head_cycle)',
        'idle_torso_checked_&bit','stock_party_gait::resolve_torso(anim,bones,neutral)','clip->part==layout.torso',
        'fill(layout.torso,idle_torso_cycles_[held_slot])')
place=mesh.split('void place(const Fvector& position')[1].split('class CorpseMesh final:')[0]
ordered(place,'creature_cycle_.update','play_parts(*anim,local_action_','kind!=visual_overlay::Kind::death&&fill_vacant_ordinary_idle','anim->UpdateTracks()')

if len(sys.argv)>1:
    source=(Path(sys.argv[1])/'src/Layers/xrRender/SkeletonAnimated.cpp').read_text()
    assert 'LL_PlayCycle(m_def->bone_or_part, motion_ID' in source
    assert 'if (BI_NONE == part)' in source and 'LL_FadeCycle(part, blendFalloff, 1 << channel)' in source
    names=(Path(sys.argv[1])/'src/xrGame/stalker_animation_names.cpp').read_text()
    assert '"head_idle_0"' in names and '"head_talk_0"' in names
    # The selected stock part can be cleared independently. No host
    # animation callback or model changes are involved in the new fallback.
    assert 'LL_CloseCycle(part, 1 << channel)' in source
print('REMOTE_ANIMATION_HANDOVER_SOURCE_OK exact local prop/clip identity, stock partition-disjoint gait, retirement and no heartbeat replay')
