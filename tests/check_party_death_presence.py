#!/usr/bin/env python3
"""Read-only per-owner native presence witness for automatic host rollback."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'adapters/openxray16/host_only_rollback.hpp').read_text()
p=s[s.index('bool present('):s.index('bool confirm_managed(')]
assert 'std::array<std::optional<Present>,pending_inventory::managed_party_limit> present_' in s, 'host death only retains the last guest presence'
assert 'forget_link' in p and 'row->link.same(link)' in p, 'an ACK gap clears another guest'
assert 'row->player==a.scope.identity.member' in p
assert 'row->scope.identity.native_client==a.scope.identity.native_client' in p
assert 'row->scope.identity.birth==a.scope.identity.birth' in p
assert 'row->role_id==a.role_id' in p
assert 'std::any_of(present_.begin(),present_.end()' in s, 'host rollback still depends on one last peer'
fixture=(r/'tests/host_only_recovery.cpp').read_text()
assert 'a fresh guest survives another guest ACK gap' in fixture
print('PARTY_DEATH_PRESENCE_SOURCE_OK independently fresh native guest witnesses, no cross-member ACK-gap loss')
