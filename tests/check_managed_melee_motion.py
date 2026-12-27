"""Read-only actual stock melee impulse -> independent native guest ownership."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
read=lambda p:(root/p).read_text()
stock=lambda p:(engine/'src'/p).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
marker=stock('xrGame/ai/monsters/control_animation_base.cpp')
assert 'HitEntity(enemy, params.hit_power, params.impulse, params.impulse_dir)' in marker
send=stock('xrGame/ai/monsters/basemonster/base_monster_feel.cpp')
assert 'HS.impulse = (impulse)' in send
movement=stock('xrGame/PHMovementControl.cpp')
apply=movement.split('void CPHMovementControl::ApplyHit(',1)[1].split('void CPHMovementControl::SetFrictionFactor',1)[0]
ordered(apply,'Environment() == CPHMovementControl::peOnGround','eHitTypeWound:', 'SetVelocity(', 'hit_type == ALife::eHitTypeWound','ApplyImpulse(dir, P)')
imp=movement.split('void CPHMovementControl::ApplyImpulse(',1)[1].split('void CPHMovementControl::SetVelocityLimit',1)[0]
ordered(imp,'if (fis_zero(P))','force.mul(P / fixed_step)','AddControlVel(force)','m_character->ApplyImpulse(dir, P)')
physics=stock('xrPhysics/PHSimpleCharacter.cpp')
assert 'b_external_impulse = true;' in physics and 'b_external_impulse = false;' in physics
queue=read('adapters/openxray16/managed_projectile.hpp')
assert 'float impulse{}' in queue and 'valid_melee_impulse(x.impulse)' in queue and 'x.impulse==0.f' in queue
ai=read('adapters/openxray16/managed_ai_attention_native.hpp')
assert 'valid_melee_impulse(params.impulse)' in ai and 'params.hit_power,params.impulse,direction' in ai
provider=read('adapters/openxray16/managed_projectile_registry.inc')
ordered(provider,'Row* melee_owner(', 'melee_motion_ready(step)','bool queue_managed_melee(', 'power,float impulse', 'hit.impulse=impulse','r->managed->melee.push(')
registry=read('adapters/openxray16/managed_zone_registry.inc')
ordered(registry,'hit.melee!=take_melee','p.apply_projectile_damage(hit)','if(take_melee&&p.actor_->g_Alive()', 'p.melee_motion_ready(step)', 'm.controller.apply_melee_impulse(')
controller=read('adapters/openxray16/native_guest_motion_actor.inc')
actual=controller.split('bool HostController::apply_melee_impulse(',1)[1].split('bool HostController::drive(',1)[0]
ordered(actual,'serial<=state_->melee_impulse_serial','exact_actor(state_->scope,true)!=&a','recheck(r,true)','bound(this,r)','r.step!=step','oxrmp_active_guest_body_facts','movement->bExernalImpulse','movement->CheckEnvironment(','movement->ApplyHit(direction,impulse,ALife::eHitTypeWound)','state_->melee_impulse_serial=serial','oxrmp_active_guest_body_facts')
assert 'state_->melee_impulse_active' in actual and 'melee_impulse_active' in controller.split('bool HostController::zone_pull_pending()',1)[1].split('bool HostController::queue_zone_pull',1)[0]
assert 'facts.external_impulse' in controller.split('std::optional<SolvedBody> HostController::observe',1)[1]
assert 'OXRMP_MotionImpulseActive()' in read('adapters/openxray16/native_guest_motion_world.inc')
assert 'return b_external_impulse' in read('tools/patch_native_guest_motion.py')
assert 'params.impulse' not in actual # only locally queued scalar
assert 'GE_HIT(' not in actual and 'SetPosition(' not in actual and 'g_actor->' not in actual
print('MANAGED_MELEE_MOTION_SOURCE_OK exact loaded animation marker impulse, owner-local stock Wound physics, pending ODE impulse fences checkpoint')
