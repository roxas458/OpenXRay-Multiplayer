"""Static regression: actual stock paid flight contact gives only owner-aware native perception priority."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
memory=read('adapters/openxray16/managed_guest_contact_threat.hpp')
flight=read('adapters/openxray16/managed_guest_flight_contact.inc')
native=read('adapters/openxray16/managed_projectile_native.hpp')
species=read('adapters/openxray16/managed_mutant_species_native.hpp')
ai=read('adapters/openxray16/managed_ai_attention_native.hpp')
patch=read('tools/patch_managed_projectile.py')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
ordered(flight,'OXRMP_ManagedFlightAttributionCurrent(stamp)','note_paid_contact','TargetReceiver::prepare','managed_attribution_begin_flight')
assert 'mutant_species::contact_ready(*body)' in patch
assert 'phase==Phase::living&&mutant_species::scripted(*body)' in native and 'mutant_species::scripted_body_ready(*body)' in native
assert 'body.OXRMP_NoCombatCallbacks()' in species
for token in ('source.actor_birth','source.native_client','lease.body_lifetime()','target.incarnation','source.role','expires','last_serial','bootstrap::max_managed_guests','observer_action::matches(member,lease.offer())','pose.offer==lease.offer().token'):
    assert token in memory,token
assert 'set_health' not in memory and 'HitEntity' not in memory and 'EnemyMan' not in memory.split('//',1)[0]
threat=ai.split('select_monster_threat(CBaseMonster& monster)',1)[1].split('bool monster_threat(',1)[0]
ordered(threat,'managed_guest_contact_threat::current','monster.HitMemory.get_num_hits()!=1','monster.HitMemory.get_last_hit_object()','select_sensory_candidate','monster.EnemyMan.is_enemy(&guest)','ranked->provoked','with_managed_melee_member')
assert 'managed_guest_contact_threat::preferred' in threat and 'registry.managed_melee_role' in threat
# The material preference now only gets its long lifetime after the exact
# native Hitted record survived the genuine committed flight. A request,
# failed damage, expired lease or ordinary later hit cannot make this proof.
ordered(flight,'prior_hit=now->body->HitMemory.OXRMP_ManagedHitRevision()',
        'TargetReceiver::apply_flight_condition','hit_revision=observed->body->HitMemory.OXRMP_ManagedHitRevision()',
        'hit_revision-prior_hit<=2','managed_attribution_commit_flight','if(committed&&exact_hit)', 'confirm_stock_hit')
assert 'HitMemory.get_num_hits()==1&&!observed->body->HitMemory.get_last_hit_object()' in flight
assert 'HitMemory.get_last_hit_time()==Device.dwTimeGlobal' in flight
for token in ('hit_memory_ttl=std::chrono::milliseconds(50000)','found->stock_hit_revision=revision',
              'now-row->at<contact_ttl','row->lease.same(lease.body_lifetime())','row->role.same(source.role)', 'eligible_revision(*row,stock_revision,now)'):
    assert token in memory,token
assert 'state==eStateHitted_Hide||state==eStateHitted_MoveOut' in threat
assert 'state==eStateHitted_Home' not in threat and '!rest&&!hit_reaction' in threat
assert 'policy::paid_hit_reaction(was_hit,hit_reaction,hit_revision' in threat
assert 'if(was_hit&&(!paid_contact||retreat||' in threat
assert threat.count('same_hit_memory()')>=3
assert 'current.stock_hit_revision' in ai and 'owned_hit_revision(monster)!=current.stock_hit_revision' in ai

print('MANAGED_PAID_CONTACT_REACTION_SOURCE_OK')
