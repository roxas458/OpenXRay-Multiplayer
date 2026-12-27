#!/usr/bin/env python3
"""Read-only source fence for explicit attached-menu host custody preparation."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=(root/'adapters/openxray16/remote_native_owner_startup.hpp').read_text()+(root/'adapters/openxray16/remote_native_owner_group.hpp').read_text()
for expected in ['attached_checkpoint_transfer_listener(listener)','endpoint.checkpoint_native_guest_requests()',
    'party_rollback::menu_host_package_requested()','!request.live()','dropin_local::opt_in()',
    'party_rollback::host_package_proof()','party_rollback::host_writer_scope()',
    'remote_member_auth::members(remote_member_auth::Role::host','credential->durable()',
    'checkpoint_transfer::verify_image','personal::Status::missing','pristine_namespace',
    'personal::Status::restored','pending_inventory::exact_group','pending_inventory::select_member',
    'class Source final','class Bank final','same_request','entry->source->current(request)',
    'capture_scope(endpoint,listener,request,installed_content)','entry->seen','entry->source']:
    assert expected in src,expected
for forbidden in ['approve_checkpoint_native_guest(','.seal_checkpoint(','.join(','.update(',
    'managed_requested()','managed_first_kit()', 'OXRMP_HOST_OBSERVER_ITEMS',
    'getenv(', 'setenv(', 'CreateActor(', 'acquire_managed(']:
    assert forbidden not in src,forbidden
assert 'remote_native_owner_startup.hpp' in (root/'tools/patch_openxray.py').read_text()
fixture=(root/'tests/remote_native_owner_startup.cpp').read_text()
for field in ['returning_member','new_pristine','missing_existing','duplicate','wrong_member','unknown_custody']:
    assert field in fixture,field
print('REMOTE_NATIVE_OWNER_STARTUP_SOURCE_OK attached host exact authenticated request, stock writer/pins, immutable member custody/pristine-only; no actor or role')
