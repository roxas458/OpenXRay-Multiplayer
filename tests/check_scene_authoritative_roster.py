"""Read-only check of the actual native renderer's exact OV12 life boundary."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
track=(r/'core/include/oxrmp/scene_motion.hpp').read_text()
view=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
test=(r/'tests/npc_scene_lifetime.cpp').read_text()
def ordered(text,*needles):
    at=-1
    for needle in needles:
        at=text.index(needle,at+1)
fence=track[track.index('bool visible('):track.index('// Avoid projecting')]
ordered(fence,'!permits(id,phase)','!roster_required','AgentLife::alive','AgentLife::dead')
assert '!canonical' in fence or 'canonical==' in fence
life=view[view.index('bool current_life('):view.index('void update_host(')]
ordered(life,'npc_life_.visible','roster_required_','native_agent_roster::life')
ordered(life,'roster_required_=roster_required_||supported','roster_=','roster_->complete','npc_life_.observe','AgentLife::retired','LifePhase::retired')
ordered(life,'const auto retire','!current_life','retire(pool_', 'retire(deaths_', 'retire(corpses_')
update=view[view.index('void update(const Endpoint& peer'):view.index('std::uint64_t main_pass_submissions')]
ordered(update,'peer.native_agent_roster_supported(verified)','peer.native_agent_roster_view(verified)','observe_lifecycle(','render_schedule_.frame(Device.dwFrame)','for(const auto lane:order)','update_living(')
for call in ('update_host(','update_companions(','update_corpses(','update_deaths('): assert call in update
assert 'current_life(r.id,LifePhase::living)' in view[view.index('void update_living('):view.index('bool present_camera_basis(')]
# Host, own actor and companion identity domains do not enter the NPC census.
assert 'current_life' not in view[view.index('void update_host('):view.index('void update_corpses(')]
for name,phase in (('update_corpses','corpse'),('update_deaths','dying')):
    part=view[view.index('void '+name+'('):]
    ordered(part,'current_life(row.id,LifePhase::'+phase+')','std::make_unique')
assert 'current_life(id,LifePhase::living)' in view
clear=view[view.index('void clear_presentation()'):view.index('bool native_safe()')]
assert 'roster_required_' not in clear and 'roster_.reset()' not in clear
scope=view[view.index('void clear(){',view.index('class Scene final')):view.index('bool apply_camera(')]
assert 'roster_required_=false' in scope and 'roster_.reset()' in scope
assert 'OV12 complete/incomplete' in test
print('SCENE_AUTHORITATIVE_ROSTER_SOURCE_OK complete fresh host membership gates native living/death/corpse; no sparse fallback after negotiation, no separate A-Life')
