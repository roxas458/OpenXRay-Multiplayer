# Read-only NPC presentation in a client-only map stage

The new optional **ON v1** stream belongs to the existing loopback drop-in observer, not normal OX gameplay. Only a guest launched with the explicit local map-check flag, `OXRMP_LOCAL_STATIC_MAP=1`, advertises the ENet connect-data capability and receives this stream. With no confirmed scene-capable observer the host does not scan mesh paths or build scene images. No new request is sent to an older host. A matching v19 observer can complete its normal preflight; older incompatible OX builds are rejected. Both directions remain read-only; NPC meshes never receive game object IDs.

The host samples the actual online objects and their original mesh names alongside its complete native NPC scan. The same canonical incarnation IDs and known poses feed each sample; only living stalkers/mutants with an existing mesh under `actors` or `monsters` participate. Only a numeric local-asset fingerprint, position and heading are sent: no basename/path, script, spawn section, save bytes or engine packet import. Empty, dead or withdrawn rows remove previous standing meshes. Health, dialogue, AI, corpses and remote physical collisions are **not implemented** by this stream.

Each reliable page contains at most 20 rows; an entire generation is assembled before any reader can see it. At most one immutable in-flight batch per peer; slow peers skip obsolete generations before accumulating backlog. Old scope, incomplete stage, rollback, disconnect and stale scans cannot be mistaken for an up-to-date pose. An unrefreshed presentation expires after 1.4 seconds. The ordinary preflight remains bounded to 60 seconds; only a separately verified live managed participant may retain its own connection past that limit.

The dedicated native map-stage owner calls `remote_npc_display::Scene::update(peer, verified_offer)` only after it has loaded local geometry and verified the host ticket/campaign, exact local target map, host checkpoint and the installed world. The owner calls `clear()` **before** unloading spatial/renderer resources. `Scene` additionally refuses a local server, stock-ready gameplay, a story/current actor or an independent ALife. It registers only an `IRenderable` in the renderer's spatial index, not a `CAI_Stalker`, not a collision body and not a script object. It resolves the host fingerprint against installed OGF files within the two local directories only; missing/ambiguous assets are skipped. The nearest 32 visible-range candidates (150 m) are kept, interpolated without extrapolating and withdrawn when they leave. A one-shot static resource check releases the scene in the startup callback and cannot prove that frames were presented; sustained observation requires the explicit native frame owner described below. Per-NPC stock AI, exact animation, physics, cross-host combat and independent player admission remain separate requirements.

`ctest -R verified_live_npc_scene` exercises 53 synthetic native-capture rows across real ENet connections: multiple pages, atomic swap, two different clients, new pose/model, death, loss of a complete scan, expiry and rollback. It also checks a full 512-slot roster (511 alive) sampled by a host running at 10 FPS and rejects duplicate slot incarnations across pages. It is not a two-copy Windows graphics test.

## Managed party visual observations

The host's read-only visual capture uses the complete current managed ACK
cohort and the independently verified native body of each participant. Its
older exact-single-body observation remains available for a legacy spectator
or pending observer. A failed complete witness never publishes a partially
visited multi-owner cohort. This does not grant NPC attack, inventory,
sleep, checkpoint or other gameplay authority.

OV9 accepts a newer real local OV8 body observation while the recipient's
last emitted OV4 grant is still on its original pacing interval. The native
body and identity must match exactly, with a live independently acknowledged
role. Missing/stale body proof removes just that managed visual lane instead
of discarding unrelated guests' current equipment observations. Timed rows
carry the older independently observed per-source timestamp. For identical
idle companion poses and props only, advancing solver steps wait until the
existing 250 ms timed heartbeat; changes in gear, health, pose, incarnation,
withdrawal or active clips retain the existing cadence. No delayed source is
made fresh by another participant, and old wire formats remain unchanged.

## Persistent local spectator (experimental)

Subsequent native map-stage work can retain the verified loopback ticket while
stock geometry is mounted. A new scene-capable observer advertises NPS2;
NPS1 remains NPC-only and an ordinary v19 preflight receives neither stream.
The host-only ON v1/type 2 camera frame carries bounded centimetres, yaw, and
pitch from the **actual current story actor view**, inside local CFORM bounds
and at most 16 m from the actor. Local presentation reconstructs its own
normalized, no-roll camera and fixed projection; stale camera observations
expire after 750 ms. There is no remote camera control, gameplay admission,
player spawn, collision body or stock Ready. Invalid/withdrawn scene rows are
removed before draw; large pose discontinuities snap, small changes interpolate
on the shortest angle, and model creation is paced at two per active frame.
The scene object is owned by the map-stage caller, which must call
Scene::apply_camera() then Scene::update() on the main thread before rendering,
and Scene::clear() before unloading the spatial database or renderer.

The log marker **OXRMP: spectator first native NPC main-pass visual submission**
means that a real native render callback has submitted an NPC model to the main
pass. It does not by itself prove pixels were displayed or that the two-copy
Windows/GOG game works. Verify those in the actual game. The process test
verified_npc_scene_process uses separate OS processes for the host, opted-in
camera observer and legacy preflight and verifies movement, withdrawal, and
absence of gameplay membership. It exercises transport, not graphics.

## Host player presentation extension

The ON v1/type 3 optional frame is a separate **singleton host body**, not an
NPC incarnation, local actor, network player ID, or authority assignment. It
carries only an installed actor-model fingerprint, actual host position in
centimetres, and heading. The native host samples its living story actor and
uses the real default visual outfit when no armor is equipped. Guests resolve
the exact fingerprint locally in the mounted actors asset directory; a failed,
ambiguous, non-actor, or missing asset cannot substitute another model. The
scene owns one independent host mesh, blends verified poses, swaps model on
outfit change, removes it on explicit withdrawal/750 ms expiry, and hides it
when a first-person camera is inside its bounds. The host remains visible to
a separate nearby observer, without spawning another CActor or mutating AI,
physics, health or inventory. Weapons, precise actor-specific animations,
flashlight, equipment attachments and interaction are not implemented here.

Capability NPS4 enables read-only NPC+camera+host-body presentation. NPS5 is
reserved for the combined controlled observer and host-body stream; NPS3 alone
does not understand the new frame. Older NPS1/NPS2 observers retain the earlier
NPC/camera stream with no host-body packets, and ordinary preflight remains
unchanged. All combinations must explicitly negotiate their supported streams;
no fallback from a controlled observer to the host's camera. The separate log
marker **OXRMP: spectator first native host player main-pass visual submission**
reports a real render callback, not verified GPU pixels.

The scene process regression checks different host vs NPC positions,
outfit-model changes, withdrawal, and no gameplay membership. For explicit
mixed-build verification, pass the preceding NPS2 test executable as an
optional second argument to npc_scene_process.py. The new host then runs
with the NPS4 guest, an ordinary observer and the prior NPS2 binary in four
separate processes.

Pending observers negotiating `NPS6`/`NPS7` also support a separate [read-only live canonical quest journal](observer-journal-ru.md). It does not turn a map observer into a gameplay actor.

## Other controlled companion visuals (NPS8)

NPS8 adds a separate complete ON v1/type 4 presentation to the existing
controlled observer's NPC, host body, and journal streams. Only an observer
with a current exact private-body grant can receive these frames. NPS1..7
keep their previous capabilities. NPS8 grants no quest, inventory, Use, or
action authority.

The host engine supplies current-frame applied poses from its existing
private native body owner. Each pose has a live exact body/offer/socket
lease checked again by the endpoint, the locally mounted default companion
actor mesh fingerprint, coordinates, body yaw, and walking direction.
The host sends a recipient-specific bounded list (up to six other bodies)
with only a render serial for each body; it never includes the recipient's
own grant serial, a native ID, an ordinary player ID, an NPC ID or a peer's
unapplied input. The host checks lease and grant freshness at send time, even
if the source scan has not yet noticed a departing body. Old source samples
expire after 400 ms; stale observer presentation expires after 750 ms.

The observer owns a separate renderer-only mesh pool for other private
companions. It resolves exact model fingerprints in the mounted actors
catalog (requires skeletal meshes, no fallback), interpolates positions and
headings, paces model creation, relies on native culling and releases
out-of-range/withdrawn models before render. It never creates a CActor,
stock object, collision body or AI. Its own first-person camera is driven
only by its private host feedback, not by these rows. The log marker
**OXRMP: observer first other private companion main-pass visual submission**
reports an actual renderer callback, not verified GPU output.

The test observer_scene_other_companions launches a host and two controlled
observer OS processes with independent sockets. It checks each sees the
other's actual fixture-applied pose and never itself, older read-only observer
gets neither control nor new scene, withdrawal on disconnect without a new
source publication, exact grant/offer validation and fence cleanup. The
fixture is not a two-copy CoP Windows graphics or gameplay test.

## Observed host/NPC animation (experimental opt-in NPSA)

This optional movement-only controlled scene adds grant-bound ON v2/type 5 visual
observations to NPS8. Earlier experimental ON v1/type5 is refused; both
NPSA copies must use the same build. Existing NPS1..9 and action pairing are unchanged.
Launch a movement-only controlled observer on Windows with
`-Mode client -ControlObserver -VisualAnimation` (the host uses the
existing `-Mode host -HostObserverWalk`). Do not combine this opt-in with
`-ObserverActions`; NPSA has no guest actions.

The actual host's installed scene provides at most 16 bounded live/observed
rows (host body first, then active NPC animations), in the same complete
canonical native scan. An active item fingerprint comes from the actual
host actor or NPC's active in-game model. Fire/reload classification requires
the already-active stock in-game item state **and** an observed matching
stock animation blend of that exact model. The packet carries only bounded
position/heading and local model/item/clip fingerprints with a closed visual
category; no damage, ammunition, hit, firing/reload command, animation
callback, model path or stock packet. If the locally installed exact item
asset/bones or cycle cannot resolve, hide the item or retain ordinary
locomotion. Repeated observer snapshots do not restart a one-shot action.

An NPC can receive a separate render-only death pose **only** when the
canonical host row is actually dead and the host still has an observed
local stock death cycle. It expires on absence, and suppresses the older
living projection for its freshness window. No universal death clip is
invented, no ragdoll/physics/corpse interaction is created, and no death or
combat is implemented for private companion bodies. Actual stock actor death
usually invalidates its animation / triggers a host checkpoint boundary; this
overlay does not reproduce those physics or override rollback.

Observation expiry is 500 ms, and the complete row list is tied to the
verified drop-in offer and exact current recipient body-grant serial. A stop
or replacement hides the old overlay immediately, even on the same offer;
a successor grant waits for a new actual host observation instead of
relabeling an older cached image. The new
`verified_visual_overlay` test exercises local clip matching/ambiguity,
actual ENet fixture observations, no synthetic death before the host's
canonical row dies, withdrawal and expiry, old NPS8 behavior, and no action
pairing or gameplay membership. Native source and render types must compile
against the pinned OpenXRay; actual game assets and pixels still require
the two-copy Windows/GOG playtest.

## Settled native NPC corpse projection (experimental opt-in NPSD)

NPSD is a separate, movement-only observer capability. Use
`-Mode client -ControlObserver -VisualAnimation -CorpsePose` with the
existing host `-Mode host -HostObserverWalk`. This option does **not** enable
observer actions or gameplay admission; NPSA remains the earlier animation-only
mode, and NPSB is not part of this feature. Both copies of an NPSD playtest
must use the same test build.

Only an actual, ready, dead native entity with an active sleeping stock
physics shell can contribute a corpse. The host reads the already-calculated
native skeleton, bone visibility, model-space transforms and stock inverse
binds; it never calculates the host's bones or wakes/advances its physics.
For visible physics elements the stock const dynamic transform getter must
agree with the existing rendered world transform within 3 cm / 0.03 basis
units. Missing elements, ambiguous rigs, inconsistent matrices or invalid
root pose are omitted. Only an unchanged quantized pose observed over at
least 100 ms of fresh complete host native scans becomes eligible; movement,
waking, omission or a scan gap clears its settled status. The explicit empty
snapshot also withdraws prior projections.

The bounded ON v1/type 6 stream carries at most four corpses and 64
bones per exact local rig. It has no model or bone-name lookup path, stock
physics state, loot or damage command. Each complete generation is assembled
atomically under the same verified offer and specific recipient body grant;
no old grant's cached image can be relabeled. Unchanged poses require fresh
host observations (400 ms heartbeat), and disappear from the observer after
1200 ms without a completed fresh generation. The local model catalog,
ordered bone hierarchy and both bind matrices must match the rig fingerprint.
The observer allocates only its independent native visual, installs local
per-bone custom callbacks with owned storage, and verifies the calculated
transforms. It unregisters the model and clears all callbacks before release.
The exact corpse replaces the older animated death projection, never creates
an extra stock entity or turns the visual back into an NPC. Out-of-bounds,
withdrawn and mismatched rigs are hidden. The marker
**OXRMP: observer first settled native corpse main-pass visual submission**
reports a renderer submission, not proof of visible GPU pixels.

`verified_corpse_scene` tests the bounded quaternion/pose codec, settled
lifetime and actual loopback ENet delivery against an NPSA observer, including
atomic completion, grant replacement, explicit withdrawal, and expiry. The
separate `tests/run_native_corpse_rig.py` fixture links the actual pinned
stock GL renderer and exercises `CKinematics`, `CLBone` bind calculations,
local pose callbacks, wrong rig refusal and callback teardown on a two-bone
in-memory rig. It is not a retail CoP asset, GPU scene or actual sleeping
ragdoll test. Exact corpse behavior in Windows/GOG remains unverified, and
this projection is not corpse simulation, collision, death rollback or loot.

## Canonical native source completeness and lifetime

Shared Campaign now collects its authoritative NPC roster regardless of the
optional campaign/talk HUD switches. A complete observation is **bidirectional**:
the ordinary stock Level active/sleeping object census must match the actual
direct-single host xrServer entity map, canonical ALife object registry and
exact local scene/CSE birth. The original factory class pairs include the
stalker and all pinned CBaseMonster ordinary species (including the actual
owned psy-dog illusion class); a server respawn template or ALife group
container is not another scene agent. Group members may be removed from
the graph's level registry while online, so the global object registry is
used for reverse completeness rather than a graph-cell or group count.
Unresolved local spawn/despawn, contradictory canonical CSE/scene life,
source birth or duplicate story identity makes a scan incomplete, never a
false empty roster or a partially published replacement.

The stock local game objects supply actual positions, health, names and
visibility; the server's canonical alive/dead state must also agree before
the complete roster commits a life transition. Exact numeric local object
and CSE addresses plus the native spawn frame are owner-only lifetime
evidence, not a received identity or a retained pointer to dereference.
A real replacement gets a new monotonic incarnation even when it happens
to have the same section/name/story ID and reused object number. Ordinary
net_Destroy independently retires the prior lifetime. No foreign ALife
simulation, NPC spawn, position write, script or actor substitution is added.

Living canonical membership is separate from mesh/animation presentation.
Hidden poltergeists and actual psy-dog illusions before appearance do not
publish a fake visible model, and bloodsucker uses the same additional
actual visibility predicate as its original Render call (the applied stock
state, not its desired transition). Revealing an unchanged living NPC does
not issue a new ID or resurrect a dead row. The remote presentation of the
original invisible special particles/effects is still a separate task.
A transient failure withdraws completeness and retries on a bounded cadence
without resetting the lifetime allocator.

This scope covers the original pinned CAI_Stalker / CBaseMonster scene
factory classes: non-agent creatures/traders, offline worlds and arbitrary
new game classes are not synthesized; the current wire/slot capacity remains
bounded. The source regression is
`python tests/check_native_host_story_identity.py [pinned-openxray]`.
It verifies stock factory, online/offline group, life/spawn/visibility and
source composition, not a compiled or retail Windows campaign run.
