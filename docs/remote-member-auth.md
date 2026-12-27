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
