"""Read-only evidence for real stock contact-driven managed jump cooldown."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrGame/Actor_Movement.cpp').read_text(encoding='utf-8-sig')
character=(engine/'src/xrPhysics/PHSimpleCharacter.h').read_text(encoding='utf-8-sig')
source=(root/'adapters/openxray16/native_guest_motion_actor.inc').read_text()
policy=(root/'adapters/openxray16/native_guest_motion.hpp').read_text()
world=(root/'adapters/openxray16/native_guest_motion_world.inc').read_text()
def part(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
assert 'static const float s_fJumpTime = 0.3f;' in stock
assert 'native_guest_motion_actor.inc' in (root/'tools/patch_native_guest_motion.py').read_text()
ordered(stock,'movement()->gcontact_Was','m_fJumpTime = s_fJumpTime;')
ordered(stock,'curr_env == CPHMovementControl::peOnGround || curr_env == CPHMovementControl::peAtWall','m_fJumpTime -= dt;')
ordered(character,'virtual bool ContactWas()','if (b_meet_control)','b_meet_control = false','return true')
clock=part(policy,'class JumpWindow final','class StepFence final')
ordered(clock,'step<=step_','elapsed<=elapsed_','if(contact)','remaining_=delay_','grounded_&&grounded','elapsed-elapsed_')
assert 'bool ready()' in clock and 'remaining_<=0.' in clock and 'step_&&grounded_' in clock
state=part(source,'struct HostController::State','HostController::HostController')
assert 'JumpWindow jump_window{s_fJumpTime}' in state
assert 'last_jump' not in source and 'jumped_once' not in source
observe=part(source,'HostController::observe','HostController::close')
ordered(observe,'oxrmp_active_guest_body_facts','facts.world_step!=r->step','r->body->ContactWas()',
        'r->body->CheckInvironment()','jump_window.observe(r->step,facts.elapsed_seconds,environment==peOnGround,m->gcontact_Was)')
assert 'ActiveGuestMotionTime(step,seconds,elapsed)' in world
# No caller-provided duration, client landing label or repeated held input
# can open a jump. Only the exact native solver gate and a real JumpState.
drive=part(source,'HostController::drive','HostController::observe')
ordered(drive,'verified_managed_motion_scope','!state_->jump_window.ready()','plan(*intent','body->Jump(accel)',
        'jumped=body->JumpState()','if(jumped)','jump_window.jump()','ConditionJump(')
print('managed landing: original stock ContactWas and actual solved ground clock rearm jump cooldown, no wall/client-time bypass')
