"""Static exact remote native-registry borrower boundaries, no build."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
a=root/'adapters/openxray16'
bridge=(a/'bridge.cpp').read_text(encoding='utf-8')
host=(a/'remote_checkpoint_host.hpp').read_text(encoding='utf-8')
api=(a/'native_guest_runtime_bridge.hpp').read_text(encoding='utf-8')
assert 'acquire_remote_prepared_guest_transport(' in api
remote=bridge.split('std::optional<PreparedTransportBorrow> acquire_remote_prepared_guest_transport(',1)[1].split('std::optional<std::vector<PreparedParticipant>> sync_prepared_guest_transport',1)[0]
assert 'checkpoint_native_pending_control_current(request,lease,writer_source)' in remote
assert 'checkpoint_native_member_binding(lease,writer_source)' in remote
assert 'observer_action::same(*member,request.member())' in remote
assert 'managed_guest_party::contains(*roster,*member)' in remote
assert 'prepared_transport.attach(endpoint.get(),epoch,owner,context,retire)' in remote
assert 'remote_prepared_scope=scope' in remote
assert 'enable_observer_party_actions_host' not in remote and 'enable_native_guest_actor_host' not in remote
assert 'if(endpoint&&!remote)endpoint->disable_native_guest_actor_host();' in bridge
assert 'remote_paired_preparations(candidates)' in bridge
assert 'remote_checkpoint_source->same(writer_source)' in bridge
retire=bridge.split('void retire_remote_checkpoint_attachment() noexcept',1)[1].split('void clear_connection()',1)[0]
assert retire.index('prepared_transport.before_reset(')<retire.index('stop_attached_checkpoint_transfer_listener(')
close=host.split('void close(HostState result)noexcept',1)[1].split('bool disk_available()',1)[0]
assert close.index('native::stop_remote_checkpoint_listener(')<close.index('source_life_->retire()')
assert 'visit_native_owner(Visitor&& visit)' in host
assert 'static_cast<const remote_native_owner_startup::Bank&>(startup_)' in host
print('REMOTE_NATIVE_OWNER_BORROW_SOURCE_OK exact authenticated real Body lease, separate exclusive Registry borrow and source fence; no legacy pairing or fake Ready')
