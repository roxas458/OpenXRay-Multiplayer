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
# Production remote managed role follows original CoP keyboard actions,
# including custom primary/secondary keys. Actual stock source says the
# accel flag disables acceleration, and sprint_toggle toggles on press;
# release does not cancel by itself.
stock_input=(engine/'src/xrGame/ActorInput.cpp').read_text(encoding='utf-8-sig')
assert 'case kSPRINT_TOGGLE: { mstate_wishful ^= mcSprint;' in stock_input
assert 'case kACCEL: mstate_wishful |= mcAccel;' in stock_input
ordered(stock,'bool isActorAccelerated(', 'if (mstate & mcAccel)', 'res = false;', 'else', 'res = true;')
remote=(root/'adapters/openxray16/remote_checkpoint_scene_owner.inc').read_text()
assert 'ManagedViewInput input_{true}' in remote
ordered(remote,'bool movement_allowed()', '!dialogue_.active()', '!watch_.joined()', 'remote_native_load_vote::active', 'native_party_sleep::active')
ordered(remote,'movement_key(int key)', 'switch(GetBindedAction(key))', 'case kFWD:return K::forward',
        'case kACCEL:return K::run_left', 'psActorFlags.test(AF_CROUCH_TOGGLE)', 'case kCROUCH_TOGGLE', 'case kSPRINT_TOGGLE', 'case kJUMP')
ordered(remote,'void keyboard(int key,bool down)', 'movement_keys_.release(key,input_)','movement_allowed()',
        'movement_open&&movement_keys_.key(key,bound,down,input_)', 'if(!movement_open&&movement_keys_.key(key,bound,down,input_))return;',
        'SDL_SCANCODE_F11){inventory_actions_.weapon_cycle_key(down)')
assert 'SDL_SCANCODE_X' not in remote
ordered(remote,'input_.focus(movement_allowed());','input_.activate(*installed)', 'movement_allowed()?input_.sample():std::nullopt',
        'submit_checkpoint_native_motion(*own,intent.value_or(neutral))')
ordered(remote,'void IR_OnKeyboardRelease','movement_keys_.release(key,input_)','inventory_actions_.box_visible()',
        'if(movement_allowed())input_.mouse(x,y)','IR_OnDeactivate','movement_keys_.clear()')
ordered(view,'if(stock_defaults_&&key==sprint)sprint_latched_=!sprint_latched_','if(stock_defaults_)',
        'const bool walking=keys_[run_left]','if(f<=0||s||walking||crouched', 'sprint_latched_?native_guest_motion::Pace::sprint',
        'walking?native_guest_motion::Pace::walk:native_guest_motion::Pace::run')
ordered(view,'class ManagedMovementKeys','held_[raw].reset()','--counts_[key]==0','input.key(key,false)',
        'if(held_[raw])return true;', 'held_[raw]=*bound','++counts_[*bound]==1','input.key(*bound,true)')
assert 'F11: switch carried weapon' in (root/'adapters/openxray16/managed_action_display.hpp').read_text()
assert 'bindings.release(13,stock)' in (root/'tests/managed_view_input.cpp').read_text()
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
