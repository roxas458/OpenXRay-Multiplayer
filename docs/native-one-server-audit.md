# A single native host simulation: audit of the pinned engine

**Status: investigation and executable fixture; no guest socket, actor, stock authentication change or game-ready path added.** For the existing local menu preflight, see [the actual launcher](local-dropin-playtest-ru.md).

A guest in a truly shared world should be a client of the host's running server;
it should not start a second `CALifeSimulator`, open a copy of the host's
inventory, or rely on setting the stock game-ready flag.

## What was checked

The source is [OpenXRay e973013](https://github.com/OpenXRay/xray-16/tree/e973013044fd9afcfa4eb214a811988d14b71a0d).

| Boundary | Stock behavior | Consequence |
|---|---|---|
| `xrGame/Level_start.cpp`, `Level_network_start_client.cpp` | The loading sequence has separate host-server and client/map-loading steps. `game_sv_Single::Create` constructs `CALifeSimulator` for `/alife`. | The host can keep its existing simulation. A future guest must load the confirmed local map as a **client**, never run server creation or local game load; review SP code paths assuming local ALife before enabling scripts or input. |
| `xrNetServer/NET_Server.cpp` and `xrGame/xrServer.cpp` | `/single` selects an in-process connection. A single-player game is not advertised as a network game. | Do not remove these boundaries. A local discovery offer from the OXRMP port does not represent an admitted native gameplay connection. Normal Free Play/online services remain unchanged. |
| `xrGame/xrServer_CL_connect.cpp` | `OnCL_Connected` calls `SendConnectionData`. For entities without an existing owner, `Perform_connect_spawn` binds them to the new client and can consume cached client data. An unowned `ASPLAYER` becomes the connecting client's owner. Already-owned objects serialize as remote. | Reusing this as a snapshot could move authority over newly online world entities; if all entities already belong to the host it still creates no guest actor. The fixture below reproduces both cases. |
| `xrServerEntities/xrServer_Object_Base.cpp`, `xrGame/Level_network_spawn.cpp` and `Actor_Network.cpp` | Remote writes clear the local-player flags. Stock actor creation binds `g_actor` and the controlled entity based on local and player flags; stock host-side spawn also forces locality. | Sending the host's actor a second time is not a personal guest actor. Changing flags globally can steal camera/control on the host. |
| `xrGame/alife_graph_registry.cpp` | Registering a directly controlled `ASPLAYER` substitutes the single graph actor used to locate the active level. | A different server-side guest ID/ownership mapping must never replace the host story actor in the graph or in subsequent saves. |

## Next implementable slice

1. Build a **read-only world projection** on the host game thread for one supported object family. Emit stable, parent-before-child object records at a level/revision boundary. Verify against the host registry that export never changes owners, save data or actor flags; fence on host save reload, travel or epoch change. Do not pipe raw guest packets into stock spawn handlers.
2. Build an **isolated guest map-loading adapter** rather than starting `/single/alife`. Show that a loopback client can render *one* projected entity on the correct map with no stock local simulator/quests/rewards, then unload and retry cleanly. Metadata and a menu preview are not this test.
3. Allocate a distinct guest avatar on the authoritative host; validate host actor, guest actor, their inventories and the active graph actor remain distinct through repeated connections and save/reload. Interpret a guest's gameplay inputs only against its assigned avatar. Mark the guest ready only after the actual guest process reports the matching map, own controlled object and initial world revision. Before those tests, leave native admission off.

The project already has ENet and typed local discovery. An extensible projection on this channel avoids pretending X-Ray single-player is a public multiplayer host, but it does not eliminate the need for the guest map loader and native actor binding. Reusing the stock MP transport would additionally require a separately defined game type and compatibility with normal native admission, not a `/single` flag change.

## Reproduce the stock behavior without retail assets

```sh
python3 tests/native_stock_spawn_contract.py engines/openxray16
```

Requires the pinned Git object and a C++17 GCC/Clang-compatible compiler. The test compiles the **unaltered function bodies** of `Perform_connect_spawn` and `SendConnectionData` from that commit with explicit stand-ins for entities, client state and packet recording. It exercises parent ordering, phantom suppression, initial host ownership, a second client with no local actor, and a newly online unowned object. It neither links a complete engine nor runs a retail client.

## First native read-only export: one stalker

`adapters/openxray16/host_stalker_projection.hpp` now exposes `capture` for a **const** `CSE_ALifeHumanStalker` in the running single-player host's `xrServer`. It returns an owned fixed-size record only when the host client is the accepted owner, the registry lookup returns that exact NPC, and the graph GUID, vertex and source level agree. The NPC must be online and ALife-controlled, have no parent or phantom ID, and not carry the stock player/phantom flags. Attached items, inventory, opaque client data, behavior scripts, names and children are not exported. The caller must provide a current owner-thread host revision; the helper does not mint epochs or persistent object identities.

The record contains a validated section name, native ID and graph/node, position, body yaw, torso yaw/pitch/roll and health. These are **server-entity** observations rather than proof of the most recent rendered animation. In explicit local preflight the [typed one-entity stream](local-native-entity-probe.md) calls this projection from the completed stock server update, then copies a detached observation to the network owner. No admission, transport, packet dispatch, guest entity, camera or second AI simulation is created.

`Spawn_Write(packet, FALSE)` on a live entity is not a const alternative: the stock base method marks `M_SPAWN_VERSION` on the source, calls `assign_script_values()`, and includes opaque client data. The human STATE writer also calls its AI brain. The new exporter never calls those paths, temporarily flips flags, steals ownership or clears/restores payloads.

### Native test, not a retail playthrough

Build pinned Linux Debug xrGame with `CMAKE_EXPORT_COMPILE_COMMANDS=ON`. Then run:

```sh
python3 tests/run_native_stalker_projection.py \
  --engine engines/openxray16 \
  --build-dir /path/to/engine-build \
  --library-dir engines/openxray16/bin/x86_64/Debug
```

The fixture constructs a real native stalker, two native client objects, and a real `CGameGraph` from a small synthetic INI/graph. The registry lookup itself is a test stand-in: no gameplay server or network is started. It compares the typed pose with the real stalker's `UPDATE_Write` into local memory, checks its owner, flags, children, processed bit and client-data storage contents/identity before and after projection, rejects invalid inputs, and checks the returned record does not alias source strings. A separate disposable native stalker with a stub STATE payload demonstrates that the real base `Spawn_Write(FALSE)` changes its version flag. No claim is made about executing the stock AI brain or rendering this record on another computer.

## Detached stalker construction: no native spawn

`adapters/openxray16/detached_stalker.hpp` permits a **local engine-thread preflight**, not the creation of a visible NPC. It compares a host sample with independently verified native object origin (`registry_origin::Bound`). The immutable save/campaign/world scope, save ordinal, original server ID, spawn template, kind, class and section must all agree. An unchanged u16 ID alone does not establish an incarnation. The local map must independently confirm both installed world GUIDs, level ID and a valid range of navigation nodes. A stale revision, wrong map or reserved actor ID yields no candidate.

Only an **explicitly locally approved section** whose installed class is the built-in `AI_STL` and which has the constructor's required configuration is accepted. Unknown entries, script subclasses such as `AI_STL_S` and sections with `custom_data` are refused. That narrow filter is intentional: we have not established which, if any, retail/mod NPC sections satisfy it. There is no generic section factory dispatch or script initialization. In non-Master-Gold builds the native editor property catalogue must already be initialized; preflight will not bootstrap it.

The result owns a detached, non-controlled `CSE_ALifeHumanStalker` with no owner, native ID, children, opaque client payload, `LOCAL` or `ASPLAYER` flags. The host ID remains in a separate provenance key; the pose, facing and health are copied by value. Dropping the handle destroys only that test entity. Access requires the same live origin and revision; callers must discard it when observation or map provenance is revoked. There is **no** `F_entity_Create`, `net_Spawn`, `Spawn_Read`, world-registry registration, socket dispatch, inventory copy or gameplay-ready receipt.

The native fixture above now also projects a real host CSE, constructs a **different real stock CSE** from its typed fields with the synthetic local section, and verifies pose/health round-trip, independent ownership and unchanged global actor. Wrong ordinals, campaign/save/graph/map, local or story actor IDs, unsupported classes, custom data, stale/fenced state, malformed sections, bad navigation references and nonfinite positions are rejected. This does not test a retail actor, online AI, rendering or automatic guest entry.

### Two independent native processes: one detached NPC

Optionally run `tests/run_native_stalker_projection.py` with
`--net-build-dir <matching OXRMP_ENET=ON build>` in addition to the pinned
Linux xrGame arguments above. It starts two processes using separate native
object factories, memory and graphs. Only empty phase acknowledgements use
temporary files; the entity identity, position, orientation and health travel
through the real OXRMP loopback ENet endpoints under the guest’s current
read-only offer. The guest has no gameplay ID.

The host projects one real, host-owned stock stalker. A diagnostic visitor
in the guest validates the current offer and an independently provided local
allowlist/save-origin permit before constructing a detached stock CSE. Two
pose samples update **the same CSE**; a tombstone removes it, and the old
save cannot admit an unrelated stock allocation occupying precisely the same
numeric ID. The test only allows that replacement after fencing both ends
and independently installing a new checkpoint origin. No stock spawn packet,
ALife insertion, scene render, AI, player attachment or damage dispatch is used.

The small graph, INI sections, checkpoint ordering and host registry lookup
are fixture data; this is not a real CoP campaign save, real running
`xrServer`, Windows gameplay, or proof of a retail NPC life cycle. The
visitor is not called by the retail game. Do not retain native references
beyond a visitor callback; the next poll may retire the object.

### Why the stock stalker importer is not a movement bridge

The pinned engine's two stock writers (`CAI_Stalker::net_Export` and the
CSE update) start with health. The corresponding client importer expects two
other fields before health and updates commerce, team, dialog, visibility and
enabled state as well as movement. Do not copy the CSE packet, fill absent
fields with zeros, or call that importer with a reduced typed pose.

There is genuine stock transform interpolation: `CCustomMonster::UpdateCL`
uses `net_update::lerp` and applies an interpolated pose to a live, non-
animation-controlled monster. That is not an isolated motion API. The stock
stalker also runs object handling, sound/script and animation callbacks,
agent memory, and physics. A `Remote()` flag alone neither disables those
effects nor proves a particular scene object lifetime. Our typed observation
has no authoritative stock simulation timestamp. No data are put into a
scene NPC's stock queue; no game object health, inventory or AI is changed.

The read-only two-process fixture instead links the real `net_update::lerp`
from xrGame to sample successive verified detached poses at an explicit
blend fraction. It checks halfway position and facing, rejects invalid
fractions, removes the sample after despawn, and starts a fresh track on
a new checkpoint. The stock interpolator does not set torso roll, so the
preview does not expose a fabricated interpolated roll. This is a numeric
test and diagnostic, **not an NPC moving on screen**. The build fixture also
checks the pinned active source contracts and reads the real host CSE
update prefix from its own valid native packet.

### Narrow witnessed remote stalker AI fences (not gameplay admission)

The optional native overlay now guards two decision-making paths: starting
or enqueueing the local object planner in the client/scheduled update, and
running the scheduled agent, perception, enemy and memory updates. The guard
can apply only inside an explicit synchronous scope for that exact stalker
on the engine thread. It rechecks the peer ticket, native scene-birth
evidence and live remote object. A local host, legacy co-op, normal MP,
demo, client with CALife, a look-alike/reused slot, or a worker thread
cannot opt in. With no scope, stock behavior is unchanged.

This is not a replacement for the native tick and does not add a caller
that starts a scene, schedules gameplay or arms a scope. The stock
interpolator/render path, queue maintenance, animation/lifetime callbacks,
sound, physics, inherited updates and inventory update are deliberately
preserved. That means scripts/animation callbacks and previously queued
jobs still need a separate lifecycle design; the ready gate remains closed.

Run `python3 tests/native_remote_stalker_tick.py <pinned-engine> --build-dir <xrGame-build>`.
The test compiles the actual modified stock planner/perception blocks, checks
that render, scheduling and teardown code outside them was not rewritten,
exercises scoped/default/nested/foreign-thread roles with fixture evidence,
and compiles the complete patched `ai_stalker.cpp` with the native build flags.
