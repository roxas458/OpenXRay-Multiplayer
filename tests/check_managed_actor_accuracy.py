"""Read-only private native actor accuracy/actual solver camera derivative audit."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=engine/'src/xrGame'
actor=(stock/'Actor.cpp').read_text(encoding='utf-8-sig')
for key in ('disp_base','disp_aim','disp_vel_factor','disp_accel_factor','disp_crouch_factor','disp_crouch_no_acc_factor'):
    assert f'pSettings->r_float(section, "{key}")' in actor
camera=(stock/'ActorCameras.cpp').read_text(encoding='utf-8-sig')
assert 'vPrevCamDir.sub(cameras[eacFirstEye]->vDirection).magnitude() / Device.fTimeDelta' in camera
weapon=(stock/'Actor_Weapon.cpp').read_text(encoding='utf-8-sig')
assert 'float CActor::GetWeaponAccuracy() const' in weapon and 'state.fAVelocity = fCurAVelocity' in weapon
resources=(root/'adapters/openxray16/native_host_resources.inc').read_text()
assert 'stock_accuracy_config()' in resources, 'private actor stock accuracy configuration is absent'
for token in ('m_fDispBase=deg2rad(', 'm_fDispAim=deg2rad(', 'm_fDispVelFactor=', 'm_fDispAccelFactor=', 'm_fDispCrouchFactor=', 'm_fDispCrouchNoAccelFactor=', 'accuracy_config=stock_accuracy_config()'):
    assert token in resources, token
body=(root/'adapters/openxray16/native_host_body_owner.inc').read_text()
assert 'a.cam_FirstEye()->Direction()' in body and 'r.angular.observe(actual.step,solved.elapsed_seconds' in body
assert 'a.fCurAVelocity=' in body and 'a.GetWeaponAccuracy()' in body and 'r.accuracy_step=actual.step' in body
assert 'r.angular.reset()' in body and 'r.accuracy_step=0' in body
recheck=body[body.index('HostParticipant::private_weapon_accuracy('):body.index('bool HostParticipant::primary_motion_pair') ]
for token in ('active_sample_->step!=step', 'body_native_exact(still)', 'r.angular.current(step', 'r.accuracy_rate', 'matches_held', 'accuracy==r.accuracy_value'):
    assert token in recheck, token
assert 'Device.fTimeDelta' not in body, 'native owner accuracy requires actual solver time, not render dt'
participant=(root/'adapters/openxray16/native_host_participant.inc').read_text()
assert 'a.SetZoomAimingMode(false)' in participant, 'private detached actor must initialize its actual unzoomed native flag'
track=(root/'core/include/oxrmp/managed_actor_accuracy.hpp').read_text()
for token in ('step<=previous_->step','elapsed<=previous_->elapsed','magnitude','std::sqrt','reset()'):
    assert token in track, token
print('actual local stock actor accuracy coefficients and native solved camera derivative; no trigger/hit authority')
