# Remote-only client entry: native CoP boundary

The local preflight **does not start a client, select a new level, or run a second ALife**. It now reads the guest installation's mounted level folders (the same four files used by stock `Level_Append`); the host's exported snapshot alone cannot establish that the guest has even those resources. The four-file map check is not a content match. A separate local check compares the two stock CoP world IDs; geometry, mod scripts and actor state are still not verified. A map inside a currently unmounted archive is reported as *not mounted*, not "missing from disk". No arbitrary target is passed to the filesystem: the adapter must match exactly one existing local folder, names are restricted to ASCII letters, digits, hyphens and underscores, and only four fixed children are queried. No `Level_ID`, archive mounting, downloads or native network packets.

### Independent local spawn and game-graph identities

The guest looks up **only** the already registered `$game_spawn$/all.spawn` in the stock VFS. It opens a private read-only local handle; registered uncompressed archive entries must refer to the same file the engine already has open. No peer can supply a filename or archive, and the engine's read cursor is unaffected. Pending rescans, other game modes, unavailable/replaced/oversized files, and compressed outer VFS entries remain unverified; no decompressor or archive mount is invoked. The format probe accepts only CoP AI v10, five normal top-level chunk IDs, a 44-byte spawn header (chunk 0), and a matching embedded graph GUID in chunk 4. It makes seven small reads totaling 112 bytes, never reads entities or scripts, and compares the two GUIDs against the exact host offer already checked. Matching IDs are not byte-level equality of the whole graph, a loaded world, or Ready.

`tests/run_native_world_asset_guid.py` compares these IDs with real `xrCore` memory chunks, `CALifeSpawnHeader`, `GameGraph::CHeader`, and the actual registered VFS file in an isolated synthetic CoP asset. It tests matching, mismatched and unavailable installations without running a retail game. The portable `world_asset_guid` test also covers truncation, duplicate or compressed header chunks, unsupported versions and mismatched graph IDs.

## What pinned stock e973013 actually does

| Phase | Observed call | Consequence for one-host co-op |
|---|---|---|
| Start | `CCC_Start` sends null server options for client-only. `CLevel::net_start1/2` create and start an xrServer only when server options are nonempty. | A client-only role doesn't create a simulation. Supplying `server(.../single/alife)` on the guest is the opposite of the intended mode. |
| Connect | `CLevel::net_start_client2`: in-process `psNET_direct_connect` uses `Server->create_direct_client()` and `Server->Update()`. The normal remote branch calls `Connect2Server`. | A serverless guest can't use the in-process switch. Its ENet preflight does not create, authenticate or synchronize a stock gameplay session. Existing native authentication remains untouched. |
| Map | `net_start_client3` takes the native transport's map/version and calls `Level_ID(...,true)`; on success it clears `deny_m_spawn` **before** `Load`. `IGame_Level::Load` selects the map, loads collision/render/objects, sets local `bReady`, captures input and registers frame/render callbacks. | Neither calling stock Load directly nor treating local `bReady` as party admission is safe. `Level_ID(...,false)` can also mount archives and notify `OnAssetsChanged`, so the diagnostic does not use it. |
| SP UI and quests | `InitializeClientGame` invokes `Load_GameSpecific_After`: the ordinary non-dedicated path creates a level script process. SP `CLevel::OnFrame` can update tasks; `UpdateTasks` evaluates each objective and can commit terminal outcomes. `CUITaskWnd` reads the local task manager. `game_cl_Single::SetGameTimeFactor` unconditionally uses `Level().Server`. | A serverless guest needs presentation-only level initialization and a host-journal view. Just selecting the SP class or removing one null access cannot disable local quests, rewards and simulation. |
| Receipt | Native start later sends the ordinary M_CLIENTREADY. A custom co-op guest also needs a distinct host-bound avatar, accepted world revision/level/epoch and an isolated backpack. | Nothing in this probe emits native or OXRMP gameplay-ready. A checked file or successful map lookup never grants ownership of the host's story actor. |

### Executable checks without retail assets

```sh
python3 tests/native_stock_client_entry.py engines/openxray16
python3 tests/native_stock_client_entry.py engines/openxray16 --ubsan
ctest --test-dir build -R remote_level_entry --output-on-failure
```

The Python fixture compiles, unchanged from the pin, `net_start1/2`, `net_start_client2/3` and the SP time-factor setter against explicit doubles. It exercises a successful client-only map stage with no local server, missing map/disconnected branches, the in-process local-server assumption, and the unchanged local host path. A checked fake server pointer reports the absent-server access without invoking undefined behavior. It never authenticates a real client or loads an actual map. The C++ test separately covers missing, incomplete, duplicate, large and invalid folder listings, with no lookup outside enumerated local paths.

Remaining milestone: isolate/reuse the graphics/collision load stages while all guest-side stock gameplay callbacks, scripts, input and ordinary Ready are suspended; independently witness the actual mounted world identity and distinct controlled companion before any gameplay frames. This document and probe do not claim that such a loader exists.
