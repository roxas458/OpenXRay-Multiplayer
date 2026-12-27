# Matched native host preparation owner (development fixture only)

See [the explicit local matched native build and preparation-only launch procedure](native-guest-matched-build-ru.md).

The normal xrGame overlay, menu, launcher, Solo and Free Play do not install
this owner or change their stock iteration/packet paths. This optional source
fixture requires all three explicit build switches:

- `--prepared-guest-actor`
- `--native-guest-lifecycle-fixture`
- `--native-guest-runtime-fixture`

The last switch is rejected without the first two. A matched full native
engine rebuild is required; it is not a standalone xrGame binary overlay.
The existing optional Game resource fixture may be built alongside these.

Even in that matched development build, the host owner requires both
`OXRMP_HOST_NATIVE_GUEST_PREPARATION_FIXTURE=1` and
`OXRMP_HOST_NATIVE_GUEST_RUNTIME_FIXTURE=1`, the existing explicit local
loopback observer/action flags and a current host-configured member pairing
for the exact pending verified NPSB offer. Ordinary Ready campaign players
are excluded. No stock client connect is sent or simulated. A stock
direct-single host, actual live story actor ID 0, reciprocal locally
connected owner, actual initialized ALife/game state, one stock local client,
same Level and exact live private Body grant are required. No stock-connected independent guest, ALife membership, gameplay admission,
NPC script execution, damage, HUD or quest reward is enabled by these flags.
Optional native participant fixtures may construct a protected, detached CActor
through the exact native ownership checks.

### Managed Join convenience

In the explicit managed local development guest frontend, **Check host / F2**
remains strictly read-only. Once the package and matching local assets are
verified, the separate **Join managed co-op (test)** button retains a single
pairing intent bound to the exact checked offer and locally provisioned member.
The Viewer sends the existing pairing request automatically only after actual
map/renderer validation and the first current control receipt. If a WAN-delayed
claim outlives its 650 ms permit or its response could not be queued, the same
locally verified candidate intent may be sent on a newer permit of the same
offer/grant, at most eight total sends within five seconds. The host latches one
candidate decision and reserves an approved member, then binds only when the
first real affirmative response is queued. A definitive denial never becomes
an acceptance; an already bound member only gets an idempotent response on a
fresh permit, not another enrollment. The client recognizes answers for any
actually sent window of this one intent. The request does not itself create a
second native actor, personal inventory or Ready player.
Host native admission/custody gates remain independent. Other test/spectator
paths retain manual P, and a failed initial send permits a new deliberate P
if the same verified offer and member are still current. Changing the member
or package requires a fresh host check. Rejoin also retains its separate
verified successor/group requirements.

### Development party provisioning

The optional local `guest.party` file beside the existing protected
`guest.member` config extends only the development fixture: the same session
GUID (exactly 32 lowercase hexadecimal characters), immediately followed by
2–7 distinct 32-character member GUIDs, including the `guest.member` member
exactly once. The bytes are concatenated without whitespace or separators. Without this file the original single provisioned
member is unchanged. An individual guest may select its own already
provisioned member using `OXRMP_LOCAL_MEMBER_ID` (same GUID syntax); the
default remains the base member. Ambiguous, malformed, duplicate or
unprovisioned identities fail closed. This is not a remote enrollment or
launcher feature.

One exact Endpoint borrow and stock lifecycle Gate cover all independently
prepared rows. Each row has a fresh native client, CSE ID and birth mark,
exactly paired to its own socket/body/member. Stale or departing members
are removed individually before a successor can use the same local member.
A remaining member preserves its native row and descriptor, and a fresh
reconnect requires a new lease/native lifecycle. The matched native
developer path now stages additional managed bodies only with the exact
sealed configured party, durable admission evidence, current independent
previous-body ACK/solver/custody and prospective physical ownership checks.
A third body waits for the second body's actual solve and acknowledgement.
Legacy and body-only paths remain single-active; shared legacy world/gear/weapon mutations are fenced when multiple guests
are present. Exact per-owner private medicine and consumption have a
separate complete-party readiness stamp and deferred verified debit;
read-only inventory refresh remains separate. No Ready or complete gameplay permission is
inferred from a prepared row. This is not a verified retail four-player
simulation.

The Level owner calls the new runtime after the current native
`PendingResidents` collision/feedback step. The nomination must be the same
body/socket/Offer/session/world/level and host-local pairing. The native
Registry is attached to the exact stock lifecycle Gate **before** its frame
allocates a real dormant candidate client/CSE. Its seed is from native
collision-backed host movement, not a remote claimed pose; stock absence
proof checks both actual ALife and Level object maps before and after the
native server map insertion. An optional Game descriptor is captured only
through the actual current stock Game and ALife time manager. It is not a
remote or fabricated clock.

The owner cannot refresh a descriptor from an unreported step. A temporary
rate-limit/send miss can defer all native/descriptor refresh only while the
last successfully reported sample is less than 150 ms old, the same native
Body and current paired transport grant are still proven, and the stock
lifecycle Gate remains active. Defer never resets that sample timestamp. The native Registry is refreshed
only on a **new** successfully reported sample (not repeatedly at render FPS).
Current host-local binding is still revalidated each owner frame and native
proof callback; this fixture has not been performance-qualified.
Invalid body movement, freeze/barrier, owner change, stale pairing or expiry
retire the native stage, rather than resurrect a prior descriptor or create
a second body under one grant.

## Isolation and teardown

The optional source patch filters the exact staged IClient/CSE pointers,
not peer IDs, out of stock gameplay iteration/search, player-name/player
state lookup, ordinary entity enumeration and game lookup. Direct single
stock send delivers to the local game regardless of ID, so while a stage
exists that direct channel accepts only the actual host's stock client
ID. Process event/update/save/spawn deny staged sender/receiver/parent and
direct stock ownership callbacks fail before touching a staged row. Queued
stock connection/player-state callbacks cannot promote the dormant candidate
or replace the actual direct-single host. Delayed source/destination lookups
and nested detach/activate/destroy paths reject exact staged IDs before stock
assertions or object mutation; explicit-ID spawn collision cannot claim the
tracked dormant row. A nested stock child link into a dormant row is an
invariant failure, not a reason to run recursive stock destruction. Stock
connection export also excludes the staged row via the existing Gate.
No new stock packet route is installed. Internal server map/monitor identity
queries remain unmodified for exact native Registry ownership.

The runtime tears down its native Registry before clearing private Bodies
or releasing the endpoint borrow. The independent stock Gate may already
have closed all native rows; the empty Registry can detach without resolving
old native pointers. Otherwise stale native owner anchors fail closed. The
endpoint reset callback must synchronously destroy the Registry before
releasing the borrow ticket, while owner mark remains valid. Reentrant
active frame destruction, wrong-thread callbacks or missing teardown receipts
are refused. Fixture-only non-vetoable violations abort rather than leave
stock/client dangling pointers. Direct stock client destruction/disconnect
with a staged pointer is rejected *before* retirement could free an
argument still held by the native caller.

## Verification and remaining boundary

- Portable host-owner tests cover exact destruction/release/mark ordering,
  missing anchor, repeated close, foreign thread, reentrant active-frame
  destruction refusal and bounded no-refresh deferral.
- The existing actual stock Registry/PlayersMonitor Gate fixture covers
  candidate-only, reserved pre-map, post-map, committed and refresh teardown.
  The added native party case also asserts two independently prepared stock
  clients/CSEs under one Gate, exact one-row departure, new-client reconnect
  and group inverse. That case requires the matched native test target.
- Strict portable ENet tests exercised two different locally provisioned
  sockets, one borrow, independently acknowledged role envelopes, selective
  departure/rejoin and shared state convergence under 200 ms RTT, loss
  and duplication. Transport role tests do not confer actual native admission.
- `tests/check_native_guest_runtime_overlay.py` and the existing lifecycle
  source check verify exact pinned source contexts and operation ordering.
- Initial host-owner native Level and eight stock TUs compiled against the
  pinned engine with the explicit actor/Game/lifecycle/runtime overlay.
- The follow-up queued-stock-callback and explicit-ID guards were checked
  with the integrated all-options source compositor (including dormant
  Game/tasks/physics). Runtime, lifecycle, Game, task and physics source
  checks passed together. Actual stock native compilation then passed
  `game_sv_base.cpp`, `xrServer.cpp`, `xrServer_Connect.cpp`,
  `xrServer_CL_connect.cpp`, `xrServer_process_event.cpp`,
  `xrServer_process_event_reject.cpp`, `xrServer_process_event_activate.cpp`,
  `xrServer_process_event_ownership.cpp`, `xrServer_process_event_destroy.cpp`,
  and `xrServer_process_spawn.cpp`, each as a serial native TU (-g0).
  The full combined optional engine has not yet been linked or run.

The actual CoP start-to-drop-in run with these optional native owner hooks,
guest CActor spawn/physics/Game/HUD admission, native gameplay scripts,
normal Windows binary packaging and two-copy Windows integration remain
unproven. This is intentionally not exposed in normal builds and must not
be advertised as playable shared-campaign admission.
