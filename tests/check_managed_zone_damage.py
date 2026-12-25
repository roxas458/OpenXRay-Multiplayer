"""Exact stock zone phase/contact condition bridge; no radiation/psy/fake HP."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
stock=Path(sys.argv[1])/'src/xrGame' if len(sys.argv)>1 else root/'engines/openxray16/src/xrGame'
zone=(stock/'MosquitoBald.cpp').read_text(encoding='utf-8-sig')
assert 'Power(dist > 0.f ? dist : 0.f, Radius())' in zone and 'CreateHit(pGameObject->ID(), ID(), hit_dir, power, 0,' in zone
assert 'AffectObjects();' in (stock/'CustomZone.cpp').read_text(encoding='utf-8-sig')
condition=(root/'adapters/openxray16/managed_zone_damage_native.inc').read_text()+'\n'+(root/'adapters/openxray16/managed_zone_damage_native.hpp').read_text()
provider=(root/'adapters/openxray16/managed_zone_registry.inc').read_text()
frame=(root/'adapters/openxray16/native_guest_managed_frame.inc').read_text()
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
queue=(root/'adapters/openxray16/managed_zone_damage.hpp').read_text()
def ordered(source,*seams):
    at=0
    for seam in seams: at=source.index(seam,at)+len(seam)
for kind in ('eHitTypeBurn','eHitTypeLightBurn','eHitTypeChemicalBurn','eHitTypeShock'):
    assert kind in condition
assert 'eHitTypeRadiation' not in condition and 'eHitTypeTelepatic' not in condition
ordered(condition,'OXRMP_ZoneDamageReady(', 'OXRMP_ApplyZoneDamage(', 'CDamageManager::HitScale(', 'hit.add_wound=false', 'CEntityCondition::ConditionHit(', 'OXRMP_CommitHealthPowerDeltas()', 'OXRMP_ClampHealthPower()')
ordered(provider,'managed_damage_owner(', 'prepare_zone_damage(', 'GetHitType()', 'OXRMP_ManagedBlowout(Device.dwFrame,pulse)', 'host_world_row(', 'zones.push(')
assert 'eZoneStateBlowout' in provider and 'CMosquitoBald' in provider and 'm_owner_id!=u32(-1)' in provider
assert 'order' in queue and 'serial<=last_' in queue
ordered(frame,'consume_managed_damage(', 'apply_static_impact(', 'native_life.observe(', 'managed_medkit_step(', 'controller.observe(')
assert 'advanced&&p.actor_->g_Alive()&&!p.apply_static_impact(' in frame # lethal old pulse cannot lose its terminal vote to later solver read
assert 'zones.pending()' in registry[registry.index('bool managed_checkpoint_clear()'):registry.index('bool close_managed(bool boundary)')]
print('managed stock zone HP/power and exact native source, ordered receipts before terminal/medkit/pose')
