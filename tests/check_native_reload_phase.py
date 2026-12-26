"""Read-only proof of same-source native reload phase and explicit OV9 compatibility."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at);assert at>=0,token
        at+=len(token)
core=read("core/include/oxrmp/native_combat.hpp")
patch=read("tools/patch_managed_ai_attention.py")
vo=read("core/include/oxrmp/visual_overlay.hpp")
source=read("adapters/openxray16/visual_overlay_native.hpp")
mesh=read("adapters/openxray16/remote_npc_display.hpp")
host=read("net/src/native_combat_impl.inc")
guest=read("net/src/native_combat_endpoint.inc")
assert "subscribe_reload_phase=10,reload_phase_snapshot=11" in core
assert "phase_mask_width=2" in core and "limit<1200" in core
assert "r.domain!=Domain::npc" in core
assert "struct ReloadPhase" in vo and "std::optional<ReloadPhase> reload_phase" in vo
ordered(source,"observe_reload_phase(","resolve_local_clip(anim,clip,Kind::reload)","def->bone_or_part","LL_PartBlendsCount","LL_PartBlend","b->channel","CBlend::eAccrue","best->motionID!=motion","best->stop_at_end","capture_reload_phase")
ordered(source,"if(health)","StockState{action,clip,mesh,health,zoom}","action==Kind::reload","observe_reload_phase")
ordered(patch,"bool CStalkerAnimationManager::OXRMP_ObserveOrdinaryReload","m_weapon!=&weapon","m_torso.animation()!=motion","m_torso.blend()!=blend","inv.ItemFromSlot(active)!=item","item->m_pInventory!=&inv","const auto& variants=torso[slot].A[4].A","weapon.GetReloadState()","variants[index]==motion")
assert "OXRMP_ObserveOrdinaryReload(weapon,anim,motion,best)" in source and "typeid(*stalker)!=typeid(CAI_Stalker)" in source
actual=patch.split("bool CStalkerAnimationManager::OXRMP_ObserveOrdinaryReload",1)[1].split("MotionID CStalkerAnimationManager::assign_torso_animation()",1)[0]
assert "weapon.strapped_mode()" in actual and "strapped()" not in actual # stock strapped() can mutate weapon
assert "stage.reload_phase?nc::Op::reload_phase_snapshot" in host and "if(!stage.reload_phase)" in host
assert "f->op==nc::Op::subscribe_reload_phase" in host and "native_combat_reload_phase_requested" in guest
assert "if(!f||!nc::subscription(f->op)" in host # old host ignores unknown optional requests
assert "phased_&&!reload_phase_snapshot(f.op)" in core
ordered(core,"inline View presentation(","const bool phase=reload_phase_snapshot(view->op)","if(phase&&elapsed_ms<view_ttl_ms)fresh.local_residence_ms=std::uint16_t(elapsed_ms)","inline std::optional<std::uint16_t> reload_phase_age(","view->source_age_ms[i])+view->local_residence_ms")
ordered(mesh,"void correct_reload_phase","key.kind!=visual_overlay::Kind::reload","observed_.active_parts()","local_action_","LL_PartBlendsCount","LL_PartBlend","b->Callback","advance_reload_phase","b->timeCurrent","b->dwFrame=Device.dwFrame")
ordered(mesh,"if(!observed_started_&&local_action_.valid()","correct_reload_phase(*anim,key","anim->UpdateTracks()")
assert "native_combat::renderer_overlay(combat,actual)" in mesh and "reload_phase_age(view,current)" in core
assert "if(!current_life(r.id,LifePhase::living))continue;" in mesh
if len(sys.argv)>1:
    engine=Path(sys.argv[1])/'src'
    blend=(engine/'Include/xrRender/animation_blend.h').read_text()
    skeleton=(engine/'Layers/xrRender/SkeletonAnimated.cpp').read_text()
    torso=(engine/'xrGame/stalker_animation_torso.cpp').read_text()
    assert "case CWeapon::eSubstateReloadInProcess: return (animation[4].A[1]);" in torso
    assert "case CWeapon::eSubstateReloadEnd: return (animation[4].A[2]);" in torso
    assert "timeCurrent = timeTotal - END_EPS_l" in blend and "SAMPLE_SPF + EPS" in blend
    assert "if (!b_force && B.dwFrame == Device.dwFrame)" in skeleton
    assert "B.timeTotal = m_Motions[B.motionID.slot].bone_motions[LL_GetBoneRoot()]->at(motion_ID.idx).GetLength()" in skeleton
print("NATIVE_RELOAD_PHASE_SOURCE_OK exact actual reload phase, same native held/action source, negotiated timed OV9, no callback or restart")
