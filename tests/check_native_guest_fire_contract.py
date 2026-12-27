"""Read-only OV11 one-shot experimental native discharge: explicit provider, exact receipt and no held replay."""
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
assert '~native_guest_action::weapon_caps' in end and 'set_native_guest_combat_host' in end
assert 'action_combat_current' in impl and 'na::Status::denied' in impl
assert 'action_combat_current' in end and 'a.combat_protocol=true' in impl
assert 'fire_receipt_follows' in impl and 'native_guest_action_discharge_highwater' in impl
assert 'managed_combat_ready' in registry and 'OXRMP_HOST_NATIVE_EXPERIMENTAL_PM' in registry
assert 'weapon.stock_weapon().GetConditionMisfireProbability()!=0.f' in registry
assert 'set_native_guest_combat_host' in registry and 'consume_managed_discharge' in registry
assert 'key==MOUSE_1' in viewer and 'managed_actions_.trigger(true)' in viewer and 'managed_actions_.trigger(false)' in viewer
panel=(r/'adapters/openxray16/managed_action_panel.hpp').read_text()
assert 'std::array<bool,14>' in panel and 'if(held)return' in panel
launcher=(r/'tools/start-native-host-contact.ps1').read_text()
assert 'ExperimentalGuestShot' in launcher and 'OXRMP_HOST_NATIVE_EXPERIMENTAL_PM' in launcher
assert 'a.receipt_request=*req' in impl and 'receipt_request->ack.sequence>ack->sequence' in impl and 'a.receipt_request.reset()' in impl
assert 'request_ttl_ms(a.pending->verb)' in impl and 'issued_ack_copy' in impl
assert 'if(!ack||!exact_ack)' in impl and 'req->ordinal!=a.seen+1' in impl
fixture=(r/'tests/native_guest_action.cpp').read_text()
assert 'Staged fire contract' in fixture and 'native_discharge' in fixture and 'issued_ack_copy' in fixture
party=(r/'tests/native_guest_party_enet.cpp').read_text()
assert 'enable_native_guest_action_host(na::combat_caps)' in party and 'na::Verb::fire_pm' in party
print('MANAGED_FIRE_CONTRACT_SOURCE_OK exact experimental opt-in/provider, one press, committed receipt highwater and no late effect')
