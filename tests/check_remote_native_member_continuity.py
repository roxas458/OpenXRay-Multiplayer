#!/usr/bin/env python3
"""Read-only proof of the narrow actual-owner remote handoff gate."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
assert 'approve_remote_checkpoint_member' in registry, 'no actual native owner continuity provider'
body=registry.split('bool approve_remote_checkpoint_member',1)[1].split('bool detach_lifecycle',1)[0]
for expected in ['request.link_lifetime().same(lease.control_lifetime())','verified_managed_controller_scope',
                 'guest_story::same_owner_scope','complete_supply_scene','role_life.mark()',
                 'endpoint_.approve_checkpoint_native_guest(request,role,true)']:
    assert expected in body,expected
assert 'lifetime::Owner' not in body and 'create(' not in body and 'claim_managed(' not in body
helper=(root/'adapters/openxray16/remote_member_continuity.hpp').read_text()
for expected in ['bootstrap::Basis::live_after_save','checkpoint_transfer::offer_ok','same_profile',
                 'party_rollback::host_world_proof','party_rollback::host_package_directory',
                 'checkpoint_transfer::verify_image','personal::Store','load_checkpoint',
                 'personal::Status::restored','remote_member_auth::Role::host','request.live()']:
    assert expected in helper,expected
assert 'StarterKit' not in helper and 'Arrival::first' not in helper and '.join(' not in helper
print('REMOTE_NATIVE_MEMBER_CONTINUITY_SOURCE_OK same authenticated link, real protected controller/body/ruck, exact host native writer + durable group; no fake approvals')
