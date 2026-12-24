# Read-only NPC presentation in a client-only map stage

The new optional **ON v1** stream belongs to the existing loopback drop-in observer, not normal OX gameplay. Only a guest launched with the explicit local map-check flag, `OXRMP_LOCAL_STATIC_MAP=1`, advertises the ENet connect-data capability and receives this stream. With no confirmed scene-capable observer the host does not scan mesh paths or build scene images. No new request is sent to an older host. A legacy v18 observer can still complete its normal preflight on an upgraded host. Both directions remain read-only; NPC meshes never receive game object IDs.

The host samples the actual online objects and their original mesh names alongside its complete native NPC scan. The same canonical incarnation IDs and known poses feed each sample; only living stalkers/mutants with an existing mesh under `actors` or `monsters` participate. Only a numeric local-asset fingerprint, position and heading are sent: no basename/path, script, spawn section, save bytes or engine packet import. Empty, dead or withdrawn rows remove previous standing meshes. Health, dialogue, AI, corpses and remote physical collisions are **not implemented** by this stream.

Each reliable page contains at most 20 rows; an entire generation is assembled before any reader can see it. At most one immutable in-flight batch per peer; slow peers skip obsolete generations before accumulating backlog. Old scope, incomplete stage, rollback, disconnect and stale scans cannot be mistaken for an up-to-date pose. An unrefreshed presentation expires after 1.4 seconds. The existing preflight's 60-second lifetime is unchanged.

The dedicated native map-stage owner calls `remote_npc_display::Scene::update(peer, verified_offer)` only after it has loaded local geometry and verified the host ticket/campaign, exact local target map, host checkpoint and the installed world. The owner calls `clear()` **before** unloading spatial/renderer resources. `Scene` additionally refuses a local server, stock-ready gameplay, a story/current actor or an independent ALife. It registers only an `IRenderable` in the renderer's spatial index, not a `CAI_Stalker`, not a collision body and not a script object. It resolves the host fingerprint against installed OGF files within the two local directories only; missing/ambiguous assets are skipped. The nearest 32 visible-range candidates (150 m) are kept, interpolated without extrapolating and withdrawn when they leave. A one-shot static resource check releases the scene in the startup callback and cannot prove that frames were presented; sustained observation requires the explicit native frame owner described below. Per-NPC stock AI, exact animation, physics, cross-host combat and independent player admission remain separate requirements.

`ctest -R verified_live_npc_scene` exercises 53 synthetic native-capture rows across real ENet connections: multiple pages, atomic swap, two different clients, new pose/model, death, loss of a complete scan, expiry and rollback. It also checks a full 256-slot roster (255 alive) sampled by a host running at 10 FPS and rejects duplicate slot incarnations across pages. It is not a two-copy Windows graphics test.

## Persistent local spectator (experimental)

Subsequent native map-stage work can retain the verified loopback ticket while
stock geometry is mounted. A new scene-capable observer advertises NPS2;
NPS1 remains NPC-only and an ordinary v18 preflight receives neither stream.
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
