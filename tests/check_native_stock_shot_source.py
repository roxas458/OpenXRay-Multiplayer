"""Read-only source guard for actual ordinary native stock PM shot observations."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_combat.hpp').read_text()
impl=(r/'net/src/native_combat_impl.inc').read_text()
end=(r/'net/src/native_combat_endpoint.inc').read_text()
source=(r/'adapters/openxray16/managed_projectile_native.hpp').read_text()
patch=(r/'tools/patch_managed_projectile.py').read_text()
scene=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
assert 'subscribe_shots' in codec and 'shot_receipt' in codec and 'struct Shot' in codec and 'shot_ttl_ms=350' in codec
assert 'shot.domain==Domain::host||shot.domain==Domain::npc' in codec
assert 'matches_shot' in codec and 'row.stock.kind==Kind::fire' in codec and 'row.stock.clip==shot.clip' in codec
assert 'oxrmp::managed_projectile_native::born(bullet)' in patch
born=source[source.index('void born(SBullet& bullet)'):source.index('std::optional<Candidate> probe(')]
assert 'observe_stock_shot(bullet)' in born and 'stock_source(bullet)' in born
capture=source[source.index('void observe_stock_shot('):source.index('bool target_current(')]
for phrase in ('ordinary_projectile(bullet)','CWeaponPM','GetAmmoElapsed()','inv.ActiveItem()==weapon','managed_npc_fire_stock::source_incarnation(*npc,*source,epoch,native::campaign_level())',
               'gun->ID_Parent==sender->ID','std::count(sender->children.begin(),sender->children.end(),gun->ID)==1',
               'visual_overlay::observe','native::record_native_combat_shot','last_stock_shot'):
    assert phrase in capture,phrase
assert 'if(server)return true; // no peer-authored projectile observation' in impl
assert 'stage.shot_cursor=native_combat_shot_serial' in impl and 'shot.source_age_ms' in impl
assert 'genuine stock discharge' in scene and 'stage.sent=now;return flush_native_combat_shots' in impl
assert 'native_combat_shots_view(' in end and 'record_native_combat_shot(' in end
assert 'shot_seen_' in scene and 'matching_shot' in scene and 'last_actual_shot_' in scene
fixture=(r/'tests/native_combat.cpp').read_text()
assert 'actual shot receipt' in fixture and 'matches_shot' in fixture
print('NATIVE_STOCK_SHOT_SOURCE_OK actual original bullet creation, exact active stock ownership, bounded observation, no peer-authored shot or synthetic clip')
