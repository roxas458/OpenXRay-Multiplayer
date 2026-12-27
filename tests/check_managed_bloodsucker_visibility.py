#!/usr/bin/env python3
"""Read-only original bloodsucker visibility fallback for exact actual guests."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
from patch_managed_ai_attention import edits
p=engine/'src/xrGame/ai/monsters/bloodsucker/bloodsucker.cpp'
original=p.read_text(encoding='utf-8-sig');overlay=edits(engine,{})[p].decode('utf-8-sig').replace('\r\n','\n')
def read(name):return (root/name).read_text()
def ordered(s,*tokens):
    n=0
    for token in tokens:n=s.index(token,n)+len(token)
stock=original[original.index('void CAI_Bloodsucker::update_invisibility()'):original.index('void CAI_Bloodsucker::UpdateCL()')]
actual=overlay[overlay.index('void CAI_Bloodsucker::update_invisibility()'):overlay.index('void CAI_Bloodsucker::UpdateCL()')]
# Entire actual ordinary target/death/runaway path unchanged. Only the exact
# final fallback with no ordinary enemy receives a verified private distance.
stock_prefix=stock[:stock.rindex('    else\n    {')]
assert actual.startswith(stock_prefix)
ordered(actual,'!g_Alive()','default_runaway_invisible_time / 6','default_runaway_invisible_time)','EnemyMan.get_enemy()','dist2enemy <= get_full_visibility_radius()','dist2enemy <= get_partial_visibility_radius()','m_force_visibility_state==unset&&m_vis_state==0','bloodsucker_visibility_distance(*this,oxrmp_distance)','get_full_visibility_radius(),partial=get_partial_visibility_radius()','std::isfinite(full)&&std::isfinite(partial)','if(oxrmp_distance<=full)set_visibility_state(full_visibility)','else if(oxrmp_distance<=partial)set_visibility_state(partial_visibility)','else set_visibility_state(no_visibility)','return;','set_visibility_state(full_visibility);')
setter=original[original.index('void CAI_Bloodsucker::set_visibility_state('):original.index('void CAI_Bloodsucker::force_visibility_state(')]
ordered(setter,'m_force_visibility_state != unset','m_visibility_state == new_state','get_visibility_state_change_min_delay()','m_visibility_state = new_state','stop_invisible_predator()','start_invisible_predator()','eChangeVisibility')
assert setter in overlay # original stock model transition/delay remains unchanged
predator=original[original.index('void CAI_Bloodsucker::predator_start()'):original.index('void CAI_Bloodsucker::predator_freeze()')]
ordered(predator,'cNameVisual_set(m_visual_predator)','CParticlesPlayer::StartParticles','sound().play(CAI_Bloodsucker::eChangeVisibility)','cNameVisual_set(m_visual_default.c_str())')
ai=read('adapters/openxray16/managed_ai_attention_native.hpp')
sel=ai[ai.index('bool bloodsucker_visibility_distance('):ai.index('bool monster_notice(')]
ordered(sel,'sensory_near(blood)','typeid(blood)!=typeid(CAI_Bloodsucker)','blood.GetScriptControl()','blood.is_controlling()','blood.is_drag_anim_jump()','blood.is_collision_off()','typeid(*blood.StateMan)!=typeid(CStateManagerBloodsucker)','blood.EnemyMan.get_enemy()','blood.memory().enemy().selected()','blood.control().is_captured_pure()','eStateRest_Idle','HostAgentSource::bind','host->owns(blood,false)','script_pair(blood,cls,"CAI_Bloodsucker","se_monster.se_monster","bloodsucker_s")','body->PhysicsRefObject()!=&blood','body->RestrictionType()!=rtMonsterMedium','canonical_incarnation(blood,false,*host,epoch)','select_sensory_candidate(blood','exact_frame_body(guest,entity,pose,solved,frame)','managed_relation::monster_matches(guest,*relation)','blood.EnemyMan.is_enemy(&guest)','direct_guest_view(blood,guest','ranked->rank.squared=double(blood.Position().distance_to_sqr(guest.Position()))','origin()!=birth','blood.Position().distance_to(selected->point)','distance=actual;return true')
for forbidden in ('!blood.getVisible()', 'blood.can_be_seen()', 'set_visibility_state(', 'setVisible(', 'cNameVisual_set(', 'EnemyMan.add_enemy','EnemyMemory.add_enemy','Actor()->','GE_HIT'):
    assert forbidden not in sel,forbidden
# Current canonical scene carries the actual stock partial predator model;
# no-visibility removes only the model, not the living ALife census row.
scan=read('adapters/openxray16/campaign_native.hpp')
ordered(scan,'bool visible_model(CGameObject& obj)','blood->OXRMP_StockModelVisible()','if(shared)roster.emplace_back(a.id,a.life)','&&visible_model(*obj)','obj->cNameVisual()','npc_scene::model(name.c_str())','models.emplace(a.id,id)','publish_checkpoint_native_scene(complete&&published,models')
assert 'OXRMP_StockModelVisible() const noexcept { return m_visibility_state != no_visibility; }' in read('tools/patch_openxray.py')
assert 's.compare(0,9,"monsters\\\\")!=0' in read('core/include/oxrmp/npc_scene.hpp')
print('MANAGED_BLOODSUCKER_VISIBILITY_SOURCE_OK original stock predator model/no model and delay with independent exact guest distance')
