"""Read-only oracle for native exact-motion suspension and fresh recovery."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrGame/Actor_Movement.cpp').read_text(encoding='utf-8-sig')
source=(root/'adapters/openxray16/native_guest_motion_actor.inc').read_text()
inbox=(root/'adapters/openxray16/native_guest_motion.hpp').read_text()
clock=(root/'adapters/openxray16/managed_stamina.hpp').read_text()
endpoint=(root/'net/src/native_guest_role_endpoint.inc').read_text()
transport=(root/'net/src/native_guest_role_impl.inc').read_text()
def part(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
# A missing *current* ACK is not identical to transport retirement: issue
# TTL and receipt TTL differ. Keep both strict; terminal withdraw is final.
assert 'now-r.acknowledged->at>=Impl::native_guest_view_ttl' in endpoint
assert 'now-r.ack_at<native_guest_view_ttl' in transport
assert 'if(r.retired)r.motion.retire()' in transport
suspend=part(inbox,'void suspend(','bool push(')
ordered(suspend,'fenced_=true','fence_at_=','sample_.reset()','pulse_=false')
assert 'seen_=' not in suspend and 'key_.reset()' not in suspend and 'held_jump_=false' not in suspend
received=part(inbox,'bool push_received(','std::optional<Intent> take(')
ordered(received,'seq<=seen_','fenced_&&at<=fence_at_','seen_=seq','sample_=s.frame.wish','(!fenced_||*s.jump_at>fence_at_)')
state=part(source,'struct HostController::State','HostController::HostController')
assert 'input.suspend(now);stamina_clock.gap();' in state and 'input_retired' not in source
assert 'void gap()noexcept{eligible_=false;}' in clock
submit=part(source,'bool HostController::submit','bool HostController::drive')
ordered(submit,'resolve(ticket,witness,true)','verified_managed_motion_scope(ticket,witness)','recheck(*r,true)',
        'same_owner_scope(*admitted,r->scope)','state_->suspend(now)','input.live(now)','f.solved.role!=s.managed->role','lease.body_lifetime().same(s.lease_life)','push_received(')
drive=part(source,'bool HostController::drive','HostController::observe')
ordered(drive,'verified_managed_motion_scope(ticket,witness)','if(!active)state_->suspend(now)','input.take(',
        'last_ack=guest_story::native::verified_managed_motion_scope','state_->suspend(millis());intent=neutral()', 'plan(*intent')
assert 'input.retire()' not in drive+submit
assert 'if (!GodMode())\n                conditions().ConditionJump(' in stock
ordered(drive,'body->Jump(accel)','jumped=body->JumpState()','if(!GodMode())','ConditionJump(', 'SetPower(c.GetPower())')
assert source.count('input.retire()')==2 # only exact close or actual detached lifetime
print('managed motion gap: fresh exact ACK resumes only fresh arrival, no stale edge, original ordinal and final lifetime fences retained')
