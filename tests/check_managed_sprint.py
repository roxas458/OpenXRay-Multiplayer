"""Read-only actual managed native sprint seam and closed compatible intent."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrGame/Actor_Movement.cpp').read_text(encoding='utf-8-sig')
actor=(engine/'src/xrGame/Actor.cpp').read_text(encoding='utf-8-sig')
clip=(engine/'src/xrGame/ActorAnimation.cpp').read_text(encoding='utf-8-sig')
assert 'Game().PlayerCanSprint(this)' in stock and 'InventoryAllowSprint()' in stock and 'conditions().IsCantSprint()' in stock
assert 'scale *= m_fSprintFactor' in stock and '"sprint_koef"' in actor and '"norm_escape_00"' in clip
codec=(root/'core/include/oxrmp/native_guest_motion_input.hpp').read_text()
view=(root/'adapters/openxray16/managed_view_input.hpp').read_text()
viewer=(root/'adapters/openxray16/static_surface_native.inc').read_text()
plan=(root/'adapters/openxray16/native_guest_motion.hpp').read_text()
source=(root/'adapters/openxray16/native_guest_motion_actor.inc').read_text()
avatar=(root/'adapters/openxray16/managed_avatar.hpp').read_text()
anim=(root/'adapters/openxray16/managed_avatar_native.hpp').read_text()
body=(root/'adapters/openxray16/native_host_body_owner.inc').read_text()
stamina=(root/'adapters/openxray16/managed_stamina_native.inc').read_text()
def part(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
assert 'walk, run, sprint' in codec and 'f.wish.pace==Pace::sprint?16:0' in codec and 'flags>31||(flags&17)==17' in codec
assert 'keys_[sprint]?native_guest_motion::Pace::sprint' in view and 'SDL_SCANCODE_X:managed_input_.key(ManagedViewInput::sprint,down)' in viewer
assert 'get("sprint_koef",sprint)' in source and 'GameID()==eGameIDSingle&&a.CanSprint()' in source
assert 'w.pace==Pace::sprint&&r.sprint' in plan and 'actual==Box::standing' in plan and 'x==0&&z>0' in plan and '!intent.jump' in plan
assert 'sprint_scale=scale*f.sprint' in plan and 'else result.sprinting=false' in plan
native_drive=part(source,'HostController::drive','HostController::observe')
ordered(native_drive,'verified_managed_motion_scope(', 'plan(*intent', 'body->SetAcceleration(accel)', 'command->sprinting','wish|=mcSprint')
native_observe=part(source,'HostController::observe','HostController::close')
ordered(native_observe,'oxrmp_active_guest_body_facts','GetVelocity(velocity)','environment==peOnGround','actual_forward','a.mstate_real|=mcSprint')
assert 'Gait::sprint' in avatar and '"norm_escape_00"' in avatar and 'direction==Direction::forward' in avatar
assert 'p.gait==Gait::sprint?H::sprint' in anim and 'a.mstate_real&mcSprint' in body
# Protected installed model preflight does not certify every sprint clip.
# Only an actual run clip in the same known native partitions can substitute
# for missing/incompatible sprint presentation; never hide a good rig merely
# because this optional animation is absent.
ordered(anim,'const auto idle=resolve(', 'auto next=resolve(', 'pose.gait==Gait::sprint&&!matching()',
        'fallback.gait=Gait::run', 'next=resolve(a,k,fallback,weapon)', 'if(!matching())return false', 'LL_PartBlendsCount(part)', 'a.PlayCycle(')
assert '(flags&mcSprint)!=0' in stamina
print('managed sprint: actual stock local sprint eligibility, configured acceleration, solved gait and stamina; old movement flags unchanged')
