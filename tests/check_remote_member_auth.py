#!/usr/bin/env python3
"""Read-only checks of the scoped remote-member proof dependency."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
header=(root/'core/include/oxrmp/remote_member_auth.hpp').read_text()
native=(root/'core/src/remote_member_auth.cpp').read_text()
assert 'BCryptGenRandom' in native and 'BCRYPT_USE_SYSTEM_PREFERRED_RNG' in native
assert 'BCRYPT_SHA256_ALGORITHM' in native and 'BCRYPT_ALG_HANDLE_HMAC_FLAG' in native
assert 'CredReadW' in native and 'CredWriteW' in native and 'CRED_PERSIST_LOCAL_MACHINE' in native
assert 'CRED_TYPE_GENERIC' in native and 'ERROR_NOT_FOUND' in native and 'CredFree' in native
for name in ['class Credential','class Grant','class Host','class Guest','struct Scope','struct Frame',
             'enroll_host','enroll_guest','import_invitation','export_invitation','CredentialPtr','host_to_guest','guest_to_host']:
    assert name in header,name
for proof in ['bootstrap::wire::pack','scope.content','guest_nonce','host_nonce','constant_equal',
              'credential_current','scope.offer.token','same(scope_,scope)','link_.same(link)',
              'std::this_thread::get_id()','handshake_ms','std::move(key)']:
    assert proof in native,proof
assert all(x in native for x in ['"host-proof"','"guest-proof"','"host-confirm"','"transport-key"','"application-frame"'])
assert 'return false; // no cryptographic provider' in native
assert 'std::random_device' not in native and 'printf(' not in native and 'Msg(' not in native
assert 'volatile std::uint8_t' in native
# The new proof is not a permission to bypass existing local/native gates.
bridge=(root/'adapters/openxray16/bridge.cpp').read_text()
assert 'address=="127.0.0.1"' in bridge and 'dropin_local::opt_in()' in bridge
legacy=(root/'net/src/observer_action_impl.inc').read_text()
assert '!observer_loopback(event.peer)' in legacy
cmake=(root/'CMakeLists.txt').read_text()
assert 'core/src/remote_member_auth.cpp' in cmake and 'bcrypt advapi32' in cmake
fixture=(root/'tests/remote_member_auth.cpp').read_text()
assert 'wrong_digest' in fixture and 'wrong_link' in fixture and 'replayed' in fixture and 'tampered' in fixture
print('REMOTE_MEMBER_AUTH_SOURCE_OK current-user durable credential, exact mutual scoped HMAC proof, authenticated payload dependency; no native gate relaxation')

# Read-only exact local persistence proof used BEFORE the first actual native
# role ACK (or signed late-first ACK). No silent recreation of a revoked key.
assert 'friend bool guest_persisted_current(const CredentialPtr&,const Grant&)noexcept;' in header
proof=native.split('bool guest_persisted_current(',1)[1].split('Host::Host(',1)[0]
for exact in ('credential!=grant.credential_', 'credential->role()!=Role::guest', '!grant.live()',
              'read_local(Role::guest,credential->binding(),stored)',
              'constant_equal(stored,Access::key(*credential))', 'wipe(stored.data(),stored.size())'):
    assert exact in proof,exact
for forbidden in ('write_local(', 'persist_guest(', 'enroll_host(', 'enroll_guest(', 'CredWriteW', 'return true;'):
    assert forbidden not in proof,forbidden
for expected in ('!auth::guest_persisted_current(guest,*receiving)', 'CHECK(auth::guest_persisted_current(guest,*receiving));',
                 '!auth::guest_persisted_current(saved_guest,*receiving)', '!auth::guest_persisted_current(host,*receiving)',
                 'auth::revoke(auth::Role::guest,profile,campaign,invite->member,true)'):
    assert expected in fixture,expected
print('REMOTE_MEMBER_PERSISTED_ACK_SOURCE_OK exact authenticated local key readback, guest-only, live grant, revocation denied')
