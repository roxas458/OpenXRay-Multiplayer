# Native persistent guest atmosphere (OV6)

OV6 is an optional presentation subscription scoped to the current native
recipient (Offer, grant, world generation, native actor/client birth, member,
verified OV1 actor sequence). It does not change NPSB, OV1–OV5, the legacy
weather packet, stock Ready, game admission, or a Game clock. An older host
ignores the optional request, and the host never sends OV6 to unsubscribed
clients.

* The host publishes the actual `CEnvironment` current cycle, descriptor
  fingerprints, rendered sky clock/factor, game-day clock/factor, weather
  effect and remaining duration, and optional actual stock shelter objective.
  The sample must equal the latest host-only canonical environment record and
  belong to the current open world generation. Duplicate revisions cannot
  refresh a lease. Monotonic source age at send plus local receipt age bounds
  interpolation and expiry. The immutable BP joining baseline is not live
  weather evidence.
  A newer peer can explicitly opt into disposable latest snapshots on ENet
  channel 2, rather than replaying obsolete weather through the reliable
  control queue. An old peer keeps the original reliable OV6 operations.
  The latest lane rejects oversized/wrap-to-reliable packets and drops a
  snapshot that overtakes its verified actor observation; an earlier
  reliable snapshot cannot replace an accepted latest frame. This remains
  presentation, not an authority for shelter or damage.
* The native persistent Viewer owns separate private stock `CEnvDescriptor`
  copies. Both descriptor keys must resolve inside its already mounted local
  catalog. The normal stock environment presentation pass uses the verified
  bracket exactly once; selector/time state is restored, and resources are
  released only after the renderer drains. If the receipt/asset is missing,
  expired, or incompatible, its HUD explicitly identifies local-only sky.
  This projects native sky/rain/fog/light presentation and observed WFX, not
  identical stochastic lightning/rain particles,
  simulated emissions, stock story scripts, radiation, shelter enforcement,
  or damage.
* The optional host-zone census observes live `CCustomZone` against the
  exact stock CSE/ALife/graph registry and actual `CCF_Shape` center/radius,
  with the real five-state native phase. No raw object IDs are sent. The
  bounded nearest set is ephemeral observation, not an exact collision shape,
  detector visibility, damage or interaction permission. Incomplete/unknown
  evidence is distinct from a complete empty selection; duplicate geometry
  identities are refused. A proven host-local, non-story transient excluded by
  the stock SP server from A-Life and absent from its registry is skipped. A
  missing, mismatched or contradictory row still invalidates the census.
  Unsubscribed hosts do not scan zones for OV6.
* A new optional OV6 operation 8/9 carries up to eight nearest actual
  stock **currently playing looped idle particle groups**, separately from
  zone phase. The host witnesses the original completed `CParticlesObject::Play`
  generation, actual applied world-space zero-velocity parent transform,
  actual registered renderer group type/name, `IsPlaying`, and the matching
  canonical stock `CCustomZone::m_pIdleParticles`/configured name. It does
  not create an effect because a zone is nearby or has an idle state.
  Finite, moving, stopping, unsupported or hidden-renderer sources are
  refused. Resource names are never supplied by the peer. The stream sends
  only opaque play birth, exact local-library fingerprint and bounded
  transform; selects the nearest groups within the available unreliable
  MTU after normal sky/contact, and expires particle observations at 1s
  including host source age. Old OV6 bytes and peers remain unchanged.
* The persistent Viewer resolves the fingerprint against the **installed
  renderer particle group library** before native creation, rejecting
  missing/ambiguous assets and the wrong actual visual type/name. A separate
  versioned C capability on the exact already-loaded renderer resolves the
  actual group and all its primary and flagged play/birth/death child
  effect definitions before calling stock model creation. It rejects a
  duplicate or same-named standalone effect shadow, absent/empty definitions,
  malformed or unbounded group headers, and looped free birth/death children
  (the original renderer otherwise aborts on those). Older renderers without
  the query deny this optional projection rather than using a new vtable
  slot or cross-backend private layout. This is a dependency/header preflight,
  not a parser for adversarial retail particle programs. The Viewer owns
  a detached `IParticleCustom` renderer instance and its genuine native
  visual bounds, advances only the local renderer frame, and stops/releases
  it on withdrawal, expiry, owner's change or viewer teardown. No stock
  `CParticlesObject`/`CPS_Instance` is created and there is no guest anomaly
  scheduler, damage or gameplay object. This visualizes the same active
  installed asset, not a byte-identical particle simulation or phase.
  OV6 operations 10/11 additionally observe finite original stock
  awaking, blowout and accumulation group `Play(false)` completions, not
  the zone phase. Each copied actual play birth carries the applied parent,
  finite auto-remove lifetime (at most five seconds) and measured event age.
  Only the bounded recent same-world source from the current canonical
  zone is eligible. Up to four native slots in each of 512 zones are inspected
  before selection by each recipient’s actual position: activity on the far
  side of the map cannot evict this player’s nearby effects. The peer still
  receives at most four records, within its existing packet budget.
  Renderer-side finite-group dependency preflight must
  agree on that exact native stock lifetime. A fresh event is presented
  once, with bounded local native renderer catch-up for at most 500ms of
  observed age; initial/older/replayed serials are ignored. When more than
  two real new births coincide in one renderer frame, only budget-deferred
  exact still-current births wait; their first age window can only shrink.
  Missing/changed/expired source, no local asset or one taken attempt
  permanently retires that birth. Old visual rows are removed before
  allocating the next budget. Local visuals
  retire on source omission, age, original finite lifetime or ownership
  withdrawal, and share the exact owned scene transaction. This is authored
  effect presentation, not exact host random particles or an authority for
  damage/light/sound. Unsupported standalone effects, sounds, light,
  physics, detection and artifact inventory remain separate. Native guest Echo activation is not yet supported: the managed
  gear state refuses detector slots, and the original `CCustomDetector`
  requires the current stock view/entity and global player HUD; no fake
  reveal is performed.

Verification targets: `native_atmosphere_codec`, `native_atmosphere_enet`,
`tests/native_atmosphere_owner.py`, existing `environment_tests`
(scope, interpolation and expiration). These portable transport/owner tests
use local fixtures, not a loaded retail map. The actual host and Viewer source
must also compile against the pinned full engine; real Windows/GOG scene
rendering and campaign play are separate acceptance tests.

The persistent Viewer also admits the installed map's original `level.env_mod` after exact bounded chunk validation (CoP 0x15/0x16), then uses the stock `CEnvModifier::load` and `CEnvironment::lerp` for local fog, color and distance modifiers. The owner swaps in the private rows for one actual native environment pass and restores the previous vector. Missing file is an exact empty local set; invalid/unavailable data keeps the old map out and is labeled unavailable. This is local installed map presentation, not cross-peer asset parity or synchronization of emissions, damage, particles or ambient sound scripts.
