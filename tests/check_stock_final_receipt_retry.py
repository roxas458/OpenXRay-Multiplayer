#!/usr/bin/env python3
"""Read-only provider exception fence for an already final actual OV7 receipt."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(path):return (r/path).read_text()
helper=read('adapters/openxray16/stock_dialogue_final_receipt.hpp')
for phrase in ('original.same_lifetime(current)','request.verb==nd::Verb::choose','nd::valid(request)','request.ack.scope.token==original.offer().token','request.ack.scope.world==original.world()','nd::Status::committed','nd::Status::recovery','nd::valid(*final)','retained(current,request)','catch(...){return false;}'):
    assert phrase in helper,phrase
provider=read('adapters/openxray16/typed_stock_native.inc')
keep=provider[provider.index('bool keep_final_handoff_receipt('):provider.index('void poll_handoff(')]
assert 'p.lease,lease,p.request,p.final' in keep
assert 'handoff_retained(endpoint,exact,request)' in keep
retained=provider[provider.index('bool handoff_retained('):provider.index('bool handoff_complete(')]
assert 'endpoint.checkpoint_native_dialogue_retained(*remote_dialogue_receipt,lease,request)' in retained
assert 'endpoint.native_guest_dialogue_retained(lease,request)' in retained
assert 'managed_npc_handoff_poll' not in keep and 'gate().' not in keep and 'handoff_complete(' not in keep
poll=provider[provider.index('void poll_handoff('):provider.index('bool conversation_update_managed(')]
assert poll.index('if(!handoff()->final)')<poll.index('gate().claim_handoff')<poll.index('execute(&handoff()->terminal')<poll.index('managed_npc_handoff_finish')<poll.index('handoff()->final=nd::Outcome{nd::Status::committed')<poll.index('handoff_complete(endpoint,lease')
update=provider[provider.index('bool conversation_update_managed('):provider.index('void conversation_cancel_managed(')]
exception=update[update.rindex('catch(...)'):]
assert exception.index('if(keep_final_handoff_receipt(endpoint,lease))return false;')<exception.index('conversation_cancel_managed(lease);return false;')
# A non-final attempt still faults on ordinary teardown; this guard only
# preserves the already committed/recovery wire receipt while it is retained.
assert 'if(!handoff()->final)fail_handoff();' in provider
fixture=read('tests/stock_dialogue_graph.cpp')
for phrase in ('throw std::bad_alloc()','retry_final_receipt','immutable_final','wrong_receipt_request','replacement_receipt_lease','receipt_lease_book.clear()'):
    assert phrase in fixture,phrase
print('STOCK_FINAL_RECEIPT_RETRY_SOURCE_OK terminal exact same lifetime/ordinal survives exception, no native effect replay')
