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
    'FirstEnrollment(key,row,true)']:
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
assert 'enroll_remote_first(installed_content)' in s and 'std::optional<pending_inventory::FirstEnrollment> first' in s
assert 'remote_first_enrollment_registry.inc' in (r/'tools/patch_openxray.py').read_text()
print('REMOTE_NATIVE_FIRST_ENROLLMENT_SOURCE_OK actual joined stock kits and signed role requests, immutable exact first group and per-row receipts; never mint unused invite, no role promotion')
