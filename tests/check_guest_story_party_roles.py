#!/usr/bin/env python3
"""Source-only checks for bounded native story roles, all sharing actor zero."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
headers=root/'adapters/openxray16'
scope=(headers/'guest_story_scope.hpp').read_text()
native=(headers/'guest_story_native.inc').read_text()
assert 'bootstrap::max_managed_guests' in scope, 'native guest story Book is still a singleton'
assert 'coexist_managed(' in scope and 'std::array<std::optional<Entry>' in scope
assert 'same_claim_id' in scope
assert 'row->scope' in scope and 'any_context()' in scope
assert 'actor_life.alive()' in scope and 'detached(*s)' in scope
assert 'proof_for(ticket)' in native and 'erase_proof(ticket)' in native
assert 'std::array<ProofSlot,bootstrap::max_managed_guests>' in native
assert 'book().active()||!registered_managed(scope)' not in native
assert 'registered_managed(exact)&&proof.provisioned(exact)&&registered_managed(exact)' in native
assert 'managed_controller(ticket,exact' in native
assert 'proof.admitted(s)' in native and 'proof.motion(s)' in native and 'proof.controller(s)' in native
assert 'book().release(ticket,&detached)' in native and 'erase_proof(ticket)' in native
fixture=(root/'tests/managed_guest_story_scope.cpp').read_text()
assert 'party_roles' in fixture and 'party_tickets' in fixture
print('GUEST_STORY_PARTY_ROLES_SOURCE_OK per-ticket proof and exact same-scene exclusion; shared context and native detach fences')
