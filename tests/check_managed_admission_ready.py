#!/usr/bin/env python3
"""Read-only staging prerequisite for real per-member native admission."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16'; hooks=(a/'managed_supply_hooks.hpp').read_text();n=(a/'pending_inventory_native.inc').read_text();g=(a/'host_only_rollback.hpp').read_text();p=(a/'party_rollback_runtime.inc').read_text()
assert 'OXRMP_MANAGED_ADMISSION_READY_PRESENT' in hooks, 'no verified pre-body native admission API'
assert 'bool managed_admission_ready(' in hooks and 'bool managed_admission_ready(' in n
assert 'managed_enrollment_ready(' in g and 'managed_enrollment_ready(' in p
assert 'pristine_first&&first_' in g and 'matching_binding(first_->binding,member)' in g
stage=n[n.index('bool managed_admission_ready('):n.index('std::optional<personal::State> acquire_managed(')]
assert 'current_anchor(&binding)' in stage and 'live_transport_world()' in stage
assert 'native::observer_action_binding(lease)' in stage and 'party_rollback::managed_enrollment_ready(' in stage
assert 'party_runtime().admission_ready(' in stage and 'endpoint->native_guest_party_members()' not in stage
assert 'lane->admission_ready(' in n and 'share_base(a,live)' in n
fixture=(r/'tests/first_managed_enrollment.cpp').read_text()
assert 'gate.managed_enrollment_ready(owner,base,*primary,true)' in fixture
assert 'gate.managed_enrollment_ready(owner,base,key,false)' in fixture
assert 'gate.managed_enrollment_ready(owner,bad_base,*primary,true)' in fixture
print('MANAGED_ADMISSION_READY_SOURCE_OK exact staged member, primary pristine reservation or armed group, independent same-stock lane')
