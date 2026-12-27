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
assert 'subscribe_pickup' in codec and 'subscribe_supplies' in codec and 'supply_caps=full_caps|drop_bandage_cap|pickup_bandage_cap' in codec
assert 'subscribe_boxes' in codec and 'box_caps=supply_caps|take_box_medkit_cap|take_box_bandage_cap' in codec
assert 'negotiated_caps(caps,a.pickup_protocol,a.supply_protocol,a.box_protocol,a.weapon_protocol,a.combat_protocol,a.treatment_protocol,a.flight_protocol,a.extended_protocol)' in impl
assert 'box_protocol{}' in (r/'net/src/dropin_impl.inc').read_text()
assert 'supply_protocol{}' in (r/'net/src/dropin_impl.inc').read_text()
assert 'a.pending->verb=na::Verb::subscribe' in impl and 'na::jacket_active_candidate(attempts)' in endpoint
assert 'attempt==7?Verb::subscribe_boxes:attempt==8?Verb::subscribe_supplies:' in codec
assert 'if(!a.seen&&req->verb==na::Verb::subscribe_boxes)' in impl
assert 'attempt==9?Verb::subscribe_pickup:Verb::subscribe' in codec
assert 'if(!a.seen&&req->verb==na::Verb::subscribe_supplies)' in impl
assert 'if(!a.supply_protocol){value.bandages=0;value.bandages_known=false;}' in impl
assert 'a.supply_protocol,a.weapon_protocol,a.combat_protocol,a.treatment_protocol,a.flight_protocol,a.extended_protocol,a.consumption_protocol,a.gear_protocol,a.expanded_boxes_protocol,a.jacket_drop_protocol,a.echo_protocol,a.echo_drop_protocol,a.echo_active_protocol,a.medusa_protocol,a.jacket_active_protocol}))' in impl
request=codec[codec.index('struct Request{'):codec.index('inline bool valid(const Request&')]
assert 'nr::Frame ack;Verb verb;std::uint32_t ordinal' in request
assert not any(x in request for x in ('native_id','entity','position','amount','target'))
assert 'n!=header+5' in codec and 'receipt_size(supplies,weapon,combat,treatment,flight,extended,consumption,gear,expanded_boxes,jacket_drop,echo,echo_drop,echo_active,medusa,jacket_active)' in codec
assert 'start(r.jacket_active?17:r.medusa?16:r.echo_active?15:r.echo_drop?14:r.echo?13:r.jacket_drop?12:r.expanded_boxes?11:r.gear?10:r.consumption?9:r.extended?8:r.flight?7:r.treatment?6:r.combat?5:r.weapon?4:r.supplies?3:2,r.ack)' in codec and 'if(r.supplies)' in codec
assert '(!r.supplies' in codec and 'bandages_known' in codec
assert 'bandage_verb(v)&&!o.bandages_known' in codec
assert 'na::same_ack(*retained,req->ack)' in impl and 'req->ordinal!=a.seen+1' in impl and 'na::capability(verb)' in impl and 'action_verb_current(e.peer,p,now,req->verb)' in impl
assert 'native_guest_action::weapon_caps' in endpoint and 'na::action_available(verb,*view)' in endpoint
assert 'na::matches_verb(a.deferred->verb,value)' in endpoint and 'na::matches_verb(native_guest_action_outstanding->verb,reply->value)' in impl
assert 'a.deferred=*request' in endpoint and 'native_guest_action_outstanding.reset()' not in endpoint
assert 'SDL_SCANCODE_F' in viewer[viewer.index('if(persistent_mode_&&(key==SDL_SCANCODE_H'):viewer.index('if(persistent_mode_&&persistent_.managed())')]
assert 'Verb::pickup_medkit' in viewer and 'held_[slot]' in panel and 'std::array<bool,14>' in panel
assert 'SDL_SCANCODE_B' in viewer and 'SDL_SCANCODE_N' in viewer and 'Verb::drop_bandage' in viewer and 'Verb::pickup_bandage' in viewer
assert 'na::pickup_medkit_cap' in display and 'Medkit picked up' in display
assert 'Bandage dropped' in display and 'Bandage picked up' in display and 'bandages_known' in display
assert 'SDL_SCANCODE_V' in viewer and 'SDL_SCANCODE_M' in viewer and 'Verb::take_box_medkit' in viewer and 'Verb::take_box_bandage' in viewer
assert 'Box' in display and 'take_box_medkit_cap' in display and 'take_box_bandage_cap' in display
assert 'box_verb(v)' in codec and 'v==Verb::take_box_bandage' in codec
fixture=(r/'tests/native_guest_action.cpp').read_text()
assert 'bandage_verb' in fixture and 'supply_caps' in fixture and 'subscribe_supplies' in fixture and 'box_caps' in fixture and 'subscribe_boxes' in fixture
print('MANAGED_PICKUP_TRANSPORT_SOURCE_OK legacy F, separate B/N supplies and V/M box extraction/exact owner/no replay')
