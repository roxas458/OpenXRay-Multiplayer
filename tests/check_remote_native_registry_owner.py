#!/usr/bin/env python3
"""Source preconditions for actual stock Registry creation on the authenticated lane."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
A=r/'adapters/openxray16'
o=(A/'remote_native_registry_owner.hpp').read_text()
s=(A/'native_guest_registry.hpp').read_text()
p=(A/'remote_native_pending_body.hpp').read_text()
runtime=(A/'runtime_impl.hpp').read_text()
for expected in ['OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT','Slot<Registry,Borrow>','checkpoint_native_pending_feedback_current',
  'visit_authenticated_body','current_prepared_guest_transport','acquire_remote_prepared_guest_transport',
  'owner_.adopt','std::make_unique<Registry>','registry->attach_lifecycle','registry->enable_authenticated_pending',
  'owner_.install','frame_authenticated_pending(desired,content)','release_prepared_guest_transport','before_reset',
  'server->ID_to_entity(story->ID)!=story','sim.objects().object(story->ID,true)!=story']:
    assert expected in o,expected
assert o.index('checkpoint_native_pending_feedback_current')<o.index('acquire_remote_prepared_guest_transport')
n=s.split('bool frame_authenticated_pending(',1)[1].split('return (kept||count)',1)[0]
for expected in ['request.link_lifetime().same(lease.control_lifetime())','checkpoint_native_member_binding',
  'checkpoint_native_pending_feedback_current','remote_native_owner_startup::inspect',
  'custody->current(request)','stage_prepared(lease,member)','verify(*h,lease,member)']:
    assert expected in n,expected
assert n.index('remote_native_owner_startup::inspect')<n.index('h=stage_prepared')
for forbidden in ['enable_native_guest_role_host','begin_managed(', 'sync_participant(']:
    assert forbidden not in n,forbidden
assert 'OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT' in n and 'remote_stock_ready' in n
assert 'publish_checkpoint_native_pending_feedback(*request,*lease,writer,*pose,b.walk_pitch())' in p
assert 'remote_pending::native_owner().update(endpoint,listener,writer,bank,content)' in runtime
assert 'remote_pending::native_owner().close()' in (A/'native_guest_host_runtime.hpp').read_text()
assert 'remote_native_registry_owner.hpp' in (r/'tools/patch_openxray.py').read_text()
print('REMOTE_NATIVE_REGISTRY_OWNER_SOURCE_OK signed real pending body feedback prerequisite, exclusive native owner/stock Registry+Gate constructor and dormant CSE allocation, no gameplay promotion')
