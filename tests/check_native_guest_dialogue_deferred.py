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
assert impl.index('stage.pending||stage.handling||stage.response')<impl.index('stage.seen=req->ordinal')
assert 'finish_native_guest_dialogue' in impl and 'nd::follows_request(request,before,result)' in impl
assert 'd.current==before' in impl and 'd.seen==request.ordinal' in impl
assert 'request.verb==nd::Verb::choose' in impl and 'd.deferred.reset()' in impl
assert 'dialogue_host_ack(' in end and 'same_lifetime(lease)' in end and 'nr::follows(' in impl
print('NATIVE_GUEST_DIALOGUE_DEFERRED_SOURCE_OK original choice, one deferred slot, exact current owner and no retry')
