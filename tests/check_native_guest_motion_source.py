"""Pinned native movement role source audit, not a live admission or solver test."""
from pathlib import Path
import argparse,subprocess
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--engine",type=Path,required=True);p.add_argument("--mode",choices=("default","fixture"),required=True);a=p.parse_args()
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    def read(name):return (a.engine/"src"/name).read_text(encoding="utf-8-sig")
    world=read("xrPhysics/PHWorld.cpp");movement=read("xrGame/Actor_Movement.cpp");condition=read("xrGame/ActorCondition.cpp");simple=read("xrPhysics/PHSimpleCharacter.cpp")
    if a.mode=="default":
        assert "native_guest_motion_world.inc" not in world and "native_guest_motion_actor.inc" not in movement and "OXRMP_MotionConditionLoaded" not in condition and "native_guest_motion_shape.inc" not in simple
        print("ordinary stock movement/condition source unchanged");return
    assert "native_guest_motion_world.inc" in world and "native_guest_motion_actor.inc" in movement and "OXRMP_MotionConditionLoaded" in condition
    assert "oxrmp_motion_settings=nullptr" in condition and "oxrmp_motion_settings=pSettings" in condition
    # Fresh actual collision branch must stamp this ordinary solver step;
    # PhDataUpdate captures before the stock contact reset, not stale normal.
    assert simple.count("oxrmp_motion_ground_step=ph_world->m_steps_num;")==2
    assert "oxrmp_motion_body_step=ph_world->m_steps_num" in simple and "oxrmp_motion_ground_step==oxrmp_motion_body_step" in simple
    assert "native_guest_motion_shape.inc" in simple
    assert "const float oxrmp_actual_step=fixed_step" in world and "oxrmp_motion_elapsed_seconds+=double(oxrmp_actual_step)" in world and "fixed_step!=oxrmp_actual_step" in world
    # The actual active role body proof is the inverse of PreparedOnly.
    root=Path(__file__).resolve().parents[1]/"adapters/openxray16"
    native=(root/"native_guest_motion_actor.inc").read_text();proof=(root/"native_guest_motion_world.inc").read_text()
    assert "PreparedOnly()||!oxrmp_frame_registered||oxrmp_frame_mt" in proof and "oxrmp_frame_mt = mt" in world and "oxrmp_frame_mt = false" in world and "b_processing||b_world_freezed" in proof
    assert "verified_managed_controller_scope(ticket,witness)" in native and "verified_managed_motion_scope(ticket,witness)" in native and "native::verified_scope(ticket,witness)" not in native and "a->IsSheduled()||a->processing_enabled()" in native
    opening=native[native.index("bool HostController::open"):native.index("bool HostController::submit")]
    assert "used_||state_" in opening and "used_=true" in opening and "a.m_time_lock_accel=0" in opening and "a.mstate_old=a.mstate_real=a.mstate_wishful=initial" in opening
    assert ".reinit(" not in opening and "->reinit(" not in opening
    drive=native[native.index("bool HostController::drive"):native.index("HostController::observe")]
    observe=native[native.index("HostController::observe"):native.index("bool HostController::close")]
    for key in ("SetCamDir(direction)","SetMaximumVelocity(accel.magnitude()/10.f)","SetAcceleration(accel)","body->Jump(accel)"):
        assert key in drive
    assert "state_->steps.observe(r->step)" in observe and "GetPosition(foot)" in observe and "GetVelocity(velocity)" in observe
    assert "facts.body_step<=state_->initial_step" in observe and "oxrmp_active_guest_body_facts" in observe
    assert "oxrmp_active_guest_body_stop" in drive and "CPHSimpleCharacter::SetAcceleration" not in native and "a->CPHSimpleCharacter::SetAcceleration(stop)" in proof
    assert "->SetPosition(" not in drive+observe and "->SetVelocity(" not in drive+observe and "->g_Physics(" not in drive+observe and "->IR_On" not in drive+observe
    actor_owner=(root/"native_host_body_owner.inc").read_text()
    managed=(root/"native_guest_managed_frame.inc").read_text()
    presenter=(root/"pending_resident_render.hpp").read_text()
    assert "r->participant->observe_body(*solved)" in managed
    assert actor_owner.index("r.animation.apply")<actor_owner.index("refresh_resources()",actor_owner.index("r.animation.apply"))
    assert actor_owner.index("refresh_resources()",actor_owner.index("r.animation.apply"))<actor_owner.index("managed_avatar::capture")
    assert "row.actual" in presenter and "exact_pose_.bind" in presenter
    print("actual active stock controller witness, closed wish/solved-step split, exact same-step stock skeletal presentation, no prepared or stock input callbacks")
if __name__=="__main__":main()
