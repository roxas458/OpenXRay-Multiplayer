#!/usr/bin/env python3
"""Actual first joined-cohort profile transaction and immutable group receipts."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
A=r/'adapters/openxray16'
activation=(A/'pending_inventory_activation.hpp').read_text()
assert 'class AuthenticatedFirstCohort final' in activation and 'friend class oxrmp::native_guest::Registry;' in activation
for word in ['authenticated_cohort->proves(party,kit)','kit!=personal::StarterKit::managed_supplies&&!authenticated_cohort',
    'store.join(key_member,personal::Arrival::first','store.seal_checkpoint(profile,campaign,key,proposed)',
    'group.status!=personal::Status::missing','same_members(group.members,proposed)',
    'FirstEnrollment(key,row,true,authenticated_cohort!=nullptr)']:
    assert word in activation,word
n=(A/'remote_first_enrollment_registry.inc').read_text()
for word in ['remote_first_attempted_','endpoint_.checkpoint_native_guest_requests()',
    'native_guest_role_request','native_guest_actor::game_identity','remote_stock_ready',
    'remote_native_owner_startup::inspect','Origin::pristine_first','pristine_namespace',
    'AuthenticatedFirstCohort','pending_inventory::prepare','personal::StarterKit::managed_armed',
    'same_native_writer','receipt','expected_revision','sealed->state==row->remote_prepared->plan.state']:
    assert word in n,word
assert 'source.approved()' not in n and 'remote_member_auth::members(' not in n
assert 'approve_checkpoint_native_guest(' not in n and 'activate_body' not in n
s=(A/'native_guest_registry.hpp').read_text()
assert 'enroll_remote_first(installed_content)' in s and 'std::optional<pending_inventory::FirstEnrollment> first' not in s
assert 'remote_first_enrollment_registry.inc' in (r/'tools/patch_openxray.py').read_text()
print('REMOTE_NATIVE_FIRST_ENROLLMENT_SOURCE_OK actual joined stock kits and signed role requests, immutable exact first group and per-row receipts; never mint unused invite, no role promotion')

# First publication custody belongs to the actual durable member, not the
# provisional row or peer lifetime. Only the authenticated real cohort can
# issue the primary provenance and atomically move every original receipt
# into the exact existing pristine base bank, before changing native plans.
def order(body,*nodes):
    p=0
    for node in nodes:p=body.index(node,p)+len(node)
order(activation,'class FirstEnrollment final','authenticated_', 'bool matches_unspent(', 'secondary_||authenticated_', 'FirstEnrollment(FirstEnrollment&& old)', 'authenticated_(old.authenticated_)', 'const auto authenticated_current=', 'authenticated_cohort->proves(party,kit)', 'store.seal_checkpoint','same_members(group.members,proposed)','initial->emplace(FirstEnrollment(key,*selected,false,authenticated_cohort!=nullptr))','FirstEnrollment(key,row,true,authenticated_cohort!=nullptr)')
order(n,'pristine_namespace(directory)','scene_birth=private_route_native::scene_serial(&Level())','stock_load=managed_scripted_emission::native_load_serial()', 'first_bank.discard_older(stock_load)','!first_bank.empty()', 'const auto current=','scene_serial(&Level())!=scene_birth','native_load_serial()!=stock_load','!first_bank.empty()', 'AuthenticatedFirstCohort proof','proof.proves(joined,personal::StarterKit::managed_armed)','pending_inventory::prepare','first private group write interrupted without complete authenticated cohort receipts','pending_inventory::exact_group','host_live_package_proof()','original.same_native_writer','receipts.emplace_back','sealed->state==entry.trial.audited','std::count_if(receipts.begin()', '!first_bank.remember_cohort(key,stock_load,*group,receipts)','if(!row)continue; // actual lost row', 'same_lifetime(entry.lease)', 'same(entry.trial.bag)','actor->same(entry.trial.actor)', 'plan.expected_revision=sealed->expected_revision','plan.origin=remote_native_owner_startup::Origin::returning_checkpoint')
bank=(A/'remote_live_group_save.hpp').read_text()
order(bank,'bool remember_cohort(', '!empty()||!can_add(exact,history)','receipts.size()!=sealed.size()', 'receipts.size()>slots_.size()', 'if(!receipt||!receipt->authenticated_)', 'select_member(sealed,receipt->binding())','row->expected_revision!=1','personal::managed_armed_starter()', 'matches_unspent(exact,*row)','std::count_if(receipts.begin()', 'for(std::size_t n=0;n<receipts.size();++n)', 'slots_[n].emplace(std::move(*receipts[n]))','key=exact;load=history')
active=(A/'remote_active_role_registry.inc').read_text()
body=active[active.index('bool begin_authenticated_managed('):active.index('#include "remote_inventory_registry.inc"')]
order(body,'first_bank.discard_older(durable->second.stock_load)','first_bank.contains(binding)&&!first_bank.ready', 'managed_admission_preflight', 'custody.acquire', 'claim_managed','hold_authenticated_body','activate_body(role)', 'body_native_exact(wound_step)', 'first_bank.take(actual_active.durable,actual_active.world.stock_load)', 'receipt->consume', 'expect_first_survival', 'wound_fresh=true','bind_profile_wounds')
assert 'remote_prepared->first' not in active+n, 'a provisional row may not own durable first provenance'

# No redundant current-network witness after prepare() already issued the
# complete historical proof and before the independent bank move.
issued=n[n.index('const auto group=pending_inventory::prepare'):n.index('if(!first_bank.remember_cohort')]
assert '!current()' not in issued

# All three armed profile writes share exactly one fresh namespace claim,
# not a sequence of mutually exclusive standalone first-kit claims.
storage=(r/'core/src/personal_profile_store.cpp').read_text()
cohort_storage=storage.split('CheckpointResult Store::create_first_armed_group(',1)[1].split('CheckpointResult Store::load_checkpoint(',1)[0]
order(cohort_storage,'roster.size()>3','canonical_members(profile,campaign,members)','fs::create_directory(root)',
      'Guard lock(', 'fs::directory_iterator(root)', 'for(const auto& member:members)', '!current()',
      'publish(file_for(member.key),member.key,first,false)','read(file_for(member.key)',
      'if(!current()','publish_group(final,profile,campaign,key,members)','read_group(final,profile,campaign,key)')
order(activation,'if(authenticated_cohort){','witness()&&authenticated_current()','store.create_first_armed_group(profile,campaign,key,party,current)',
      'sealed.status!=personal::Status::created','group=store.load_checkpoint(profile,campaign,key)',
      'same_members(group.members,proposed)','initial->emplace(FirstEnrollment(')

# Real authenticated readers who have not yet sent a native install
# request delay only the first writer within a fixed gather interval; no
# unused invitation or untrusted connection creates a durable player.
group=(A/'remote_native_owner_group.hpp').read_text()
order(group,'first_cohort_quick_ms=750,first_cohort_readers_ms=10000','first_cohort_wait(',
      'authenticated<requested','requested==bootstrap::max_managed_guests','elapsed_ms<first_cohort_quick_ms',
      'authenticated>requested&&elapsed_ms<first_cohort_readers_ms')
order(n,'checkpoint_native_guest_requests()','if(!remote_first_wait_started_)remote_first_wait_started_=now',
      'attached_checkpoint_transfer_peer_count(remote_listener_)','now-*remote_first_wait_started_',
      'first_cohort_wait(requests.size(),readers,elapsed)','remote_native_owner_startup::inspect',
      'cohort.size()!=requests.size()','AuthenticatedFirstCohort proof')
assert n.count('remote_first_wait_started_=now')==1
fixture=(r/'tests/remote_native_owner_startup.cpp').read_text()
for expected in ('!rs::first_cohort_wait(1,1,750)','rs::first_cohort_wait(2,3,9999)',
        '!rs::first_cohort_wait(3,3,9999)','!rs::first_cohort_wait(2,3,10000)'):
    assert expected in fixture,expected
print('REMOTE_NATIVE_FIRST_GATHER_SOURCE_OK actual authenticated concurrent readers, bounded once-only gather, exact native trial cohort still required')
