"""Source audit for one verified member intent across transient permit expiry."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
state=(r/'net/src/dropin_impl.inc').read_text()
guest=(r/'net/src/observer_action_state.inc').read_text()
impl=(r/'net/src/observer_action_impl.inc').read_text()
end=(r/'net/src/observer_action_endpoint.inc').read_text()
ticket=(r/'adapters/openxray16/static_surface_ticket.hpp').read_text()
relay=(r/'tests/native_guest_party_delay.py').read_text();fixture=(r/'tests/native_guest_party_enet.cpp').read_text()
assert 'pair_release_at = time.monotonic() + .80' in relay and 'fresh_pair_retries' in relay and 'retry_observer_pairing(*g.offer,g.binding)' in fixture
assert 'expected_connects = [2, 4]' in relay and 'connects != expected_connects' in relay
assert fixture.count('connect(*a,fp)') == 2 and fixture.count('connect(*b,rp)') == 2
assert fixture.count('duplicate.connect_dropin(rp,profile,') == 2
assert 'pairing_member' in state and 'pairing_approved' in state
assert 'observer_pair_sent_permits' in guest and 'observer_pair_attempts=0' in guest and 'observer_pair_started' in guest
claim=impl[impl.index('if(f->op==Op::claim)'):impl.index('if(f->op!=Op::request')]
assert 'state.attempted=true' in claim and 'state.pairing_member' in claim and 'state.pairing_approved' in claim
assert 'state.pairing_replies>=observer_pair_attempt_limit' in claim and 'f->permit.window<=state.pairing_reply_window' in claim
assert 'state.binding' in claim and 'if(accept&&!state.binding)' in claim and 'send_observer_action(event.peer,reply)' in claim
assert 'pairing_approved=false' in impl[impl.index('void unpair_observer('):impl.index('void disable_observer_actions(')]
assert 'observer_pair_sent_permits' in impl and 'observer_pair_answered' in impl
request=end[end.index('bool Endpoint::request_observer_pairing('):end.index('bool Endpoint::retry_observer_pairing(')]
retry=end[end.index('bool Endpoint::retry_observer_pairing('):end.index('bool Endpoint::observer_pairing_ready(')]
assert 'p_->observer_pair_claim' in request and 'observer_pair_attempts=1' in request
assert 'observer_pair_answered' in retry and 'observer_pair_accepted' in retry and 'observer_pair_attempts' in retry and 'observer_pair_started' in retry
assert 'claim->member!=local.player()' in retry and 'claim->permit.key==p_->observer_permit->key' in retry
# bootstrap::Token defines equality only; C++17 cannot synthesize !=.
assert '!(claim->token==verified.token)' in retry and 'claim->token!=verified.token' not in retry
assert 'observer_pair_sent_permits[p_->observer_pair_attempts-1].window' in retry and 'observer_pair_sent_permits' in retry and 'send_observer_action' in retry
assert 'observer_pair_claim.reset()' not in retry and 'observer_action_pending' not in retry
view=ticket[ticket.index('ActionView action_view('):ticket.index('bool send_observer_action(')]
assert 'native_managed_requested()' in view and 'binding_still_current()' in view and 'retry_observer_pairing(' in view
assert 'paired_once_' in view and 'pairing_deadline_' in view
print('OBSERVER_PAIRING_RETRY_SOURCE_OK one same member/offer/grant, fresh permit retry, retained decision, no new action')
