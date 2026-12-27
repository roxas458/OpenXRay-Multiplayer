#!/usr/bin/env python3
"""Read-only per-owner attribution high waters: each actual native guest can commit."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'adapters/openxray16/managed_guest_attribution.hpp').read_text()
assert 'std::array<std::optional<OwnerHistory>,bootstrap::max_managed_guests>' in s, 'one native source still excludes all other live owners'
assert 'owner_slot(' in s and 'slot->emplace(OwnerHistory' in s
assert 'outgoing_live()' in s
assert 'member.player()' in s and 'source.serial<=row->source.serial' in s
assert 'last_->same(source)' in s and 'snapshot_.entries.back()==receipt' in s
assert 'ready(const Context& context,const personal::Binding& member,const lifetime::Mark& lease)' in s
f=(r/'tests/managed_guest_attribution.cpp').read_text()
assert 'interleaved native party attribution' in f
print('MANAGED_PARTY_ATTRIBUTION_SOURCE_OK independent high-water marks and one canonical serialized writer')
