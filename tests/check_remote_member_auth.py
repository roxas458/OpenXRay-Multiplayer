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

# New IP admission grants only a scoped, encrypted, unpersisted member key;
# pairing does not itself authenticate the saved world or unlock gameplay.
pair=native.split("namespace pairing {",1)[1].split("Grant::Grant",1)[0]
for exact in ("BCRYPT_ECDH_P256_ALGORITHM","BCryptSecretAgreement","BCRYPT_KDF_HASH",
              "BCRYPT_CHAIN_MODE_GCM","BCRYPT_INIT_AUTH_MODE_INFO","BCryptEncrypt","BCryptDecrypt",
              '"guest-ready"','"compare"','"credential-key"','"credential-iv"','"credential-aead"',
              'scope.content','image','f.guest_key','f.host_key','scope.offer.token','credential_current(cred)',
              'link.alive()','now-started<window_ms','!consent','s.stage=0','Role::guest,false,std::move(secret)'):
    assert exact in pair,exact
assert "Bytes out{'O','E',2" in pair
for forbidden in ("export_invitation(", "import_invitation(", "persist_guest(", "write_local(", "enroll_host("):
    assert forbidden not in pair,forbidden
route=(root/'net/src/checkpoint_vpn.hpp').read_text()
for exact in ('PairingRoute','private_lan(remote)','GetBestRoute2','row.NextHop.Ipv4.sin_addr.s_addr!=0',
              'a->Luid.Value==row.InterfaceLuid.Value','IpDadStatePreferred','remote&~mask','matches==1'):
    assert exact in route,exact
wire=(root/'net/src/checkpoint_transfer_impl.inc').read_text()
ep=(root/'net/src/checkpoint_transfer_endpoint.inc').read_text()
assert 'checkpoint_pair_attempts.size()>=6' in wire and 'count>=3' in wire
for exact in ('row.pairing_member||!route||!checkpoint_attached_current()','route->same(*row.pairing_route)',
              '*row.pairing_member!=frame->member','checkpoint_same_pair_route(remote,checkpoint_guest_pair_route)'):
    assert exact in wire,exact
assert 'p_->checkpoint_pairing_credential!=credential' in ep and 'row.pairing->approve(authoritative,true' in ep
host=(root/'adapters/openxray16/remote_checkpoint_host.hpp').read_text()
for exact in ('auto_ip_approval_{}','auto_ip_approval_=false','if(!consent)return false','auto_ip_approval_=true',
              'fresh_[n]&&!copied_[n]','copied_[slot]=true','next_ip_approval_=now+std::chrono::seconds(2)'):
    assert exact in host,exact
probe=(root/'adapters/openxray16/remote_join_probe.hpp').read_text()
assert probe.index('if(!mounted_current(true))return false;')<probe.index('begin_checkpoint_ip_pairing(selected,mounted_->witness().digest,true)')
assert 'checkpoint_ip_pairing_credential()' in probe and 'authorize_checkpoint_transfer' in probe
cohort=(root/'net/src/checkpoint_native_load_vote_impl.inc').read_text()
for exact in ('pending_pair=0','bool(pending_pair)!=exact_pending','out.size()+skipped!=checkpoint_peers.size()',
              'row.native.phase!=CheckpointNativePhase::idle','row.pending_link','checkpoint_same_pair_route(peer,row.pairing_route)'):
    assert exact in cohort,exact
fixture2=(root/'tests/checkpoint_transfer_enet.cpp').read_text()
for exact in ('pending_pair.code==pair_reader.checkpoint_ip_pairing_code()', 'not_pending_id',
              'pair_reader.authorize_checkpoint_transfer(*pair_offer,content,paired,true)',
              'pair_reader.received_checkpoint_transfer()->member().player()==pair_invite->member'):
    assert exact in fixture2,exact
for exact in ('wrong_host.accept_ready(*xd,2004)', 'damaged->tag[0]^=1','!badtag_guest.accepted',
              '!pair_host.approve(fresh_host,false,1007)','!pair_guest.accepted(*wire_issue,1011)',
              'auth::persist_guest(paired_guest,*pg,true)'):
    assert exact in fixture,exact
print("REMOTE_IP_PAIRING_SOURCE_OK explicit private route, mutually scoped ephemeral P256 with comparison, one-use encrypted member; OM, exact roster, durable guest readback and native acceptance remain independent")
