#!/usr/bin/env python3
"""Read-only private treatment proof before the next owner-step publication."""
from pathlib import Path
r=Path(__file__).resolve().parents[1];a=r/'adapters/openxray16';s=(a/'pending_inventory_native.inc').read_text();h=(a/'managed_supply_hooks.hpp').read_text()
assert 'bool managed_medicine_custody_current(' in h, 'missing private medicine custody proof'
assert 'bool medicine_custody_current(' in s
f=s[s.index('bool medicine_custody_current('):s.index('bool checkpoint_managed(')]
for token in ('view_thread_==std::this_thread::get_id()', 'custody_.owns(owner)', 'view_life_.same(owner)', 'bag_life_.same(bag)', 'guest_story::same_owner_scope(*view_scope_,exact)', '!pending_first_', '!world_busy()', 'managed_world_->stock_load', 'managed_world_->scene_birth', 'custody_.base_source()'):
    assert token in f, token
assert 'view(exact)' not in f and 'view_(' not in f
assert 'party_rollback::actions_blocked()' in f
assert 'if(auto* lane=for_scope(exact))return lane->medicine_custody_current(exact,owner,bag)' in s
print('MEDICINE_CUSTODY_SOURCE_OK exact owner-thread native bag before new motion, no additional gameplay authority')
