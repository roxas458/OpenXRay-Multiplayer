"""Source-only audit of a deferred exact OV7 original-choice receipt."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_guest_dialogue.hpp').read_text()
state=(r/'net/src/dropin_impl.inc').read_text()
impl=(r/'net/src/native_guest_dialogue_impl.inc').read_text()
end=(r/'net/src/native_guest_dialogue_endpoint.inc').read_text()
assert 'recovery,pending' in codec and 'o.status>Status::recovery' in codec  # local pending can never be encoded
assert 'DeferredChoice' in state and 'deferred' in state
assert 'native_guest_dialogue_deferred(' in end and 'complete_native_guest_dialogue(' in end
assert 'nd::same_request(d.deferred->request,request)' in end
assert 'native_guest_dialogue_outstanding.reset()' not in end  # timeout never unlocks a second item mutation
assert 'reply->request!=native_guest_dialogue_outstanding->ordinal' in impl and 'native_guest_dialogue_outstanding.reset()' in impl
# Only a duplicate disposable idle can be superseded, never an actual pending/deferred receipt.
assert impl.index('stage.pending||stage.handling||(stage.response&&(stage.response->first||stage.response->second.status!=nd::Status::idle))')<impl.index('stage.seen=req->ordinal')
assert 'finish_native_guest_dialogue' in impl and 'nd::follows_request(request,before,result)' in impl
assert 'd.current==before' in impl and 'd.seen==request.ordinal' in impl
assert 'request.verb==nd::Verb::choose' in impl and 'd.deferred.reset()' in impl
# Terminal native success has already been proved by the provider. The
# exemption is only for the historical committed deferred ordinal, and
# never bypasses follows_request, lease/role checks or new-offer validation.
completion=impl[impl.index('bool finish_native_guest_dialogue('):impl.index('void flush_native_guest_dialogue(')]
assert 'const bool historical_commit=deferred&&result.status==nd::Status::committed;' in completion
assert 'if(!nd::follows_request(request,before,result)||' in completion
assert '(!historical_commit&&(nd::has_offer(result.status)||nd::accepted(result.status))&&!dialogue_contact(result.contact,now))' in completion
assert completion.index('dialogue_choice_current(d,request,before,*ack)||deferred!=bool(d.deferred)')<completion.index('const bool historical_commit=')
fixture=(r/'tests/native_guest_party_enet.cpp').read_text()
assert 'fox exact deferred completion with incomplete scene census' in fixture
assert 'new offer invalid under incomplete census' in fixture
assert 'dialogue_host_ack(' in end and 'same_lifetime(lease)' in end and 'nr::follows(' in impl
print('NATIVE_GUEST_DIALOGUE_DEFERRED_SOURCE_OK original choice, one deferred slot, exact current owner and no retry')
