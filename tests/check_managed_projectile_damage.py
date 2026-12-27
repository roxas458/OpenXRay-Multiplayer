"""The owned projectile lane must use actual stock condition/bone math, not guessed HP."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
stock=Path(sys.argv[1])/'src/xrGame' if len(sys.argv)>1 else root/'engines/openxray16/src/xrGame'
assert 'pHDS->aim_bullet = false;' in (stock/'Actor.cpp').read_text(encoding='utf-8-sig')
assert 'CDamageManager::HitScale(' in (stock/'entity_alive.cpp').read_text(encoding='utf-8-sig')
assert 'm_fHealthLost = hit_power * m_fHealthHitPart * m_fHitBoneScale;' in (stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig')
assert 'case ALife::eHitTypeFireWound:' in (stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig')
condition=(root/'adapters/openxray16/managed_projectile_native.inc').read_text()
provider=(root/'adapters/openxray16/managed_projectile_registry.inc').read_text()
frame=(root/'adapters/openxray16/native_guest_managed_frame.inc').read_text()
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
queue=(root/'adapters/openxray16/managed_projectile.hpp').read_text()
def ordered(source,*seams):
    at=0
    for seam in seams: at=source.index(seam,at)+len(seam)
ordered(condition,'damage_recipe(', 'CDamageManager::reload(', 'CDamageManager::HitScale(', 'OXRMP_ApplyProjectileDamage(')
ordered(condition,'CActorCondition::OXRMP_ApplyProjectileDamage(', 'OXRMP_ProjectileDamageReady(owner,durable_wounds,melee,outfit)', 'CDamageManager::HitScale(', 'hit.add_wound=add_wound', 'CEntityCondition::ConditionHit(', 'OXRMP_CommitHealthPowerDeltas()', 'OXRMP_ClampHealthPower()')
assert 'ALife::eHitTypeFireWound' in condition and 'm_fBoostFireWoundImmunity==0.f' in condition
assert 'owner==m_object&&owner!=g_actor&&owner->g_Alive()' in condition
assert 'GetHitImmunity(ALife::eHitTypeFireWound)' in condition and 'prepare_damage_difficulty(' in condition
assert 'v<(i==1?-1000.f:0.f)' in condition and 'integer< -1000' in condition # stock signed middle marker is not a negative HP scale
# The actual stock data loader uses string32 extraction BEFORE trimming.
# Full recipe length alone does not establish each individual field fits.
assert 'string32 buffer;' in (stock/'damage_manager.cpp').read_text(encoding='utf-8-sig')
assert '_CopyVal(ptr, dst, separator)' in (stock.parent/'xrCore/xr_trims.cpp').read_text(encoding='utf-8-sig')
ordered(condition,'damage_fields(', 'damage_columns_fit(raw,sizeof(string32))','_GetItemCount(raw)','std::strtof(')
assert 'width>=stock_capacity' in queue and "find(',',begin)" in queue
ordered(provider,'verified_managed_motion_scope(', 'acknowledged_motion(', 'prepare_projectile_damage(', 'managed_npc_fire_stock::receiver_weapon_source(*npc,*weapon,*source)', 'projectiles.push(')
assert 'Level().Objects.net_Find(' in provider and 'weapon->H_Parent()' in provider and 'LL_GetData(' in provider
assert 'hit.durable_wounds=r->managed->wound_known' in provider
ordered(provider,'if(r->managed->wound_known){','profile_wounds(*r)','actual->has_value()','damage_wound_owner()','complete_supply_scene(*r)')
assert 'hit.durable_wounds!=wound_clock_bound_' in condition
assert 'if(!owner->g_Alive())return true;' in condition and 'if(!durable_wounds)return true;' in condition
assert 'actual->GetBoneNum()!=bone' in condition
consume=(root/'adapters/openxray16/managed_zone_registry.inc').read_text()
ordered(consume,'hit.durable_wounds!=m.wound_known','p.damage_wound_owner()','p.apply_projectile_damage(hit)','m.wound_capture_fault=true;')
assert 'const bool add_wound=durable_wounds&&(!armor||armor->adds_wound)&&wound_power*.5f>0.f;' in condition
assert 'melee?ALife::eHitTypeWound:ALife::eHitTypeFireWound' in condition and 'melee&&(!durable_wounds||ap!=0.f||m_fBoostWoundImmunity!=0.f)' in condition
assert 'hit.melee&&hit.bone!=k->LL_GetBoneRoot()' in condition and 'actual->TypeSize(type)' in condition
assert 'm.melee.take(m.applied_step,step)' in consume and 'hit.melee!=take_melee' in consume and 'r->managed->melee.pending()' in registry
# A successfully accepted native hit cannot become "nothing" just
# because the next independent role ACK is transiently absent. Actual
# death still wins first; an unresolved effect must retain old checkpoint.
assert 'm.projectiles.clear();m.melee.clear();m.zones.clear();' not in frame
ordered(frame,'if(!after_alive)return terminal_ack(after)','if(!exact_ack)','damage_armed=false','if(advanced&&(m.projectiles.pending()||m.melee.pending()||m.zones.pending()||m.controller.zone_pull_pending()))return fault()','apply_static_impact(current_step,current_step,false)')
assert 'if(!eligible)return false;' in consume
retirement=frame[frame.index('bool close_managed_participant('):]
ordered(retirement,'sample_managed_life(&r,r.lease,r.member,step)','if(m.projectiles.pending()||m.melee.pending()||m.zones.pending()||m.controller.zone_pull_pending())','m.wound_capture_fault=true','managed_condition_fault(','m.closing=true','retire_ruck(r)')
assert 'record_managed_melee' in registry

stock_entity=(stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig')
assert 'if (bAddWound && GetHealth() > 0)' in stock_entity
assert 'return AddWound(hit_power * m_fWoundBoneScale, pHDS->hit_type, pHDS->boneID)' in stock_entity
assert 'pWound->AddHit(hit_power * ::Random.randF' in stock_entity
assert 'std::array<Impact,capacity>' in queue and 'serial<=last_' in queue
ordered(frame,'auto confirmed=','r->actor->set_health(0.f)','party_rollback::managed_death(edge)','consume_managed_damage(', 'native_life.observe(', 'return confirmed(*edge)', 'managed_medkit_step(', 'controller.observe(')
assert 'projectiles.pending()' in registry[registry.index('bool managed_checkpoint_clear()'):registry.index('bool close_managed(bool boundary)')]
for secret in ('->Hit(', '->Die(', 'SetfHealth(', 'g_actor->Set', 'u_EventSend(', 'GE_HIT', 'UpdateCondition('):
    assert all(secret not in '\n'.join(line.split('//',1)[0] for line in src.splitlines()) for src in (condition,provider))
# The scoped armor lane must execute original ConditionHit once on RAW
# source power (not apply the previewed protection twice). The sealed owner
# wear proof is consumed only after exact real stock armor/immunity/bone
# result and actual full native bag readback, not before.
assert 'hit_power = HitOutfitEffect(hit_power_org, pHDS->hit_type, pHDS->boneID, pHDS->armor_piercing, bAddWound)' in stock_entity
assert 'new_hit_power = pOutfit->HitThroughArmor(hit_power, element, ap, add_wound, hit_type);' in stock_entity
armor_condition=condition[condition.index('bool CActorCondition::OXRMP_ApplyProjectileDamage('):]
ordered(armor_condition,'const auto* outfit=armor?armor->outfit:nullptr','OXRMP_ProjectileDamageReady(owner,durable_wounds,melee,outfit)',
        'OXRMP_CaptureWounds(owner,outfit)','const float effective=(armor?armor->effective:power)*immunity',
        'const float wound_power=effective*wound','const bool add_wound=durable_wounds&&(!armor||armor->adds_wound)',
        'SHit hit(power,actual_direction,nullptr,bone','hit.add_wound=add_wound','if(attempted)*attempted=true',
        'CEntityCondition::ConditionHit(&hit)','m_fHealthLost==expected_hp&&m_fDeltaHealth==-expected_hp',
        'm_fDeltaPower==-expected_power','OXRMP_CommitHealthPowerDeltas()','if(!stock_armor_result',
        'if(!owner->g_Alive())return true;','OXRMP_CaptureWounds(owner,outfit)','wound_follows(*before,*after')
assert armor_condition.count('CEntityCondition::ConditionHit(&hit)')==1
assert 'owner->GetOutfit()==armor&&(armor?durable_wounds:!owner->inventory().ItemFromSlot(OUTFIT_SLOT))' in condition
ordered(consume,'hit.durable_wounds!=m.wound_known','p.actor_->GetOutfit()?!apply_worn_projectile(r,hit,step)','p.apply_projectile_damage(hit)')
# The public condition clock/other damage receivers still use the default
# no-armor guard. Nothing exposes a worn gameplay profile or equipment key.
policy=(root/'adapters/openxray16/pending_inventory_activation.hpp').read_text()
assert 'state.outfit||(state.detector&&state.hand)' in policy
wound=(root/'adapters/openxray16/managed_wound_native.inc').read_text()
assert 'owner->GetOutfit()!=armor||(!armor&&owner->inventory().ItemFromSlot(OUTFIT_SLOT))' in wound
assert 'OXRMP_TickWounds(actor_,seconds,restore->bleeding,restore->hp,metabolism_clock_bound_,psy_clock_bound_,restore->radiation,armor,medusa?medusa->due:0.f,worn_paid,worn_rad_paid,worn_belt_consumable_paid)' in wound
print('managed projectile stock HP, exact owner/ACK/native bone+sender, one-shot wear+full private bag receipt for worn FireWound and exact native melee Wound, no live wearable admission')
