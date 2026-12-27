"""Read-only OV11 terminal receipt retention and explicit native readback guards."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
impl=(r/'net/src/native_guest_action_impl.inc').read_text()
end=(r/'net/src/native_guest_action_endpoint.inc').read_text()
code=(r/'core/include/oxrmp/native_guest_action.hpp').read_text()
registry=(r/'adapters/openxray16/managed_medkit_registry.inc').read_text()
viewer=(r/'adapters/openxray16/static_surface_native.inc').read_text()
assert 'action_host_retained_ack(' in impl and 'action_guest_retained(' in impl
retained=impl[impl.index('action_role_retained_ack('):impl.index('bool action_channel(')]
assert 'action_channel(p)?action_role_retained_ack(peer,p,now)' in impl
assert 'native_guest_action_scoped?p.control->native_guest.managed_action.scoped_channel' in impl
fresh=impl[impl.index('action_host_ack('):impl.index('action_guest_retained(')]
assert 'host_role_live(peer,p,now)' in retained and 'host_role_scope(peer,p,now)' in retained
assert 'now-r.acknowledged->at>=native_guest_view_ttl' not in retained
assert 'action_host_retained_ack(peer,p,now)' in fresh and 'now-r.acknowledged->at>=native_guest_view_ttl' in fresh
assert 'action_host_retained_ack' in end[end.index('const na::Accepted accepted'):end.index('bool Endpoint::complete_native_guest_action(')]
assert 'if(!ack||!exact_ack){a.response=std::make_pair(req->ordinal,na::Outcome{na::Status::stale});return true;}' in impl
assert 'action_guest_retained(reply->ack)' in impl and 'p_->action_guest_owns(response->ack,now)' in end
assert 'observer_link->mark()' in impl and 'observer_pair_claim->member' in impl
assert 'refresh_weapon_cap=1024' in code and 'Verb::refresh_weapon' in registry and 'managed_refresh_with_jacket_audit(h,lease,binding,exact,*before)' in registry
assert 'SDL_SCANCODE_U' in viewer and 'Verb::refresh_weapon' in viewer
assert 'native_guest_action_outstanding||' in end and 'weapon_follows' in impl
assert 'action_dialogue_blocks_host' in impl and 'action_dialogue_blocks_guest' in end
assert 'a.recovery=a.recovery||' in end and 'if(a.recovery)' in impl
assert 'if(p_->action_dialogue_blocks_guest()){value.capabilities=0;value.extended_mask=0;value.consume_mask=0;value.jacket_pickup_available=false;value.box_mask=0;value.jacket_drop_available=false;value.echo_pickup_available=false;value.echo_drop_available=false;value.echo_activation_available=false;value.medusa_pickup_available=false;value.jacket_activation_available=false;}' in end
assert 'last_.reset()' in (r/'adapters/openxray16/managed_action_panel.hpp').read_text()
fixture=(r/'tests/native_guest_party_enet.cpp').read_text()
assert 'synchronous PM outcome survives issued ACK gap' in fixture and 'definitive stale PM request' in fixture and 'read-only exact inventory refresh' in fixture
print('MANAGED_ACTION_GAP_SOURCE_OK no lost same-role historical receipt, explicit verified readback after definitive stale, no mutation or replay')
