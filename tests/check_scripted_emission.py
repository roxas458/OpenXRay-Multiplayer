#!/usr/bin/env python3
"""Read-only source regression for the opt-in actual local scripted emission pulse."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
pin=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def read(path):return (root/path).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    p=[s.index(x) for x in tokens];assert p==sorted(p),tokens
stock=(pin/'src/xrGame/script_game_object.cpp').read_text(encoding='utf-8-sig')
condition=(pin/'src/xrGame/EntityCondition.cpp').read_text(encoding='utf-8-sig')
assert 'CScriptGameObject::SetHealth, CEntityAlive, conditions().ChangeHealth' in stock
assert '#define MIN_HEALTH -0.01f' in condition
ordered(condition,'void CEntityCondition::ChangeHealth','m_fDeltaHealth += (CanBeHarmed() || (value > 0))','if (Device.fTimeGlobal > m_fInvulnerableTime)','curr_health > m_fKillHitTreshold','SetHealth(m_fLastChanceHealth)','m_fInvulnerableTime = Device.fTimeGlobal + m_fInvulnerableTimeDelta','m_fPower += m_fDeltaPower','clamp(l_health, MIN_HEALTH, max_health())')
source=read('adapters/openxray16/managed_shelter_native.hpp');pulse=source[source.index('inline int scripted_emission_health_pulse('):source.index('inline void refresh_owner_frame()')]
assert 'native::is_host()' in pulse and 'native::shared_campaign()' in pulse and 'g_actor->ID()!=0' in pulse
ordered(pulse,'env.bWFX','environment_native::read_shelter_target()','source.guide.phase!=ShelterPhase::target','se::Pulse pulse','auto source_current','se::ledger().replay(pulse)','visit_single_managed_party','target->inside(point)','if(!current||!lease||!observed||!step||!source_current())','native_guest_host_runtime::apply_scripted_emission')
assert 'env.CurrentWeather!=weather' in pulse and 'env.wfx_time!=remaining' in pulse and 'checked.target==target&&checked.guide==source.guide&&owned(*target)' in pulse
assert '*pos!=pose.body.position' in pulse and 'scene' in pulse and 'native::ground_generation()!=pulse.world.generation' in pulse
assert 'GetfHealth()' not in pulse and 'story->Position()' not in pulse and 'ChangeHealth(' not in pulse # source never derives effects from host HP/position
registry=read('adapters/openxray16/native_guest_registry.hpp')
body=registry[registry.index('managed_scripted_emission::Result apply_scripted_emission('):registry.index('bool managed_projectile_ready(')]
ordered(body,'scope_.session','ledger.replay(pulse)','visit_single_managed_party','const auto h=handle(*row)','managed_damage_owner','projectiles.pending()','zones.pending()','if(sheltered)','ledger.sheltered(pulse)','sample_managed_life','const auto before=managed_medkit_inventory','apply_scripted_emission(pulse.loss,hp)','const auto prior=guest_motion::living_health(hp.before)','r->actor->set_health(hp.after)','const auto actual=managed_medkit_inventory','sample_managed_life(r,lease,member,step)||r->actor->get_health()!=0.f','ledger.applied(pulse,hp)')
assert 'const auto before=managed_medkit_inventory(*r);if(!before||(psy&&(!before->psy_health_bits||!before->metabolism||!before->wounds))' in body and 'if(!source_current()||!ledger.begin(pulse))' in body
assert 'ledger.fault(pulse);party_rollback::managed_emission_fault' in body and 'party_rollback::recovery_required()' in body
assert 'typed_stock_quest::native::transaction_active()' in body and 'pending_inventory::managed_world_drop_blocked()' in body and 'medkit.active()' in body
assert 'r->participant->actor_->g_Alive()' in body and '*actual==want' in body
assert not any(x in body for x in ('GE_HIT','GameID()=','Actor()->','->Die(','SetTaskState(','SetHealth('))
provider=read('adapters/openxray16/managed_scripted_emission_native.inc')
ordered(provider[provider.index('bool CActorCondition::OXRMP_CommitScriptedEmission('):provider.index('bool CActorCondition::OXRMP_CommitScriptedTelepatic(')],'OXRMP_CommitScriptedEmission(CActor* owner','OXRMP_ScriptedEmissionReady(owner,durable_wounds)','se::expected','before=GetHealth()','ChangeHealth(-loss)','OXRMP_CommitHealthPowerDeltas()','OXRMP_ClampHealthPower()','after=GetHealth()','checked->after','GetPower()==old_power')
assert 'OXRMP_ProjectileDamageReady(owner,durable_wounds,false,armor)' in provider and 'prepare_damage_difficulty()' in provider
assert '->Die(' not in provider and '->Hit(' not in provider and 'SetHealth(' not in provider
recovery=read('adapters/openxray16/party_rollback_runtime.inc');fault=recovery[recovery.index('void managed_emission_fault('):recovery.index('// Called only by the checked stock writer')]
assert 'r.managed_revoke=r.managed_frozen=true' in fault and 'r.managed_schedule=false' in fault
assert 'native::ground_generation()!=world' in fault and 'managed_death(' not in fault
assert 'if(managed_scripted_emission::ledger().busy()||managed_scripted_emission::psychic_ledger().busy()||managed_scripted_emission::first_wave_ledger().busy())return true;' in recovery
frame=read('adapters/openxray16/native_guest_managed_frame.inc');assert 'if(!before_alive)return terminal_ack(before)' in frame and 'party_rollback::managed_death(edge)' in frame
ledger=read('adapters/openxray16/managed_scripted_emission.hpp')
assert 'p.serial<last_->serial' in ledger and 'p.same_event(*last_)?result_' in ledger and 'result_==Result::recovery' in ledger
# Source transport is exact at pulse admission, but transport rotation alone
# cannot reset the native high water. Real scene birth or successful ALife
# load/new game is the only newer history.
assert 'p.world.same_history(last_->world)' in ledger and 'p.world.newer_history(last_->world)' in ledger
assert 'scene>=b.scene&&load>=b.load&&(scene>b.scene||load>b.load)' in ledger
assert 'p.world.transport_current(last_->world)' in ledger
# An actual attempted effect can fault after the old transport/ground gate
# closes. Runtime::managed_frozen is link-scoped; the native ledger's failed
# load serial must independently guard all shared persistence and recovery.
assert 'std::atomic<std::uint64_t> fault_load_' in ledger and 'std::atomic<bool> busy_' in ledger
ordered(ledger[ledger.index('void fault('):], 'fault_load_.store(p.world.load', 'busy_.store(false,std::memory_order_release)')
ordered(ledger,'bool faulted_history(', 'if(!p.world.same_history(last_->world))', 'faulted_history(p.world.load)', 'void fault(', 'fault_load_.store(p.world.load', 'inline bool checkpoint_faulted()')
assert 'return fault&&(!load||load<=fault);' in ledger
assert 'ledger().faulted_history(load)||psychic_ledger().faulted_history(load)||first_wave_ledger().faulted_history(load)' in ledger
host_context=recovery[recovery.index('host_save_baseline::Context host_context(bool live_read=false)'):recovery.index('void command(')]
write_guard=recovery[recovery.index('static bool native_checkpoint_inputs_blocked('):recovery.index('bool native_custody_clear()')]
required=recovery[recovery.index('bool recovery_required() noexcept'):recovery.index('bool blocks_travel()')]
assert 'managed_scripted_emission::checkpoint_faulted()' in host_context
ordered(write_guard,'managed_scripted_emission::ledger().busy()||managed_scripted_emission::psychic_ledger().busy()', 'menu_session::wants_campaign()&&managed_scripted_emission::checkpoint_faulted()', 'native_guest_host_runtime::checkpoint_clear()')
assert 'managed_scripted_emission::checkpoint_faulted()' in required
owner_tick=recovery[recovery.index('void tick(){'):]
ordered(owner_tick,'if(native::is_host()&&managed_scripted_emission::checkpoint_faulted()&&!r.managed_frozen)', 'r.managed_frozen=r.managed_revoke=true', 'if(r.managed_revoke)')

assert 'private_route_native::scene_serial(scene),se::native_load_serial()' in pulse
assert 'private_route_native::scene_serial(scene)!=pulse.world.scene||se::native_load_serial()!=pulse.world.load' in pulse
history=recovery[recovery.index('void managed_emission_native_history_loaded() noexcept'):recovery.index('void managed_emission_fault(')]
assert history.index('managed_scripted_emission::native_load_completed();')<history.index('managed_clock_change::reset_stock_world();')
assert 'void loaded(const char* slot,const party_disk::Pinned& bytes,bool matched) noexcept {\n    using namespace impl;\n    managed_emission_native_history_loaded();' in recovery
new_game=(pin/'src/xrGame/alife_update_manager.cpp').read_text(encoding='utf-8-sig')
assert new_game.count('Msg("* New game is successfully created!");')==1
assert 'Msg("* New game is successfully created!");\\n    oxrmp::party_rollback::managed_emission_native_history_loaded();' in read('tools/patch_transfer_preview.py')
assert 'if(replay(p))return false;' in ledger and 'result_=Result::sheltered' in ledger and 'result_=Result::applied' in ledger
patch=read('tools/patch_openxray.py');assert 'oxrmp_emission_health_pulse' in patch and 'managed_scripted_emission_native.inc' in patch
assert 'OXRMP_CommitScriptedEmission' in read('tools/patch_host_body.py')
assert 'return managed_shelter_native::scripted_emission_health_pulse' in read('adapters/openxray16/runtime_impl.hpp')
helper=read('modding/oxrmp_party_conditions.script')
assert 'level.oxrmp_emission_health_pulse(restrictor_id, serial, loss)' in helper and 'return nil, "recovery"' in helper
assert 'db.actor' not in helper and 'ChangeHealth(' not in helper
print('SCRIPTED_EMISSION_SOURCE_OK actual local authored WFX/shelter pulse, stock health commit, exact participant/replay and rollback proof; no retail script activation')

# Separate exact original repeat branch, actual stock telepathic condition
# readback, not a zone pulse or direct HP approximation.
stock_hit=(pin/'src/xrGame/script_game_object2.cpp').read_text(encoding='utf-8-sig')
assert 'HS.boneID = (s16(0));' in stock_hit
stock_protection=(pin/'src/xrGame/script_game_object3.cpp').read_text(encoding='utf-8-sig')
assert 'if (!o)\n        return 0.0f;' in stock_protection
original=source[source.index('inline int original_surge_telepatic_pulse('):source.index('inline int scripted_emission_health_pulse(')]
ordered(original,'exact_original_surge_callsite(original_surge_task::repeat_native_line,original_surge_task::repeat_update_line)','installed_config_exact()','observe_original_surge_roster(manifest,0.,false',
    'sr::Guest::outside','sr::Guest::unconditional','source_current()','se::Kind::original_telepatic','Level().GetGameTime()','native_guest_host_runtime::apply_scripted_emission')
ordered(provider[provider.index('bool HostParticipant::scripted_telepatic_ready'):],'HostParticipant::scripted_telepatic_ready','psy_clock_bound_&&metabolism_clock_bound_&&wound_clock_bound_','if(!armor)return prepare_zone_damage(ALife::eHitTypeTelepatic)','armor==committed_jacket()','prepare_damage_bones(armor)','capture_metabolism(step,armor)','capture_psy(step,armor)',
    'ALife::eHitTypeTelepatic,wound_clock_bound_,metabolism_clock_bound_,psy_clock_bound_,armor,true','HostParticipant::apply_scripted_telepatic','OXRMP_CommitScriptedTelepatic(actor_,power')
tele=provider[provider.index('bool CActorCondition::OXRMP_CommitScriptedTelepatic('):]
ordered(tele,'OXRMP_ScriptedEmissionReady','OXRMP_ZoneDamageReady(owner,ALife::eHitTypeTelepatic','before=GetHealth()','!GodMode()&&!OXRMP_ApplyZoneDamage',
    'Fvector().set(0.f,0.f,1.f)','durable_wounds,durable_metabolism,durable_psy,false,1,true,first_wave,armor,attempted','after=GetHealth()')
native_receiver=read('adapters/openxray16/managed_zone_damage_native.inc')
assert 'scripted_emission_ready(committed_jacket())' in provider
assert 'armor&&(first_wave||!attempted||!armor->outfit||!armor->adds_wound)' in provider
assert 'scripted_telepatic&&(type!=ALife::eHitTypeTelepatic||field||secondary||count!=1' in native_receiver
assert 'm_fBoostTelepaticProtection==0.f&&m_fBoostTelepaticImmunity==0.f' in native_receiver
assert 'first_wave?se::first_wave_ledger():(psy?se::psychic_ledger():se::ledger())' in body and 'psy?(!r->managed->psy_known||!r->managed->metabolism_known||!r->managed->wound_known' in body
assert 'want.metabolism->power_bits=actual->metabolism->power_bits;want.psy_health_bits=actual->psy_health_bits' in body
assert 'p.stock_game<=last_->stock_game' in ledger and 'inline Ledger& psychic_ledger()' in ledger and 'inline Ledger& first_wave_ledger()' in ledger
print('ORIGINAL_REPEAT_SURGE_CONDITION_SOURCE_OK exact V6 independent no-protection native stock psyche/HP/power; separate original pulse ledger and full bag/terminal recovery checks')
