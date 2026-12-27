"""Local same-step stock landing leg presentation; no network/stock action import."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrGame/ActorAnimation.cpp').read_text(encoding='utf-8-sig')
controls=(engine/'src/xrGame/Actor_Movement.cpp').read_text(encoding='utf-8-sig')
assert '"_jump_end"' in stock and '"_jump_end_1"' in stock and 'M_legs = ST->landing[0]' in stock and 'M_legs = ST->landing[1]' in stock
assert 'GetContactSpeed() > 4.f' in controls and 's_fLandingTime1 = 0.1f' in controls and 's_fLandingTime2 = 0.3f' in controls
body=(root/'adapters/openxray16/native_host_body_owner.inc').read_text()
view=(root/'adapters/openxray16/managed_avatar.hpp').read_text()
anim=(root/'adapters/openxray16/managed_avatar_native.hpp').read_text()
resources=(root/'adapters/openxray16/native_host_resources.inc').read_text()
frame=(root/'adapters/openxray16/native_guest_managed_frame.inc').read_text()
def part(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
impact=part(body,'HostParticipant::apply_static_impact','HostParticipant::activate_body')
ordered(impact,'!eligible||','landing_contact.reset()', 'oxrmp_take_host_static_impact(', 'block_damage_step_end', 'contact.step==step', 'contact.direction.y>', 'landing_contact=', 'GodMode()', 'OXRMP_ApplyStaticStrike(')
assert 'LandingTrack landing' in resources
observe=part(body,'HostParticipant::observe_body','HostParticipant::primary_motion_pair')
ordered(observe,'oxrmp_read_host_participant_body(', 'solved.step!=actual.step','r.landing.observe(', 'solved.elapsed_seconds','solved.support_contact','gcontact_Was','r.landing_contact','r.animation.apply(', 'refresh_resources()', 'managed_avatar::capture(')
assert 'contact->step==step' in view and 'elapsed-*airborne_since_' in view and 'support&&regained' in view and 'elapsed>=expires_' in view
assert '"_jump_end_1"' in view and '"_jump_end"' in view
ordered(anim,'if(cue&&cue->step>landing_seen_', 'landing_seen_=cue->step', 'ID_Cycle_Safe(landing_name(', 'def->bone_or_part==next->parts[0]', 'start_landing=true', 'else if(cue&&cue->step==landing_seen_', 'if(!playing(0))', 'a.PlayCycle(')
assert 'cue->step==step' in anim and 'if(i==0&&keep_landing){if(!playing(i))return false;continue;}' in anim
assert 'if(!playing(0)){next->ids[0]=normal_leg;landing_motion_.reset();}' in anim and 'if(i==1&&!start_paid&&(preserved||keep_paid)){if(!playing(i))return false;continue;}' in anim
assert 'blend->Callback||blend->CallbackParam' in anim
ordered(frame,'sample_managed_life(', 'managed_medkit_step(', 'controller.observe(', 'observe_body(*solved)')
print('native landing leg animation from exact selected stock floor strike and actual solver contact, one event and bounded native time, no new Ready or item state')
