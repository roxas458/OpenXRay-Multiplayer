"""Read-only staged OV11 one-shot contract: no enabled native discharge route."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_guest_action.hpp').read_text()
end=(r/'net/src/native_guest_action_endpoint.inc').read_text()
impl=(r/'net/src/native_guest_action_impl.inc').read_text()
registry=(r/'adapters/openxray16/managed_medkit_registry.inc').read_text()
viewer=(r/'adapters/openxray16/static_surface_native.inc').read_text()
assert 'fire_pm_cap=2048' in codec and 'subscribe_combat' in codec and 'fire_pm' in codec
assert 'combat_verb(v)?250u:1800u' in codec and 'request_ttl_ms(request_.verb)' in codec
assert 'native_discharge' in codec and 'after.weapon.rounds' in codec and 'weapon_follows' in codec
assert 'r.combat?5' in codec and 'combat?23' in codec and '!r.combat' in codec
assert '~native_guest_action::weapon_caps' in end and 'na::combat_verb(verb)' in end
assert 'if(na::combat_verb(req->verb))' in impl and 'na::Status::denied' in impl
assert 'if(req->verb==na::Verb::subscribe_combat)return true' in impl
assert 'fire_pm_cap' not in registry and 'fire_pm' not in viewer
assert 'request_ttl_ms(a.pending->verb)' in impl and 'issued_ack_copy' in impl
assert 'if(!ack||!exact_ack)' in impl and 'req->ordinal!=a.seen+1' in impl
fixture=(r/'tests/native_guest_action.cpp').read_text()
assert 'Staged fire contract' in fixture and 'native_discharge' in fixture and 'issued_ack_copy' in fixture
party=(r/'tests/native_guest_party_enet.cpp').read_text()
assert 'enable_native_guest_action_host(na::combat_caps)' in party and 'na::Verb::fire_pm' in party
print('MANAGED_FIRE_CONTRACT_SOURCE_OK staged only, no native provider/capability/trigger, exact ordinal/role and no late effect')
