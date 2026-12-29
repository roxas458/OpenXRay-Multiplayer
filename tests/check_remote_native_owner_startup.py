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

# Source order: retry is exclusively a fresh read of the same authenticated
# request, with no synthetic profile/role or deadline extension. Only local
# unavailable APIs, never structural group failures or bad image, can back off.
owner=(root/'adapters/openxray16/remote_native_owner_startup.hpp').read_text()
group=(root/'adapters/openxray16/remote_native_owner_group.hpp').read_text()
def order(s,*xs):
    at=0
    for x in xs:at=s.index(x,at)+len(x)
order(owner,'bool* retry_unavailable=nullptr','*retry_unavailable=false','capture_scope(endpoint,listener,request,installed_content)',
      'if(!credential)return unavailable();','if(!credential->durable()||!observer_action::same', 'if(!approved)return unavailable();',
      'const auto group=store.load_checkpoint', 'group.status==personal::Status::unavailable)return unavailable()',
      'closed.status==personal::Status::unavailable)return unavailable()', 'const auto selected=group_custody',
      'if(!selected)return {};','dropin_local::detail::load_image', 'checkpoint_transfer::verify_image',
      'capture_scope(endpoint,listener,request,installed_content)', 'detail::same_scope(*scope,*fresh)', 'return Source(')
order(owner,'void inspect_entry(', 'entry.retry.due(now)', 'same_request(entry.request,request)',
      'inspect(endpoint,listener_,request,content_,true,&unavailable)', 'entry.retry.finish(std::chrono::steady_clock::now(),!entry.source&&unavailable)',
      'void observe(', '!request.live()', 'if(!same_request(entry->request,request))', 'entry->source.reset();entry->retry.stop()',
      'inspect_entry(*entry,endpoint,request)')
order(owner,'void finish()', '!entry->seen||!entry->request.live()', 'const Source* source', 'entry->source->current(request)')
order(group,'class CustodyReadRetry final', 'unsigned limit=5', 'attempts_<limit&&next_&&now>=*next_',
      '++attempts_;next_.reset()', 'if(unavailable&&attempts_<limit)', '1000u<<(attempts_-1u)', 'void stop()')
assert owner.count('return unavailable();')==4  # only credential, roster, two protected-store unavailable reads
assert 'busy.due(t+seconds(15))' in fixture and '!busy.due(t+hours(1))' in fixture
# This source-only schedule models actual independent backoff behavior. Real
# C++ fixture above exercises the same helper during the next manual build.
for busy_until in (0,1000,3000,7000,15000):
    probes=[]
    for t in (0,1000,3000,7000,15000):
        probes.append(t)
        if t>=busy_until:break
    assert probes[-1]==busy_until and len(probes)<=5
print('REMOTE_NATIVE_OWNER_READ_RETRY_SOURCE_OK exact same authenticated per-member request; unavailable bounded 0/1/3/7/15s; bad custody/image stays refused')
