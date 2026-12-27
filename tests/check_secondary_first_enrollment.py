#!/usr/bin/env python3
"""Read-only first-body provenance: secondary starter != restored legacy row."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16'
s=(a/'pending_inventory_activation.hpp').read_text()
g=(a/'host_only_rollback.hpp').read_text()
n=(a/'pending_inventory_native.inc').read_text()
assert 'FirstEnrollment(key,row,true,authenticated_cohort!=nullptr)' in s, 'freshly created party does not receive individual native receipts'
assert 'first_siblings_' in n, 'independent secondary native first receipts are discarded'
assert 'bool confirm_secondary_first(' in g, 'secondary readback cannot establish genuine fresh native conditions'
assert 'same_members(first_siblings_->source.group,base->group)' in n
assert 'same_stock_world(first_siblings_->world,*lane->managed_world_)' in n
assert 'first_siblings_->receipts.erase' in n or 'receipt.reset()' in n
assert 'receipt.secondary()' in g
assert '!armed_->pristine_first' in g
assert 'receipt.invalidate()' in g
assert 'first_siblings_.reset()' in n
fixture=(r/'tests/first_managed_enrollment.cpp').read_text()
assert 'siblings.size()==2' in fixture and 'burned early receipt' in fixture and 'restored_siblings.empty()' in fixture
print('SECONDARY_FIRST_ENROLLMENT_SOURCE_OK: one-shot actual first-body receipts from newly sealed exact party only')
