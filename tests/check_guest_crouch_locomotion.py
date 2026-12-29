"""CoP crouch jumping and stationary UI heartbeat use the native owned collider."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def text(rel): return (root/rel).read_text()
def part(src,first,last):
    start=src.index(first)
    return src[start:src.index(last,start+len(first))]
def ordered(src,*terms):
    start=0
    for term in terms: start=src.index(term,start)+len(term)
original=(engine/'src/xrGame/Actor_Movement.cpp').read_text(encoding='utf-8-sig')
native=(engine/'src/xrPhysics/PHActorCharacter.cpp').read_text(encoding='utf-8-sig')
actorjump=part(original,'bool CActor::CanJump()','bool CActor::CanMove()')
assert 'mcCrouch' not in actorjump and '!IsZoomAimingMode()' in actorjump
ordered(original,'// crouch','ActivateBoxDynamic(1)','ActivateBoxDynamic(2)','// jump','if (CanJump() && (mstate_wf & mcJump))')
ordered(native,'bool CPHActorCharacter::CanJump()', 'slide_material_index','m_ground_contact_normal', 'void CPHActorCharacter::Jump(', 'if (CanJump())','b_jump = true','jump_up_velocity','Enable()')
plan=text('adapters/openxray16/native_guest_motion.hpp')
jump=part(plan,'result.jump=intent.jump','return result;')
assert 'actual==Box::standing' not in jump, 'native guest crouch still suppresses jump'
ordered(jump,'r.jump','r.grounded','!w.aim','!r.actual_aim')
drive=part(text('adapters/openxray16/native_guest_motion_actor.inc'),'bool HostController::drive','HostController::observe')
ordered(drive,'verified_managed_motion_scope','!state_->jump_window.ready()','plan(*intent','body->Jump(accel)','jumped=body->JumpState()','if(jumped)','ConditionJump(')
front=text('adapters/openxray16/persistent_guest_owner.inc')
hold=part(front,'stationary_managed_wish(','bool send_motion(')
ordered(hold,'verified_health(now)','last_solved_->sample','native_solved_body::Stance::crouch','Pace::run','Pace::walk','Stance::standing')
assert 'sample.body.yaw' in hold and 'sample.pitch' in hold
remote=text('adapters/openxray16/remote_checkpoint_scene_owner.inc')
local=text('adapters/openxray16/static_surface_native.inc')
ordered(remote,'remote_acknowledged(exact->grant,exact->body)','persistent_.motion_receipt();','persistent_.stationary_managed_wish(now)','submit_checkpoint_native_motion(')
ordered(local,'if(managed_receipt)','persistent_.stationary_managed_wish(now)','persistent_.send_motion(')
print('GUEST_CROUCH_LOCOMOTION_SOURCE_OK: original jump acceptance for both real crouch boxes; exact solved stance retained on modal neutral')
world=text('adapters/openxray16/native_host_primary_contact_world.inc')
stance=part(world,'bool CPHWorld::TryHostPrimaryStance','bool oxrmp_try_host_primary_stance')
assert 'nearby.size()!=1' not in stance, 'any player in the broadphase sphere still blocks a stance change'
ordered(stance,'next.x!=old_size.x||next.z!=old_size.z','body_clearance(geometry,foot,envelope)','q_box(nearby',
        'HostActor0PairCurrent','HostPairBothCurrent','if(!other)return false','dGeomGetAABB','separate_xz(', 'if(!self_seen)return false','apply(resized)','apply(old)')
checks=text('adapters/openxray16/native_guest_body_shape.hpp')
ordered(checks,'bool separate_xz(', 'axis<3','std::isfinite','return false','axis!=1','return separated;')
print('GUEST_PARTY_STANCE_CLEARANCE_SOURCE_OK: nearby party AABBs are inspected; unknown or touching bodies block resize')
