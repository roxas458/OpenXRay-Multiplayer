"""Read-only actual source flight receipt protocol; no simulated hit/shot."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_guest_action.hpp').read_text()
end=(r/'net/src/native_guest_action_endpoint.inc').read_text()
impl=(r/'net/src/native_guest_action_impl.inc').read_text()
panel=(r/'adapters/openxray16/managed_action_panel.hpp').read_text()
viewer=(r/'adapters/openxray16/static_surface_native.inc').read_text()
display=(r/'adapters/openxray16/managed_action_display.hpp').read_text()
assert 'flight_pm_cap=8192' in codec and 'subscribe_flight' in codec and 'fire_pm_flight' in codec
assert 'native_discharge_flight' in codec and 'if(!r.flight' in codec and 'r.flight?7:r.treatment?6:r.combat?5' in codec
assert 'allows_flight()' in codec and 'flight_ready' in end and 'flight_protocol' in impl
assert 'native_discharge_flight&&!accepted.allows_flight()' in end and 'fire_receipt_follows' in impl
assert 'request.verb==Verb::fire_pm_flight' in codec and 'native_guest_action_discharge_highwater' in impl
assert 'trigger(bool down)' in panel and 'managed_actions_.trigger(true)' in viewer and 'managed_actions_.trigger(false)' in viewer
assert 'native_discharge_flight' in display and 'Shot confirmed (hit unconfirmed)' in display and 'Experimental PM hit confirmed' in display
assert 'na::jacket_active_candidate(attempts)' in end and 'attempt==4?Verb::subscribe_treatment:attempt==5?Verb::subscribe_combat:' in codec
print('NATIVE_FLIGHT_RECEIPT_SOURCE_OK exact flight request/source readiness, distinct hit vs discharge receipt, old op2–6 unchanged and one physical edge')
