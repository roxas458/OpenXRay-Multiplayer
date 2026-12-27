# Remote member proof dependency (Windows)

This is the narrowly scoped cryptographic owner-binding prerequisite for
remote checkpoint preflight. It is not a switch to Internet/native gameplay.
The local same-PC fixture and its existing admission and custody gates are
unchanged.

## Local owner consent and stable records

- The host creates an invite only on explicit local consent using
  `enroll_host`. Windows CNG generates independent random member (128-bit)
  and secret (256-bit) values. The host credential is stored in the current
  Windows user's Credential Manager (Generic, local-machine persistence,
  **not** all users or roaming). The record includes the exact stable
  campaign, manifest and member. Store targets are derived only from these
  checked identifiers. A cooperating writer lock and exact readback prevent
  silently replacing an existing different credential.
- The one-time local display/export API returns a 96-character lowercase
  hexadecimal invitation. Treat this as a password: deliver it privately
  out of band to the intended guest; never include it in game logs, URLs,
  network packets, settings, save files, pasted bug reports or public
  messages. Clear the UI buffer after consumption. It is not a player ID.
- The guest verifies the locally mounted world and selected remote offer,
  then explicitly imports the invite as a **temporary** in-memory
  credential. This does not enroll any state in the guest vault. Only after
  mutual authentication and another explicit local consent may the caller
  persist that same guest credential via its exact live Grant. Returning
  players use the stable scoped vault record; the host must select an
  explicitly approved local roster of credentials, not authorize arbitrary
  IDs supplied by a peer.
- `revoke` requires the exact local profile, campaign, member and role
  plus local consent. Subsequent use of a revoked durable credential denies.
  Secret bytes are moved and zeroed when no longer owned. Windows is the
  supported provider; other platforms fail closed instead of substituting
  an unverified random or hash implementation.

## Wire proof and transfer contract

A selected remote checkpoint offer must have the original
`checkpoint_bound` basis and its actual content SHA-256 digest (or a
combined checkpoint/mounted-world SHA-256 digest). The exact full canonical
Offer, digest, member ID, independent guest and host CSPRNG nonces, and
distinct purpose label are included in every HMAC-SHA256 proof. The
bounded OM v1 packet carries only the token, member, nonces and MAC.

The guest first checks the host MAC; the host checks the guest MAC; the
guest then checks a separate host confirmation. Each state machine is
one-shot, expires before confirmation, and is tied to a single actual
transport lifetime and the local owner thread. Replayed proofs, wrong
offer/base/digest/identity, missing or invalid credentials, inconsistent
or retired links and invalid packet bounds are rejected.

The distinct transport key derived from the exact authenticated transcript
can sign/verify bounded transfer bodies including direction and nonzero
serial. A peer holding a captured old proof cannot forge a new handshake
or a changed transfer frame. The transport must also enforce its exact
packet opcode, serial/offset/ack ordering and one live/pending connection
per approved stable member; invoke `grant(scope, link)` for that same live
transport before accepting each frame. Only after these independent
checks and the full local import/digest/content checks may the caller
expose the verified transfer result. This dependency does not itself
load a save, execute Lua, create an actor, grant inventory or admit a
native gameplay player.

This is authentication/integrity, **not encryption or forward secrecy**.
A plaintext private-LAN relay can observe packet contents; no Internet
exposure or remote native gameplay admission is authorized by this change.
The Windows CNG and Credential Manager fixture includes exact reciprocal
MAC checks, scope substitution, replay, retired links, invalid direction
and payload tampering, but manual Windows build/runtime validation is
still outstanding. No build, CI, CTest or game was launched during this
source-only change.

## Returning member discovery

The local consenting owner can enumerate the exact role/campaign/manifest's
stable IDs (`members`), not secrets. Only the application's exact Windows
Credential Manager prefix is inspected, and each record is re-read against
the requested manifest and binding. A malformed record denies the complete
roster; absence is distinct from failure. The roster is limited to three
managed guests. Host enrollment fills unused places only; a returning member
can reuse the existing invitation through explicit local re-copy
(`recover_host_invitation`) without replacing the existing secret. A locally
remembered guest credential can be loaded by its exact stable member ID
after the mounted-world proof, independently of any new invitation.

## Native Host menu without a development launcher

On a Windows CoP installation select **Host** and **Shared Campaign** from
the native Cooperative menu, then start a new game or explicitly reload the
intended stock save and make an ordinary save. The explicit menu host's
legacy story bridge binds only loopback, leaving the selected LAN address
and UDP port available to the separately authenticated checkpoint listener.
This does not enable any development observer/custody flag.

An actual canonical stock writer of a known unmarked world may allocate a
new cryptographically random campaign directory under the current Windows
user's `LocalAppData\OXRMP-Host-Private-v1`; its private `transfer`
folder and campaign scope record are protected by the same current-user-only
ACL provider as remote import. The actual native lineage marker is claimed
by the original writer, and only its exact original object/journal witness
and verified subsequent disk export can become a join checkpoint. A
marked native save reopens only its exact already seeded campaign
directory and stable mounted-world manifest. A missing, foreign, modified
or unverified scope cannot silently create another campaign. Selecting Host
in an ordinary world that has not been observed by the native new-game or
load hook requires a real reload, not a synthetic lineage.

This path cannot export a coherent shared preflight if ordinary Ready
guests are already attached. The legacy same-PC fixture and its explicit
launcher-owned membership/managed-player gates stay unchanged. It creates
no remote actor or inventory and does not resolve the remaining native
remote participant handoff. Windows runtime validation is still required.

## Native managed owner continuity

The actual native Registry exposes a narrow future approval hook only for
an independently installed, already registered managed owner. The signed
remote request must still be live and refer to precisely the transport
lifetime of that actor's existing observer-control lease. Its
checkpoint-bound selection and the live actor lease must share the exact
native source base, campaign, world and stable member, despite the
distinct wire observation bases. The host checks the actual marked writer
proof, independently mounted-content digest, exact private exported image
SHA-256, current owner-approved durable host credential and immutable
personal checkpoint group containing that exact member once. No absent
returning group creates a first starter kit.

The genuine registered controller and complete private native stock ruck
are revalidated around these checks; the only supplied owner mark is the
one belonging to that actual managed role in the Registry. A checkpoint
reader, temporary credential, local file, peer GUID or separate unrelated
observer cannot satisfy it. The current isolated checkpoint-transfer
Endpoint has no such native Registry row or observer lease. Its request
therefore remains pending; this does not promote the lane into normal
play or authorize a synthetic mark.

### Explicit saved member selection on one Windows PC

Use **My saved member** in the existing cold-title Cooperative join panel.
The local mounted campaign/map identity is compared with the current
offered host snapshot before the local Windows credential roster is
enumerated. If exactly one verified saved member exists, that explicit
button selects it. If two or three different saved identities exist,
choose the corresponding individual button. The displayed short ID
matches the first twelve hexadecimal characters of the stable public
member portion of its invitation (not its secret key); the same ID is
shown when remembering the profile. The exact full member identity, not
the displayed ordinal or short string, is retained on click.

The actual offered campaign, mounted proof and local credential roster
must still match at selection and authentication. No first/random
profile is substituted on failure. Only the chosen credential enters
the actual signed handshake. A same-member duplicate connection is
still refused by the host. An involuntary automatic reconnect instead
continues using the exact previously admitted member and never displays
the chooser or selects another person's local identity. Closing the
panel, cancellation, endpoint/campaign changes or timeout discards the
unconsumed selection. Source guards and fixture cases cover this choice;
Windows native menu/runtime validation remains manual.
