"""Source audit: a still-live exact role may briefly lack a fresh issued ACK."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
impl=(r/'net/src/native_guest_dialogue_impl.inc').read_text()
end=(r/'net/src/native_guest_dialogue_endpoint.inc').read_text()
role=(r/'net/src/native_guest_role_impl.inc').read_text()
regression=(r/'tests/native_guest_party_enet.cpp').read_text()
assert 'same live role with aged issued ACK' in regression and 'same deferred ordinal after fresh ACK' in regression
assert 'native_guest_dialogue_retained(old_lease,*abandoned)' in regression
assert 'now-r.ack_at<native_guest_view_ttl' in role
assert 'dialogue_host_retained_ack(' in impl
retained=impl[impl.index('dialogue_host_retained_ack('):impl.index('dialogue_host_ack(')]
fresh=impl[impl.index('dialogue_host_ack('):impl.index('dialogue_guest_ack(')]
assert 'host_role_live(peer,p,now)' in retained and 'host_role_scope(peer,p,now)' in retained
assert 'nr::follows(' in retained and 'r.ack_sequence!=r.acknowledged->frame.sequence' in retained
assert 'now-r.acknowledged->at>=native_guest_view_ttl' not in retained
assert 'dialogue_host_retained_ack(peer,p,now)' in fresh and 'now-r.acknowledged->at>=native_guest_view_ttl' in fresh
flush=impl[impl.index('void flush_native_guest_dialogue('):impl.index('bool service_native_guest_dialogue(')]
assert 'if(!retained||(d.deferred&&!deferred_dialogue_current(d,*retained))){d={};return;}' in flush
assert 'if(!ack)return;' in flush and 'if(!ack){d={};return;}' not in flush
assert flush.index('dialogue_expire(p,now)')<flush.index('if(!ack)return;')<flush.index('send_bytes(')
access=end[end.index('bool Endpoint::native_guest_dialogue_retained('):end.index('bool Endpoint::complete_native_guest_dialogue(')]
assert 'dialogue_host_retained_ack(' in access and 'nd::same_request(' in access and 'same_lifetime(lease)' in access
complete=end[end.index('bool Endpoint::complete_native_guest_dialogue('):end.index('std::vector<native_guest_dialogue::Event>')]
assert 'dialogue_host_ack(' in complete and 'dialogue_host_retained_ack(' not in complete
print('NATIVE_GUEST_DIALOGUE_ACK_GAP_SOURCE_OK existing issued ACK expires without deleting live exact deferred reservation')
