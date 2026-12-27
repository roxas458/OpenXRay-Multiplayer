"""Current managed role must use a real stock CMedkit and own condition, not peer HP."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=engine/'src/xrGame'
assert 'SMedicineInfluenceValues V;' in (stock/'eatable_item.cpp').read_text(encoding='utf-8-sig')
assert 'V.Load(m_physic_item->cNameSect())' in (stock/'eatable_item.cpp').read_text(encoding='utf-8-sig')
assert 'B.Load(m_physic_item->cNameSect(), (EBoostParams)i)' in (stock/'eatable_item.cpp').read_text(encoding='utf-8-sig')
assert 'ChangeHealth(V.fHealth);' in (stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig')
assert 'm_fDeltaTime * m_change_v.m_fV_HealthRestore' in (stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig')
assert 'fBoostTime -= m_fDeltaTime / (IsGameTypeSingle() ? Level().GetGameTimeFactor() : 1.0f)' in (stock/'ActorCondition.cpp').read_text(encoding='utf-8-sig')
provider=(root/'adapters/openxray16/managed_medkit_registry.inc').read_text()
condition=(root/'adapters/openxray16/managed_medkit_native.inc').read_text()
recipe=(root/'adapters/openxray16/managed_medkit_native.hpp').read_text()
frame=(root/'adapters/openxray16/native_guest_managed_frame.inc').read_text()
def ordered(source,*seams):
    at=0
    for seam in seams: at=source.index(seam,at)+len(seam)
ordered(provider,'verified_managed_motion_scope(', 'acknowledged_motion(', 'medkit_request.emplace(accepted)', 'verified_managed_controller_scope(', 'debit_plan(', 'recipe(', 'commit_debit(', 'apply_managed_medkit_health(')
assert 'complete_supply_scene(' in provider and 'native_solved_body_published(lease)' in provider
assert provider.count('endpoint_.handle_native_guest_action(')==3 # worn-only, independent and original sole-guest native dispatch
ordered(provider,'poll_managed_world_drop(', 'complete_native_guest_action(lease,outcome)', 'managed_world_drop_blocked()', 'endpoint_.handle_native_guest_action(', 'begin_managed_world_drop(')
assert 'row->managed->drop_pending=outcome.status==na::Status::pending' in provider
ordered(recipe,'SMedicineInfluenceValues', '.Load(', 'SBooster', '.Load(')
ordered(condition,'CActorCondition::OXRMP_CommitMedkitHealth(', 'OXRMP_MedkitCondition(', 'ChangeHealth(', 'OXRMP_CommitHealthPowerDeltas()', 'OXRMP_ClampHealthPower()')
assert 'owner!=g_actor' in condition and 'owner->g_Alive()' in condition
assert 'request().verb' in provider and 'request().ack' in provider and 'accepted.live(' in provider
assert '.advance(' in provider and 'GetGameTime()' in provider and 'GetGameTimeFactor()' in provider
assert 'live->participant->medkit_condition(true)' in provider and 'apply_managed_medkit_health(*delta,true)' in provider
assert '!r.participant->medkit_condition()' in provider and 'continuation&&wound_clock_bound_' in condition
wound=(root/'adapters/openxray16/managed_wound_native.inc').read_text()
clock=(root/'adapters/openxray16/managed_medkit.hpp').read_text()
stock_condition=(stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig')
stock_actor_condition=(stock/'ActorCondition.cpp').read_text(encoding='utf-8-sig')
assert 'ChangeBleeding(V.fWoundsHeal)' in stock_condition
assert 'void CActorCondition::BoostBleedingRestore(const float value) { m_change_v.m_fV_WoundIncarnation += value; }' in stock_actor_condition
assert 'void CActorCondition::BoostHpRestore(const float value) { m_change_v.m_fV_HealthRestore += value; }' in stock_actor_condition
ordered(stock_actor_condition,'UpdateBoosters();\n\n    inherited::UpdateCondition();','void CActorCondition::UpdateBoosters()','it->second.fBoostTime -= m_fDeltaTime /','if (it->second.fBoostTime <= 0.0f)','DisableBoostParameters(it->second)')
assert 'values.fWoundsHeal' in recipe and 'eBoostBleedingRestore' in recipe and 'result.bleeding_rate=booster.fBoostValue' in recipe
# Stock creates a medicine process even if every direct influence is zero.
ordered(stock_actor_condition,'bool CActorCondition::ApplyInfluence(','if (V.fTimeTotal < 0.0f)','m_curr_medicine_influence = V;','m_curr_medicine_influence.fTimeCurrent = m_curr_medicine_influence.fTimeTotal;')
assert 'values.fTimeTotal>=0&&(durable_wounds||values.fHealth!=0||values.fWoundsHeal!=0)' in recipe
ordered(provider,'recipe(*item,known,kind)','bag.commit_debit')
ordered(wound,'OXRMP_CommitMedkitWounds(','auto expected=OXRMP_CaptureWounds(owner,armor)','mw::value(word)-heal','CEntityCondition::ChangeBleeding(heal)','CEntityCondition::UpdateWounds()','OXRMP_CommitHealthPowerDeltas()','*actual==*expected')
ordered(wound,'OXRMP_TickWounds(','BoostHpRestore(health_restore)','BoostBleedingRestore(bleeding_restore)','CEntityCondition::UpdateHealth();','m_change_v.m_fV_WoundIncarnation=base','CEntityCondition::UpdateWounds();')
ordered(wound,'wound_medicine_.advance(seconds,level->GetGameTimeFactor()','OXRMP_TickWounds(actor_,seconds,restore->bleeding,restore->hp,metabolism_clock_bound_,psy_clock_bound_,restore->radiation,armor,medusa?medusa->due:0.f,worn_paid,worn_rad_paid,worn_belt_consumable_paid)')
assert 'hp_left_-=elapsed' in clock and 'bleeding_left_-=elapsed' in clock and 'const auto elapsed=game_seconds/factor;' in clock
ordered(provider,'const bool known=r.managed->wound_known','known!=before->wounds.has_value()','medkit_treatment_ready(*medicine)','bag.commit_debit','apply_medkit_treatment(*medicine)','expected.wounds=**actual','*after==expected')
assert 'if(known)r.managed->wound_capture_fault=true' in provider and '(!known&&!restore.begin(*medicine,clock))' in provider
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
assert 'r->participant->wound_medicine_.active()||r->managed->medkit_fault' in registry
assert 'm.medkit.active()||r.participant->wound_medicine_.active()||m.medkit_fault' in frame
ordered(frame,'managed_medkit_step(', 'controller.observe(', 'publish_solved_body_observation(', 'managed_action_frame(')
assert 'actor->set_health(' in provider
for secret in ('ApplyBooster(', 'UseBy(', 'UpdateCondition(', '->Die(', '->Hit(', 'SetfHealth(', 'g_actor->'):
    assert all(secret not in '\n'.join(line.split('//',1)[0] for line in src.splitlines()) for src in (provider,condition,recipe))
print('managed medkit actual stock recipe, exact paid item, private native HP and stock timed clock; no generic callbacks')
