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
print('MANAGED_PAID_CONTACT_REACTION_SOURCE_OK')
