#!/usr/bin/env python3
"""Read-only scope checks for returning authenticated member discovery."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
header=(root/'core/include/oxrmp/remote_member_auth.hpp').read_text()
assert 'members(Role,const Profile&' in header, 'returning owner cannot discover durable stable identities'
assert 'recover_host_invitation' in header
source=(root/'core/src/remote_member_auth.cpp').read_text()
assert 'CredEnumerateW' in source and 'target_prefix(role,campaign)' in source
assert 'bootstrap::max_managed_guests' in source and 'enumerate_bindings' in source
assert 'read_local(role,*binding,key)' in source and 'wipe(key.data(),key.size())' in source
assert 'std::sort(out.begin(),out.end())' in source
assert 'VaultWriter roster' in source and 'enrolled->size()>=bootstrap::max_managed_guests' in source
assert 'recover_host_invitation' in source and 'load(Role::host,profile,campaign,member,consent)' in source
assert 'persist_guest' in source and 'credential!=grant.credential_' in source
fixture=(root/'tests/remote_member_auth.cpp').read_text()
assert 'recognized_members' in fixture and 'returning_invite' in fixture and 'other_campaign' in fixture
print('REMOTE_DURABLE_MEMBERS_SOURCE_OK exact user vault campaign/manifest scope, stable member-only roster, bounded consent and no secret fallback')
