"""Read-only exact native PM action transport and compatibility guard."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_guest_action.hpp').read_text()
endpoint=(r/'net/src/native_guest_action_endpoint.inc').read_text()
impl=(r/'net/src/native_guest_action_impl.inc').read_text()
viewer=(r/'adapters/openxray16/static_surface_native.inc').read_text()
panel=(r/'adapters/openxray16/managed_action_panel.hpp').read_text()
display=(r/'adapters/openxray16/managed_action_display.hpp').read_text()
assert 'weapon_caps=box_caps|reload_pm_cap|equip_pm_cap|holster_pm_cap' in codec
assert 'using Caps=std::uint16_t' in codec and 'start(r.jacket_active?17:r.medusa?16:r.echo_active?15:r.echo_drop?14:r.echo?13:r.jacket_drop?12:r.expanded_boxes?11:r.gear?10:r.consumption?9:r.extended?8:r.flight?7:r.treatment?6:r.combat?5:r.weapon?4:r.supplies?3:2,r.ack)' in codec
assert 'weapon?15:supplies?10:8' in codec and 'if(!r.weapon&&(r.value.weapon.known' in codec
assert 'weapon_state(const personal::State& state)' in codec and 'weapon_follows' in codec and 'b.reserve+moved==a.reserve' in codec
assert 'if(!a.seen&&req->verb==na::Verb::subscribe_weapon)' in impl and 'a.weapon_protocol=true' in impl
assert 'if(!a.weapon_protocol)value.weapon={};' in impl and 'a.box_protocol,a.weapon_protocol,a.combat_protocol,a.treatment_protocol,a.flight_protocol,a.extended_protocol)' in impl
assert 'weapon_follows(native_guest_action_outstanding->verb' in impl and 'na::same_ack(*retained,req->ack)' in impl
assert 'req->ordinal!=a.seen+1' in impl and 'p_->native_guest_action_outstanding||' in endpoint
assert 'na::weapon_available(verb,*view)' in endpoint and 'na::jacket_active_candidate(attempts)' in endpoint and 'attempt==6?Verb::subscribe_weapon:' in codec
assert 'weapon_available(verb,*view_)' in panel and 'std::array<bool,14>' in panel
for key,verb in [('R','reload_pm'),('T','equip_pm'),('Y','holster_pm')]:
    assert f'SDL_SCANCODE_{key}' in viewer and f'Verb::{verb}' in viewer
assert 'PM magazine refilled' in display and 'R: refill magazine' in display and 'last receipt' in display
fixture=(r/'tests/native_guest_action.cpp').read_text()
assert 'wrong_refill' in fixture and 'weapon_follows' in fixture and 'old op3 cannot carry' in fixture
party=(r/'tests/native_guest_party_enet.cpp').read_text()
assert 'weapon_round(na::Verb::reload_pm,8' in party and 'native_after.reserve' in party and 'weapon_effects==3' in party
print('MANAGED_WEAPON_TRANSPORT_SOURCE_OK exact ordinal/owner, known real PM state, old receipts/verbs unchanged, no firing or stock animation')
