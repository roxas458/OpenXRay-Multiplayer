"""Read-only final survived emission presentation guard."""
from pathlib import Path
src=Path(__file__).resolve().parents[1]
read=lambda s:(src/s).read_text()
assert "observe_final" in read("adapters/openxray16/cop_surge_av.hpp")
assert "surge_fade.ppe" in read("adapters/openxray16/cop_surge_av.hpp")
import sys,zipfile,hashlib
def order(s,*xs):
    cursor=0
    for x in xs:cursor=s.index(x,cursor)+len(x)
root=Path(sys.argv[1]) if len(sys.argv)>1 else src/"engines/openxray16"
stock=lambda n:(root/"src"/n).read_text(encoding="utf-8-sig")
order(stock("xrGame/PostprocessAnimator.cpp"),"CPostprocessAnimator::CPostprocessAnimator(int id, bool cyclic)","BasicPostProcessAnimator(id, cyclic)","void CPostprocessAnimator::Load","if (!m_bCyclic)","fLifeTime = f_length","bool CPostprocessAnimator::Valid()","return CEffectorPP::Valid()")
order(stock("xrEngine/CameraManager.cpp"),"void CCameraManager::UpdatePPEffectors","pp_affected = pp_identity","m_EffectorsPP.size() - 1","eff->Valid() && eff->Process(l_PPInf)","pp_affected.add(l_PPInf)","pp_affected.sub(pp_identity)","if (!eff->bOverlap)","pp_affected.normalize()")
emission=read("adapters/openxray16/remote_emission_registry.inc")
order(emission,"if(final){","if(survival.anabiotic)return se::Result::unavailable","w.marked=survival.marked.has_value()",
    "apply_cop_marked(step,hp):r->participant->apply_cop_terminal(step,hp)","if(r->participant->actor_->g_Alive())","return book.terminal(event,n)","book.finish(event)")
source=read("adapters/openxray16/managed_shelter_native.hpp")
order(source,"if(result==se::Result::sheltered||result==se::Result::applied)","t.sheltered?rw::OutcomeKind::covered:final?rw::OutcomeKind::exposed_final","observe_outcomes")
wire=read("core/include/oxrmp/remote_live_weather.hpp")
assert "row->birth==id.birth" in wire and "row->observation.step>role.solved.step" in wire and "dt+outcome->age>=stage_ttl_ms" in wire
av=read("adapters/openxray16/cop_surge_av.hpp")
order(av,"inline bool mounted_final_fade",'FS.exist(local,"$level$","surge_fade.ppe")','FS.exist(path,"$game_anims$","surge_fade.ppe")',"bounded_ppe")
order(av,"void observe_final","!live_body","!remote_live_weather::valid(*outcome)","outcome->kind!=remote_live_weather::OutcomeKind::exposed_final",
    "outcome->serial<=final_serial_","outcome->step<final_step_","final_serial_=outcome->serial","final_step_=outcome->step","stock_manager()","mounted_final_fade()",
    "xr_new<CPostprocessAnimator>(4,false)",'final_fade_->Load("surge_fade.ppe")',"final_fade_->GetLength()","length>60.f")
assert "final_serial_=" not in av.split("void clear()noexcept",1)[1].split("void observe_final",1)[0]
order(av,"void begin_render()","last_pp_frame_==Device.dwFrame","SPPInfo affected=pp_identity","pp->bOverlap","pp->Valid()","pp->Process(effect)","affected.add(effect)",
    "affected.sub(pp_identity)","if(final_fade_&&!blend(final_fade_))xr_delete(final_fade_)","if(current_&&shock_)(void)blend(shock_)","affected.normalize()",
    "SetPostProcessParams(affected)","void end_render()","CCameraManager::ResetPP()")
scene=read("adapters/openxray16/remote_checkpoint_scene_owner.inc")
order(scene,"persistent_.remote_acknowledged(exact->grant,exact->body)","checkpoint_native_weather_view(*own)","remote_surge_av_.observe(sky->stage",
    "if(sky&&sky->state.level==campaign_level_id(live_offer_->target.adapter)&&exact->body.sample)",
    "observe_final(sky->outcome,exact->body.sample->body.health>0)","surge_frame.observed=true")
assert "add_pp_effector(" not in av and "ChangeHealth(" not in av and "SetHealth(" not in av
if len(sys.argv)>2:
    assert len(sys.argv)==4 and sys.argv[2]=="--scripts"
    with zipfile.ZipFile(sys.argv[3]) as z:
        raw=z.read("scripts/surge_manager.script");script=raw.decode("cp1251")
    assert hashlib.sha256(raw).hexdigest()=="c171cb60af8b561262b7d52ca0f058fa69cae4538c0c003f5714144f5c428a65"
    assert "local sleep_fade_pp_eff" in script and 'level.add_pp_effector("surge_fade.ppe", sleep_fade_pp_eff, false)' in script
    order(script,'db.actor:hide_weapon()','xr_effects.disable_ui_only(db.actor, nil)','kill_all_unhided_after_actor_death()','db.actor:kill(db.actor)',
        'level.add_cam_effector("camera_effects\\\\surge_02.anm"','level.add_pp_effector("surge_fade.ppe", sleep_fade_pp_eff, false)','db.actor.health = db.actor.health-0.05')
    print("PRIVATE_COP_FINAL_FADE_ORACLE_OK original final survivor callback and installed native resource reference only")
print("COP_FINAL_FADE_SOURCE_OK actual authenticated settled living exposed final outcome, one-shot original postprocess, exact stock overlap and renderer drain; no game run")
