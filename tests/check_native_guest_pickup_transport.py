"""Source-only audit of a closed, exact-owner managed nearby pickup transport."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_guest_action.hpp').read_text()
endpoint=(r/'net/src/native_guest_action_endpoint.inc').read_text()
impl=(r/'net/src/native_guest_action_impl.inc').read_text()
viewer=(r/'adapters/openxray16/static_surface_native.inc').read_text()
panel=(r/'adapters/openxray16/managed_action_panel.hpp').read_text()
display=(r/'adapters/openxray16/managed_action_display.hpp').read_text()
assert 'pickup_medkit' in codec and 'pickup_medkit_cap=4' in codec and 'full_caps=all_caps|pickup_medkit_cap' in codec
assert 'all_caps=use_medkit_cap|drop_medkit_cap' in codec  # narrow existing provider opt-in unchanged
assert 'subscribe_pickup' in codec and 'negotiated_caps(native_guest_action_enabled,a.pickup_protocol)' in impl
assert 'a.pending->verb=na::Verb::subscribe' in impl and '?na::Verb::subscribe_pickup:na::Verb::subscribe' in endpoint
request=codec[codec.index('struct Request{'):codec.index('inline bool valid(const Request&')]
assert 'nr::Frame ack;Verb verb;std::uint32_t ordinal' in request
assert not any(x in request for x in ('native_id','entity','position','amount','target'))
assert 'n!=header+5' in codec and 'n!=header+8' in codec
assert 'na::same_ack(*ack,req->ack)' in impl and 'req->ordinal!=a.seen+1' in impl and 'na::capability(req->verb)' in impl
assert 'native_guest_action::full_caps' in endpoint and 'view->capabilities&na::capability(verb)' in endpoint
assert 'a.deferred=*request' in endpoint and 'native_guest_action_outstanding.reset()' not in endpoint
assert 'SDL_SCANCODE_F' in viewer[viewer.index('if(persistent_mode_&&(key==SDL_SCANCODE_H'):viewer.index('if(persistent_mode_&&persistent_.managed())')]
assert 'Verb::pickup_medkit' in viewer and 'held_[slot]' in panel and 'std::array<bool,3>' in panel
assert 'na::pickup_medkit_cap' in display and 'Medkit picked up' in display
print('MANAGED_PICKUP_TRANSPORT_SOURCE_OK closed F verb/availability/exact owner/no replay')
