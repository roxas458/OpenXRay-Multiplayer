#!/usr/bin/env python3
"""Source oracle for real per-body physics ownership (never compiles or steps ODE)."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
body=(root/'adapters/openxray16/native_host_body_world.inc').read_text()
contact=(root/'adapters/openxray16/native_host_primary_contact_world.inc').read_text()
patch=(root/'tools/patch_host_body.py').read_text()
cp=(root/'tools/patch_host_primary_contact.py').read_text()
# Body registration, native solver brackets, measured path and destructive
# static-impact read belong to each exact protected slot, never a singleton.
assert 'HostBodyRow oxrmp_host_bodies[3]' in patch
assert 'CPHWorld::FindHostBody(' in body and 'CPHWorld::HostBodyPathTick(' in body
assert 'for(auto& row:oxrmp_host_bodies)' in body
assert 'row->owner!=owner' in body and 'row->ode!=body->get_body()' in body
assert 'row.ode!=body->get_body()' in body and 'row.space!=body->dSpace()' in body and 'row.creation!=body->m_creation_step' in body
assert 'prior.body==body||prior.owner==owner||prior.object==object||prior.id==object->ID()' in body
assert 'prior.ode==row->ode||prior.space==row->space' in body
assert 'GuardHostBodyDestroy(this);' in patch
assert 'row->path' in body and 'row->impact' in body
assert 'ClearHostPrimaryPair(*row)' in body and '*row={}' in body
# Actor0 receipt and NPC census independently associated with each physical
# owner. Managed/managed collision never contributes to actor0's receipts.
assert 'HostContactRow oxrmp_host_contacts[3]' in cp
assert 'HostContactFor(' in contact and 'HostPairBothCurrent(' in contact
assert 'oxrmp_current_primary_managed' in cp
assert 'row->pair.joints' in contact and 'HostBodyWorldExact' in body
assert 'ClearHostStalkerContacts(*row)' in contact
assert 'HostActor0PairCurrent(a,p)&&HostActor0PairCurrent(b,q)' in contact
assert 'p.cold==q.cold&&p.object==q.object&&p.owner==q.owner&&p.body==q.body&&p.ode==q.ode&&p.creation==q.creation' in contact
assert 'if(oxrmp_current_primary_other==row->pair.body)' in contact
assert 'self==oxrmp_current_primary_managed||self==oxrmp_current_primary_other' in contact
assert 'row->params=p;row->body->spatial_move()' in contact
fixture=(root/'tests/native_host_primary_contact.cpp').read_text()
assert 'world->PrepareHostBodyCore(&space_,&list_,e.body,&g,params)' in fixture
assert 'closest>nominal_shell_sum*.60f&&dynamic_callbacks==0' in fixture
assert 'left.joints==0' in fixture and 'right.joints==0' in fixture and 'idle_pair.joints==0' in fixture
assert 'remove_extra(extra_[0])' in fixture and 'oxrmp_read_host_foot_path(&space_,&list_,extra_[0].body' in fixture
assert 'return ph_world&&ph_world->HostBodyExact(os,lo,managed,owner,step)' in contact
# Public admission still requires independent preflight; a capacity alone is not authority.
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
assert 'managed_hooks_&&allow_managed' in registry
assert 'managed_admission_ready(h,lease,binding,*request)' in (Path(__file__).resolve().parents[1]/'adapters/openxray16/native_guest_registry.hpp').read_text()
print('HOST_BODY_PARTY_BANK_SOURCE_OK')
