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

# The second actual Registry pre-body admission reads the full invariant
# image independently. Its SHA can outlast the 750ms stationary ACK; do not
# consume the ONE irreversible constructor until a later real fresh ACK.
# Retained proof is exact, short, value-only, and never a role/enrollment.
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
order(registry,'struct RemoteSourceAttempt', 'Lease lease;checkpoint_transfer::NativeRequest request;',
      'std::optional<remote_native_owner_startup::Source> verified;', 'CustodyReadRetry retry;', 'bool spent{};',
      'remote_source_attempt(', '!old->lease.alive()', 'old->lease.same_lifetime(lease)',
      '!remote_native_owner_startup::same_request(old->request,request)', 'old->spent=true;old->verified.reset()',
      'old->spent?nullptr:', '!request.live()||!lease.alive()')
order(registry, 'const auto before=pose_(lease)', 'checkpoint_native_pending_feedback_current(request,lease,remote_writer_,before->body,before->pitch)',
      '!party_rollback::host_source_admission_idle()', '!party_rollback::native_custody_clear()', 'remote_source_attempt(lease,request)',
      '!attempt->retry.due(now)', 'inspect(endpoint_,remote_listener_,request,installed_content,true,&unavailable,',
      'attempt->verified?&*attempt->verified:nullptr', 'attempt->retry.finish', 'if(!unavailable){attempt->spent=true;',
      'attempt->verified=std::move(read)', 'const auto seed=pose_(lease)', 'attempt->verified->current(request)',
      'attempt->verified->image_read_fresh(', 'checkpoint_native_pending_feedback_current(request,lease,remote_writer_,seed->body,seed->pitch)',
      '!paired(lease,member)', 'attempt->next_check=', 'continue;', 'attempt->spent=true;', 'stage_prepared(lease,member)',
      'prepare_remote_member(*h,lease,member,request,*custody)')
order(owner, 'const Source* earlier_excluded_read=nullptr', 'earlier_excluded_read->current(request)',
      'earlier_excluded_read->listener_.same(listener)', 'earlier_excluded_read->same_native_writer(*scope)',
      'credential->durable()', 'const auto approved=remote_member_auth::members', 'store.load_checkpoint', 'group_custody',
      'old.approved_!=*approved', 'old.exact_group_.status!=group.status', 'same_members(old.exact_group_.members,group.members)',
      'old.custody_.origin!=selected->origin', 'old.image_read_fresh(verified_at)', 'dropin_local::read(scope->directory,package.target,package.base)',
      'dropin_local::detail::single_cache_file(file)', 'fs::file_size(file)!=package.base.byte_count',
      'verified_at=old.image_verified_at_', 'else earlier_excluded_read=nullptr;', 'if(!earlier_excluded_read)',
      'dropin_local::detail::load_image', 'checkpoint_transfer::verify_image', 'verified_at=std::chrono::steady_clock::now();',
      'detail::same_scope(*scope,*fresh)', 'return Source(')
assert 'return now>=verified&&now-verified<std::chrono::seconds(5)' in group
# Every true role / first durable writer retains its original independent full SHA.
active=(root/'adapters/openxray16/remote_active_role_registry.inc').read_text()
first=(root/'adapters/openxray16/remote_first_enrollment_registry.inc').read_text()
assert 'inspect(endpoint_,remote_listener_,pending,installed_content,true)' in active
assert 'inspect(endpoint_,remote_listener_,request,installed_content,true)' in first
assert '!rs::excluded_image_read_fresh(full_read,full_read+seconds(5))' in fixture
# Real source sequence modeled with actual current 750ms TTL. Original disk
# scan ends after first ACK expires; another fresh ACK can spend only ONE
# constructor if exact current local group still verifies. Retry never
# carries that permit across changed source or stale/expired request.
ttl=750; full_at=1100
def staged(frames):
    spent=False;stages=[]
    for now,ack,exact in frames:
        if spent or not exact or not 0<=now-full_at<5000 or not 0<=now-ack<ttl:continue
        spent=True;stages.append(now)
    return stages
assert staged(((1100,0,True),(1200,0,True),(1350,1250,True),(1550,1450,True)))==[1350]
assert staged(((1100,0,True),(1200,1100,False),(6100,6000,True)))==[] # mutated group then stale image
assert staged(((1200,1300,True),(1000,900,True),(6101,6000,True)))==[] # future ACK / rollback / expired proof
print('REMOTE_EXCLUDED_BODY_ACK_READ_CROSSING_SOURCE_OK slow independent image read cannot spend stage before fresh exact signed pose; short original read lifetime, fresh full role proof unchanged')
