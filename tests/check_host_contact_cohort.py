#!/usr/bin/env python3
"""Per-owner real native contact census transaction, source only."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
owner=read('adapters/openxray16/managed_stalker_contact_native.hpp')
world=read('adapters/openxray16/native_host_primary_contact_world.inc')
patch=read('tools/patch_host_primary_contact.py')
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.find(token,start)
        assert start>=0,token
        start+=len(token)
assert 'visit_managed_sensory_party' in owner
assert 'BeginHostStalkerCensus' in world and 'CommitHostStalkerCensus' in world
assert 'HostStalkerCensusPhase' in patch
ordered(owner,'oxrmp_begin_host_stalker_census','visit_managed_sensory_party','oxrmp_commit_host_stalker_census')
assert 'visit_managed_attention' in owner and 'single_fallback' in owner
stage=world.split('bool CPHWorld::SetHostStalkerContacts(',1)[1].split('bool CPHWorld::CommitHostStalkerCensus',1)[0]
ordered(stage,'HostStalkerCensusPhase::collecting','HostBodyExact','row->staged','HostStalkerCurrent(candidate)','row->staged=true')
commit=world.split('bool CPHWorld::CommitHostStalkerCensus',1)[1].split('CPHWorld::HostStalkerPair*',1)[0]
ordered(commit,'HostStalkerCensusPhase::collecting','oxrmp_host_bodies','HostBodyExact','HostPrimaryBodyCurrent','actual!=count','HostStalkerCensusPhase::committed')
allow=world.split('CPHWorld::HostStalkerPair* CPHWorld::HostStalkerAllowed',1)[1].split('bool CPHWorld::HostPrimaryPairAllowed',1)[0]
assert 'HostStalkerCensusCurrent()' in allow
assert 'HostStalkerCensusPhase::committed' in world
assert 'bank.census_body==body.body&&bank.census_owner==body.owner&&bank.census_ode==body.ode&&bank.census_space==body.space' in world
assert 'bank.census_birth==body.birth&&bank.census_creation==body.creation' in world
assert 'actual==oxrmp_host_stalker_count' in world
assert 'clear();if(native_guest_host_runtime::remote_ai_owner()||!begin())return;' in owner and 'staged!=1' in owner
assert 'gathered=false;return;' in owner and '++staged' in owner
fixture=read('tests/native_host_primary_contact.cpp')
assert '!oxrmp_commit_host_stalker_census(&space_,&list_,1)' in fixture
assert '!oxrmp_commit_host_stalker_census(&space_,&list_,3)' in fixture
assert 'oxrmp_clear_host_stalker_contacts();' in fixture
assert 'managed_hooks_&&allow_managed' in read('adapters/openxray16/native_guest_registry.hpp')
assert 'managed_admission_ready(h,lease,binding,*request)' in (Path(__file__).resolve().parents[1]/'adapters/openxray16/native_guest_registry.hpp').read_text()
print('HOST_CONTACT_COHORT_SOURCE_OK')
