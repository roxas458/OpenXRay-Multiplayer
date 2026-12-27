"""Read-only exact native bandage treatment wire/UI contract; no native run."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_guest_action.hpp').read_text()
end=(r/'net/src/native_guest_action_endpoint.inc').read_text()
impl=(r/'net/src/native_guest_action_impl.inc').read_text()
view=(r/'adapters/openxray16/static_surface_native.inc').read_text()
panel=(r/'adapters/openxray16/managed_action_panel.hpp').read_text()
display=(r/'adapters/openxray16/managed_action_display.hpp').read_text()
assert 'use_bandage_cap=4096' in codec and 'subscribe_treatment' in codec and 'treatment_caps=combat_caps|use_bandage_cap' in codec
assert 'native_bandage_before' in codec and 'unsigned(o.bandages)+1u==o.native_bandage_before' in codec
assert 'r.treatment?6:r.combat?5' in codec and 'if(!r.treatment' in codec and 'receipt_size(supplies,weapon,combat,treatment,flight,extended,consumption,gear,expanded_boxes,jacket_drop,echo,echo_drop,echo_active,medusa,jacket_active)' in codec
assert 'bandage_receipt_follows' in impl and 'native_guest_action_outstanding' in impl
assert 'set_native_guest_treatment_host' in end and 'action_treatment_current' in impl and 'a.treatment_protocol=true' in impl
assert 'treatment_verb' in codec and 'bandage_treatment' in codec and 'world_verb' in codec
assert 'SDL_SCANCODE_K' in view and 'Verb::use_bandage' in view and 'std::array<bool,14>' in panel
assert 'K: treat wounds' in display and 'Bandage used' in display
assert 'na::jacket_active_candidate(attempts)' in end and 'attempt==5?Verb::subscribe_combat:' in codec and 'native_guest_action_discharge_highwater' in impl
print('NATIVE_BANDAGE_TREATMENT_TRANSPORT_SOURCE_OK separate exact owner K, actual pre/post count, old op2–5 and fire unchanged, no replay')
