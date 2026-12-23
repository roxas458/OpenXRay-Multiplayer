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

The record contains a validated section name, native ID and graph/node, position, body yaw, torso yaw/pitch/roll and health. These are **server-entity** observations rather than proof of the most recent rendered animation. This is a local callable adapter, not yet invoked by the normal frame loop. No admission, transport, packet dispatch, guest entity, camera or second AI simulation is created.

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
