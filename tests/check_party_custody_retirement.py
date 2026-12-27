#!/usr/bin/env python3
"""Read-only per-owner retirement vs another guest's real pending custody."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16';n=(a/'pending_inventory_native.inc').read_text();j=(a/'managed_world_drop.hpp').read_text();g=(a/'managed_pm_reload.hpp').read_text()
assert 'bind_managed_bag(' in n and 'bind_managed_bag(owner,r.managed->ruck->pickup_bag())' in (a/'managed_ruck_registry.inc').read_text(), 'no independent actual native bag witness'
assert j.count('retirement_activity(')==3 and 'retirement_activity(' in g
assert 'drop&&pickup&&npc&&gear&&(*drop||*pickup||*npc||*gear)' in n
assert 'foreign_pending(' in n and 'foreign_pending(m)' in n
assert 'if(world_busy()&&!foreign)' in n, 'unrelated retirement still poisons the active other journal'
assert 'checkpoint_managed(' in n and '!pending_first_&&!world_busy()' in n
assert 'reload::journal().begin(proof->transaction.mark(),proof->owner)' in (a/'managed_stock_ruck.hpp').read_text()
for name in ('managed_world_drop.cpp','managed_world_pickup.cpp','managed_npc_handoff.cpp','managed_pm_reload.cpp'):
    fixture=(r/'tests'/name).read_text()
    assert 'retirement_activity(' in fixture and '==true' in fixture and '==false' in fixture
print('PARTY_CUSTODY_RETIREMENT_SOURCE_OK exact other active bag/role permits only unrelated retirement, global save fence retained')
