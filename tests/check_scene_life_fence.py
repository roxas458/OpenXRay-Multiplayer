"""Read-only regression for the real, renderer-owned guest NPC life boundary."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
track=(r/'core/include/oxrmp/scene_motion.hpp').read_text()
view=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
fixture=(r/'tests/npc_scene_lifetime.cpp').read_text()
def ordered(text,*needles):
    at=-1
    for needle in needles:
        at=text.index(needle,at+1)
fence=track[track.index('class LifeFence'):track.index('// Avoid projecting')]
assert 'std::array<Slot,max_campaign_agents>' in fence
ordered(fence,'bool observe(','campaign_agent_slot(id)','id<slot.id','id==slot.id&&phase<slot.phase','slot={id,phase}')
assert 'slot.id==id&&slot.phase==phase' in fence
assert 'retired' in fence and 'Clock' not in fence
assert 'recently_dead_' not in view and 'suppress_npcs_until_' not in view
capture=view[view.index('void observe_lifecycle('):view.index('void update_host(')]
for domain in ('rows->rows','combat->rows','actions->rows','corpses->rows'):
    assert domain in capture
assert 'native_combat::Domain::npc' in capture and 'if(row.id)' in capture
ordered(capture,'observe_lifecycle(','npc_life_.observe','retire(pool_,','retire(deaths_,','retire(corpses_,')
update=view[view.index('void update(const Endpoint& peer'):view.index('std::uint64_t main_pass_submissions')]
ordered(update,'peer.npc_scene_presentation(verified)','peer.corpse_scene_view(verified)','native_combat::timed_deaths(combat)','observe_lifecycle(','render_schedule_.frame(Device.dwFrame)','for(const auto lane:order)','update_living(')
for call in ('update_host(','update_companions(','update_corpses(','update_deaths('): assert call in update
living=view[view.index('void update_living('):view.index('bool present_camera_basis(')]
ordered(living,'current_life(r.id,LifePhase::living)','std::make_unique<Mesh>')
for name,phase in (('update_corpses','corpse'),('update_deaths','dying')):
    part=view[view.index('void '+name+'('):]
    ordered(part,'current_life(row.id,LifePhase::'+phase+')','std::make_unique')
assert 'current_life(id,LifePhase::living)' in view
clear=view[view.index('void clear_presentation()'):view.index('bool native_safe()')]
assert 'npc_life_' not in clear
scope=view[view.index('void clear(){',view.index('class Scene final')):view.index('bool apply_camera(')]
assert 'npc_life_={}' in scope
assert 'withdraw_view()' in view and 'link_.same(live)' in view
assert 'Lifetime order, not transport arrival order' in fixture
assert 'recycled' in fixture and 'LifePhase::retired' in fixture
print('SCENE_LIFE_FENCE_SOURCE_OK monotone native NPC incarnation/terminal phase across living/death/corpse, no resurrection or duplicate stock mesh')
