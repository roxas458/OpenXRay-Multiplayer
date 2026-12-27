"""Source-only audit of explicit initial managed Join and its one exact pairing."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
menu=(root/'adapters/openxray16/coop_menu.hpp').read_text()
ticket=(root/'adapters/openxray16/static_surface_ticket.hpp').read_text()
viewer=(root/'adapters/openxray16/static_surface_native.inc').read_text()
probe=(root/'adapters/openxray16/dropin_menu_probe.hpp').read_text()
click=menu[menu.index('if(surface_&&from==surface_)'):menu.index('if(from==mode_&&entry_==Entry::settings)')]
assert click.index('const bool valid=')<click.index('probe_.take_surface()')<click.index('authorize_initial_pairing()')<click.index('static_surface::queue(')
assert 'native_managed_requested()' in click and 'authorize_initial_pairing' not in probe
assert 'denied=static_surface::native_managed_requested()&&(!ticket||!ticket->authorize_initial_pairing())' in click and 'if(!denied)queued=static_surface::queue(' in click
initial=ticket[ticket.index('bool authorize_initial_pairing()'):ticket.index('bool automatic_pairing()')]
assert all(x in initial for x in ('native_managed_requested()', 'action_capability_', 'native_actor_capability_', 'current()', 'dropin_local::describe(', 'dropin_local::discover(', 'dropin_local::same(', 'local_binding()', 'observer_action::matches('))
assert 'request_observer_pairing(' not in initial and 'socket_->id()' in initial and 'socket_->is_ready()' in initial
assert 'required_initial_member_' in ticket and 'required_initial_manifest_' in ticket
local=ticket[ticket.index('std::optional<personal::Binding> local_binding()'):ticket.index('static bool same_binding(')]
assert 'dropin_local::configured()!=transfer_' in local and 'dropin_member::configured_binding(' in local
rejoin=viewer[viewer.index("class RejoinRunner final{"):viewer.index("RejoinRunner& auto_rejoin()")];assert "dropin_local::configured()==old->transfer?dropin_member::configured_binding(" in rejoin
control=ticket[ticket.index('bool request_observer_control()'):ticket.index('bool send_observer_control(')]
assert 'initial_pairing_still_current()' in control
pair=ticket[ticket.index('bool request_observer_pairing('):ticket.index('ActionView action_view(')]
assert 'initial_pairing_still_current()' in pair and 'required_initial_member_' in pair and 'grant_current(expected_grant)' in pair
assert pair.index('if(action_binding_)')<pair.index('socket_->request_observer_pairing(')<pair.index('action_binding_=*bound')
frame=viewer[viewer.index('void OnFrame()override'):viewer.index('void OnRender()override')]
assert frame.index('const auto receipt=receive()')<frame.index('renderer_.camera_ready(true)')<frame.index('pump_actions(now)')
open_=viewer[viewer.index('bool open()'):viewer.index('void close(')]
assert open_.index('verified(level_,source_)')<open_.index('source_.link->request_observer_control()')
pump=viewer[viewer.index('PairingPhase pump_actions('):viewer.index('void managed_action_frame()')]
assert all(x in pump for x in ('persistent_mode_&&native_managed_requested()', 'source_.link->automatic_pairing()', '!automatic_pair_attempted_', 'grant_&&actions_.can_pair()', 'automatic_pair_attempted_=true', 'request_observer_pairing(grant_)', 'ActionPanel::pair'))
assert pump.index('automatic_pair_attempted_=true')<pump.index('request_observer_pairing(grant_)')<pump.index('ActionPanel::pair')
assert 'const auto key=actions_.take(grant_)' in pump
# No profile creation/enrollment here. Host remains sole inventory authority.
assert 'personal::Arrival::first' not in initial and 'seal_checkpoint' not in initial and 'stock Ready' not in initial
print('MANAGED_INITIAL_PAIRING_SOURCE_OK explicit user Join, exact local member/offer/renderer grant and one-shot request')
