# Remote-only client entry: native CoP boundary

For controlled observer testing use the [matching local full-source Windows kit guide (Russian)](windows-observer-test-ru.md); the xrGame-only overlay intentionally cannot enable that renderer capability.

The default local preflight **does not start a client, select a new level, or run a second ALife**. It now reads the guest installation's mounted level folders (the same four files used by stock `Level_Append`); the host's exported snapshot alone cannot establish that the guest has even those resources. The four-file map check is not a content match. A separate local check compares the two stock CoP world IDs; geometry, mod scripts and actor state are still not verified. A map inside a currently unmounted archive is reported as *not mounted*, not "missing from disk". No arbitrary target is passed to the filesystem: the adapter must match exactly one existing local folder, names are restricted to ASCII letters, digits, hyphens and underscores, and only four fixed children are queried. No `Level_ID`, archive mounting, downloads or native network packets.

### Independent local spawn and game-graph identities

The guest looks up **only** the already registered `$game_spawn$/all.spawn` in the stock VFS. It opens a private read-only local handle. A registered archive entry must refer to the same file the engine already has open. No peer can supply a filename or archive, and the engine's read cursor is unaffected. Pending rescans, other game modes and unavailable/replaced/oversized files remain unverified. No archive is mounted by the diagnostic.

Loose or stored (uncompressed) files use seven short reads totaling 112 bytes. For a compressed outer archive entry the full source build can optionally use `oxrmp_local_lzo_exact_v1` in the already-loaded `xrCore`. The client does **not** link/import a new codec or DLL. The standard one-DLL overlay paired with the original xrCore reports packed IDs as unverified. No need to unpack game data to play the existing modes.

The optional export uses the bounded LZO routine already linked into xrCore. Both the caller and export enforce at most 32 MiB compressed, 64 MiB uncompressed and 128:1 expansion; the verified file offset and compressed extent must fit. Any decoder error, actual-size disagreement, checksum mismatch against the registered stock CRC, incomplete read or changed source leaves the IDs unverified. The read runs once per explicit check, off the UI thread, not every frame. Before displaying it the menu rechecks the same registered source. It does not interpret entities, execute scripts, write game data or grant entry.

The format check accepts only CoP AI v10, five normal top-level chunk IDs, a 44-byte spawn header (chunk 0), and a matching embedded graph GUID in chunk 4. Matching IDs are not byte-level equality of the whole graph, a loaded world, or Ready.

`tests/run_native_world_asset_guid.py` compares these IDs with real xrCore memory chunks, CALifeSpawnHeader and GameGraph::CHeader, against a synthetic loose asset and a synthetic stock-registered compressed archive. With `--require-packed` it requires the optional export in a rebuilt core; use `--require-base` with the original core to require the refusal path. The fixture checks CRC and exact output, bounds, handle identity and the engine's archive cursor. No retail data or gameplay. The portable world_asset_guid test covers truncation, duplicate or compressed internal header chunks, unsupported versions and mismatched graph IDs.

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

### Optional one-shot native map resource check (same PC)

Start the host normally in its prepared private session. From the repository directory, start
the client with the **same** session name and the additional client-only switch:

```powershell
.\tools\start-local-dropin.ps1 -Mode client -Session pair -StaticMapCheck
```

On the guest title screen open Co-op → Shared Campaign → **Check host**, then
**Check map loading** (RU: «Проверить загрузку карты»). The latter stays disabled without
a matching complete host offer, the checked private export, an independently verified local
spawn/graph ID pair, and an already mounted level. If a packed archive cannot be checked
with the installed xrCore, the button stays disabled; do not bypass the check. The
live offer expires or is revoked if the host changes/disconnects; check the host again.

This opt-in path uses the application's own create/destroy lifecycle and a short-lived
serverless CLevel. It loads the trusted local level INI, validates the level header, loads
real CFORM/static indexes and renderer resources using the pinned engine's own operations.
Only the three stock CoP levels are eligible. The checker refuses missing main renderer
chunks and checks the stock collision file size, bounds, finite vertices and triangle
indices before handing that same reader to the native loader. Modified CFORMs with
embedded custom cache trees are unsupported. The renderer still expects an intact
local installation; this is not a validator for every byte of modded level assets. No archive is mounted or downloaded.
On completion the app returns to the main menu; reopen Co-op to see the result. The
stock renderer/collision code may create a cache under the private client profile.
The socket stays an observer, `bReady` remains false, and no player, native network
owner, second A-Life, stock object spawn, input handler or guest save is started.
The typed host NPC mesh consumer is visited **only after** the live offer, world IDs,
mounted folder and nonempty native collision model still agree; it is released before
the map is unloaded. This step does **not** present a gameplay frame, control a
companion, or prove that a second Windows instance displays a shared NPC.

`python3 tests/native_static_surface.py engines/openxray16` compiles the resource
sequence extracted from the pin against explicit services and checks rejection paths.
The live loopback test `dropin_menu_local` checks ticket transfer and revocation without
a gameplay member. Retail map load/unload, display and playable entry still require
separate testing with the licensed CoP installations.

### Optional source-built host camera spectator

A matching full source build can go beyond the one-shot map test. Its private
client process must request the distinct spectator option:

```powershell
.\tools\start-local-dropin.ps1 -Mode client -Session pair -Spectator
```

The standard `xrGame.dll` mod-only overlay does **not** contain the additional
renderer capability needed for this mode, so its spectator button remains
disabled. Use a matching pinned full build with the host-camera protocol changes
and the patched, shared GL/R4 renderer. No additional engine DLL is included in
the standard overlay. Original stock renderer modules are never replaced or loaded
by a peer. If the matching capability, local verified level or fresh host camera
is unavailable, the observer is refused rather than silently starting a local game.

Open Co-op → Shared Campaign → Check host → Watch host camera. While connected,
the native Device owns FrameMove, camera matrix processing, RenderBegin, DoRender
and RenderEnd/Present. A private game-thread observer updates the verified camera
and visual-only host NPC projections; a separate native render callback draws the
stock map. The original CLevel never runs its frame, stock gameplay render,
actor input, AI or scheduler. Esc returns to the title. A stale/changed offer,
disconnect, map mismatch, invalid camera or device reset requiring precache
also closes the viewer. Weather rendering uses the guest's existing local sky
assets for now; this does not synchronize gameplay weather, actors or quests.
There is no walking, interaction, equipment, quest turn-in or gameplay admission.

The capability waits the stock renderer's HOM and Details tasks before leaving
the camera callback and drains render graph task owners after drawing and before
removing visual meshes. This matters when an inactive/minimized window, lost
device or skipped first reset frame means the usual Render path does not wait.
The capability is dormant in ordinary play, is checked against the exact active
renderer instance and uses no stock ABI/vtable changes. The observer detaches
its own callbacks/input and releases models before the stock level destructor
unloads camera, sound scene, spatial resources and renderer.

`python3 tests/native_spectator_frame.py engines/openxray16` compiles the actual
generated renderer seams and viewer owner against explicit task/frame/asset/input
spies under UBSan. It checks refusal, skipped renders, stale frames, task drainage,
Escape and disconnect teardown. Test results are source-level lifecycle checks:
real rendering / GPU present and ordinary GOG/Windows gameplay still require a
licensed two-copy playtest. This is read-only spectator work, not playable co-op.

### Optional private host-body movement observer (matching renderer v2)

For a same-PC **experimental movement test**, choose separately and explicitly:

```powershell
.\tools\start-local-dropin.ps1 -Mode host -Session pair -HostObserverWalk
.\tools\start-local-dropin.ps1 -Mode client -Session pair -ControlObserver
```

These are separate processes using the previously prepared private profiles.
The stock overlay and older spectator-only renderer v1 cannot open a controlled
viewer; the normal `-Spectator` read-only host-camera path remains distinct.
Use the Co-op Shared Campaign menu, Check host, then Control private body (test).
The client first verifies its local map and the current exact host snapshot,
loads real local static geometry and renderer resources, then requests one
private host CSE body. While awaiting an accepted body/camera, the viewer shows
only a waiting message (up to six seconds), with renderer camera tasks disabled.

WASD and relative mouse input send normalized axes and requested look to that
one verified pending lease only. All positions, accepted yaw/pitch and health
are taken from actual host feedback. The guest eye is the acknowledged foot
position plus a fixed 1.55 m visual offset, only if local collision bounds and
vertical clearance agree. No freecam, local teleport, position prediction or
fallback to the story actor camera exists. Loss of input focus clears motion;
Escape, stale/replaced body grant or changed host offer returns to the title,
releasing the typed view and renderer. There is no local actor, native gameplay
Ready, weapon/combat/quest input or simulation. The body is a private host
movement experiment, not a fully playable network character.

`native_spectator_frame.py` now additionally exercises the actual viewer owner
against control receipt/input/renderer task spies, including delayed/missing
body feedback, no camera render during wait, normalized diagonal keys, yaw
wrapping, neutral input on focus loss and grant replacement. Actual two-process
pending-body simulation is checked separately by the native host tests.
No claim of a rendered Windows scene, mouse capture on a retail installation or
campaign-ready guest is made without a real two-copy playtest.

### Explicit private actions and one-medkit inventory test

This is an additional same-PC, source-built **test**, not the normal CoP HUD or
the guest's retail backpack. Both roles must opt into private actions in
addition to the host-body movement observer:

```powershell
.\tools\start-local-dropin.ps1 -Mode host -Session pair -HostObserverWalk -ObserverActions -PrivateInventory first
.\tools\start-local-dropin.ps1 -Mode client -Session pair -ControlObserver -ObserverActions
```

`-PrivateInventory first` is host-only, for the intended newly invited member.
It is not a request to replace an existing profile or reissue supplies. For an
existing member with an exact previously sealed group checkpoint, use the
host's explicit `-PrivateInventory returning` mode instead. Without
`-PrivateInventory` do not assume there are any private items. Controls do not
write or transfer the story actor's stock backpack.

After the verified host body is available, press **P** to request pairing of
the actual local guest profile. Pairing is requested once per grant and unconfirmed pairing expires after five seconds. Only an accepted current pairing enables
actions. **E** asks the host to resolve a nearby interaction; an NPC talk
request is not a quest completion and still needs host confirmation.
**I** requests the current host-confirmed private medkit count (0 or 1).
**G** requests dropping that private medkit only after a known count of 1;
**F** requests picking up a nearby permitted private medkit only after a
known count of 0. If the count is unconfirmed or the last result doesn't allow
the action, inspect again with I. Host validation, not the client UI,
decides whether an action is permitted. No stock item ID, arbitrary target,
direct script call or guest inventory mutation is sent by these keys.

The screen shows only the latest scoped host response and its confirmed
private medkit count, never an optimistic local update. While a request is
pending, old counts are hidden; held keys do not repeat actions. A missing
response is not automatically retried, and the panel clears on pairing loss,
grant replacement, map changes or disconnect. A timeout without a definitive
response requires reconnection rather than an automatic retry. Normal
spectator and movement-only modes send no pairing or inventory requests.

These lifecycle/UI and wire tests do not certify rendered retail Windows
inventory, quest completion, generic ground loot or a fully admitted co-op
character.

### Authenticated remote checkpoint import (private staging only)

The remote byte receiver can now hand an immutable **checkpoint-only** authenticated transfer to a separate private importer. The guest independently supplies the mounted world/graph profile and content SHA-256, the selected offer and exact local member, and a still-current authenticated transport witness. The importer rejects a mismatched digest, offer, member, byte count, baseline FNV receipt or stock CoP ALife version. It uses only the already-loaded optional bounded safe xrCore LZO reader (`oxrmp_local_lzo_exact_v1`), with the existing 32 MiB compressed / 64 MiB decoded / 128:1 envelope, to inspect inert stock source chunks before writing. The actual stock source spawn GUID and marked campaign lineage must match; an OXTA attribution world, when present, must also agree. Graph/content identity is independently checked from mounted local resources; the stock source does not encode every world/level proof needed for native admission. No unsafe stock RTC decompressor or ALife deserializer is invoked. One-DLL kits without the safe export refuse remote imports.

Windows `cache_root(stock_saves)` selects the current user's actual LocalAppData known folder, creates a fixed sibling private cache with a protected current-user-only DACL, and verifies owner/ACL on any existing directory (no permissions rewrite). All remote packages use separately generated private session leaves, never a peer path, stock save directory, or same-PC transfer candidate. Limits cover both byte budget and session count; there is no automatic deletion of previous committed imports. The image and canonical metadata are verified byte-for-byte, and a new candidate marker is published **last**, never replacing an existing file. Failed attempts clean only their own exact generated artifacts. Separate game installations under one Windows account share the protected cache, but each import receives its own generated session. If simultaneous guests contend for the cache publisher, the disk worker waits for at most ten seconds while the exact live authenticated receipt remains current; cancellation, invalid ACLs, malformed lock files and quota failures remain refusals. No profile is created/replaced by this cache operation. A verified import remains a private value, not a local stock load ticket or gameplay authorization. The menu must retain authenticated transport pulses while a bounded worker imports the bytes, and must independently recheck the returned import before any further permitted action. Native gameplay, actual stock load and remote rejoin still require separate evidence and manual validation.

### Explicit remote static map handoff (full Windows source kit)

A separate explicit **Open verified map** action can now transfer the *same* authenticated checkpoint-only Endpoint, verified private import and independent mounted-content witness from the title into a one-use restricted native CLevel. The client does not open the `.scop` checkpoint with the stock ALife loader. It resolves the installed local map through the existing safe static resource acquisition, including the stock level header, checked local CFORM reader, native collision/render resources, and the same exact effective mounted resource descriptors. The owner revalidates the private candidate bytes, owner/member/offer and its separation from the actual current `$game_saves$` alias before native dispatch, before acquisition, and before handoff. No solo save or profile path is created or overwritten.

The native route uses a fixed local lifecycle sentinel, refuses an absent/already consumed reservation, and selects deny-only frontend construction before the actual CLevel task/HUD managers. It retains no local stock Game, Server, actor, A-Life, stock Ready, or stock input controller. Before the native route is queued, an explicitly requested authenticated one-shot loading reservation is obtained on the same checkpoint link. The owner checks the still-live completed transfer against the retained immutable bytes and actual cache separation, begins the bounded no-gameplay hold, then performs potentially slow independent private disk/content checks before native `KERNEL:start`. This separate reservation covers the synchronous constructor, local map geometry acquisition and texture upload without extending ordinary receipt freshness. No generic completed proof or queued pulse may authorize the loader while that hold is active.

After real map acquisition and upload, the owner revalidates the private disk and independently mounted source under the same reservation, then sends a new signed challenge bound to the exact installed scene mark before polling any queued network packet. Only the fresh authenticated response permits a renewed completed transfer and native handoff request; stale pulses cannot revive the old transfer proof. This handles expected slow Windows loads without exposing a stock ALife reader to network bytes or granting gameplay. The owner waits for the host's exact signed handoff, compares the retained immutable image and scene, and retires both loading and install marks plus the socket on disconnect, changed proof/map, timeout or Escape. No full cache image read is repeated during ordinary waiting frames; the full byte checks already occurred under the distinct loading hold and gameplay would require its own fresh exact proof. Renderer v2 remains camera-disabled; the waiting screen does not render a freecam or expose gameplay actions. A confirmed handoff is an exact transport receipt for this installed scene, **not** native gameplay entry or a host actor. Remote gameplay still needs the actual native role bridge and Windows two-copy validation. Neither the old same-PC control path nor a raw stock load can substitute for this handoff.

### Launcherless marked host location continuity

An ordinary local CoP stock reader retains its inert marked campaign identity and exact registry readback even if the player selects **Host** only after loading through the title. No private directory, guest inventory or network endpoint is created by that solo read. A selected launcherless host must resolve the same current-user campaign directory and preserve an existing marker when writing; an unavailable or broken marked campaign cannot silently become an unmarked save.

For a marked launcherless host with no actual guest bodies or durable private-member namespace, the original accepted guide/level callback runs first. The real exclusive stock arrival writer then verifies the complete canonical destination registry, quest journal, source/target graph and exact immutable stock bytes. The local reader consumes only that generated arrival image across the actual source/destination CLevel lifetime; the loaded marker, registry, world, actor and graph/node must all agree. On a fresh verified destination owner frame, a single new exclusive `oxrmp_cp_154_...` writer feeds the existing canonical package publisher with the new native epoch/level. The old package is fenced, no prior solo save is overwritten, and a new remote checkpoint offer can be opened manually only after the new local publication succeeds. This path never recreates a guest or automatically grants remote gameplay, and still needs manual Windows campaign-transition validation. A separately verified dormant group can now follow the same route as described below.

### Exact dormant private group after a marked stock rollback/load

A real local CoP stock reader retains the exact bounded image receipt and actual loaded scene/graph/registry marker even if the player selects **Host** afterwards. When a launcherless host has no physical guest owners, no Ready peers, no newer published package and the existing live custody provider is unused, the next actual canonical local host writer may recover the complete immutable personal group associated with **that loaded checkpoint**. The protected campaign store must contain every and only the independent member profiles represented in the group. Each row has a still-approved stable member ID, exact current profile revision and supported restorable managed state; an approved but never enrolled invitation may have no profile. Missing/corrupt/extra physical profiles, an uncertain pending profile, a changed roster/revision or unavailable native owner refuses publication.

The source group and complete profile-file census are revalidated under the same OS store lock as the atomic no-overwrite publication of the new common checkpoint group. Individual player profiles and the old group are unchanged. Only the newly completed canonical stock writer and its new image receipt may name the new common package; no remote file is loaded or guest body created. This is a one-shot post-load recovery for closed private custody, not continuing live group capture. Once a newer package is published the old reader cannot authorize another copy. Active or retiring native-group travel and actual remote guest gameplay remain gated until native per-member retirement, capture and restoration are proven.

### Dormant party continuity through the actual native location route

After loading a real marked common checkpoint (before publishing a newer package), a launcherless host may also carry that exact closed private group through the original stock travel path. Before travel freezes the endpoint and clears the actual reader receipt, the owner captures the complete current protected roster/revisions under the actual native source scene/load, target profile, route nonce, changer and transaction. The gate permits the native stock guide dialogue but requires no physical/retiring private owner, no pending native custody and no Ready peers. At the real exclusive arrival writer's successful verified disk readback, the source native reader serial and exact route proof must still match. Only then is the unchanged entire private group atomically copied to that writer's actual destination level/receipt/size under the same Store lock. Stable personal IDs, items, condition and known survival values do not change with a level. The source group and personal profiles are never rewritten.

The exact group, credentials and revisions are checked again at native destination pin/input, actual completed stock load, and the fresh owner writer gate. The destination's existing dormant recovery then names the new actual canonical writer/package; the original arrival group remains an immutable recovery point. If verification fails or a state cannot be restored (such as an active legacy/transient drug continuation), travel/publication is refused rather than inventing replacement gear or correcting a value by guess. No previously published package or active/retiring gameplay group can use this dormant shortcut; load its verified common checkpoint first. No remote gameplay role or automatic reconnect is claimed.

### Authenticated actual native guest frontend and movement

The full matched native Windows kit can reuse the same existing Prepared guest CActor, protected body, captured native Game and first-eye camera owner used by the same-PC Viewer. A verified static-map install alone still has no actor. After the fresh post-load challenge, a separately authenticated canonical live Offer and exact actual native actor descriptor plus Game clock are required. The shared frontend verifies and creates/retains the real native resources once on the current CLevel, with that actual install mark and original authenticated checkpoint-link mark. It never feeds the imported save to stock ALife, creates a story actor, issues stock Ready or calls local simulation. The initial typed role/solved receipt is acknowledged only after the actual prepared body/camera and Game sample are installed. This ACK does not arm input or approve the separate native handoff.

Only the matching signed NativeReceipt and fresh exact admitted OR movement feedback, together with the paired signed native actor/Game sample, permit a movement ACK and actual first-eye native camera rendering. An already queued exact feedback ACK is retained only during the fresh identical image; duplicate ACKs never extend its age. Focus/loss/stream skew suspend unverified input and camera, and the complete native inverse runs after renderer drain, before the original socket/map is destroyed. The pending wait advances only on a distinct proven stage within the fixed authenticated native request timeout. The lane uses the existing typed ManagedViewInput and host solver, without stock packets or local pose prediction. This is native movement/source integration, not full remote NPC/world/combat/story/action replication and not a completed Windows two-copy campaign test.

### Authenticated current native living scene presentation

With the matching signed live-scene capability, the actual acknowledged remote guest's existing prepared frontend uses the same native renderer scene and registered spatial-row census as the local Viewer. A current complete host lifetime roster, its same-publication authenticated living model/pose image and optional exact host player pose are required. The source must retain the actual selected canonical live Offer, exact admitted install/socket/member identity and the actual installed movement role. The native renderer checks every visible NPC incarnation against an **alive** row in that complete roster before allocating its original installed model; retired/dead/omitted or expired observations are removed, never rebuilt as local A-Life or standing NPCs. Existing first-receipt interpolation, original host/model lookup, distance/frustum bounds and shared mesh-creation budget are reused. The real prepared native spatial world checks every detached renderable row after each update, including empty withdrawal at stream skew or expiry. The HUD reports current host census only; no receipt or incomplete evidence is unavailable, rather than a synthesized empty world.

This initial signed scene lane supports host body and living NPC models/poses under exact canonical lifetime evidence, not unsent corpse/prop/other-player/name/combat/equipment streams. Those remain explicitly unavailable on this remote lane until independently signed actual host observations and corresponding native presentation exist. It does not create local NPC engine objects, AI, gameplay authority or stock Ready. Native Windows two-copy rendering/campaign acceptance remains manual.

### Bounded authenticated pre-role native resource setup

Slow Windows installations no longer need to complete the local native actor/Game/controller resource constructor and independent mounted resource census inside a normal 750 ms actor/Game observation window. With the matching signed context-hold capability, the actual installed guest map obtains a distinct one-use context reservation for the same checkpoint, canonical live Offer, member, install mark and link. The ordinary short-lived checkpoint and actor receipts are explicitly fenced before synchronous setup. Only the exact retained immutable setup actor/Game pair is read by the existing local Prepared frontend during the separate bounded hold; it is not a native role, movement sample or gameplay authority. No Endpoint poll or role/input/render activation occurs during this hold. The actual existing local CActor/Game/body/camera readback must match the pinned setup pair. A fresh nonce resume is then sent before polling any queued network packets.

The prepared actor and Game remain quarantined while normal receipts are intentionally unavailable. A fresh independently authenticated host actor/Game pair from the same exact native source, with strictly new actor and Game sequences, must be installed and read back on the **existing** prepared body before the native role request. No second actor, saved-state substitute, stale packet renewal or enlarged generic receipt TTL is used. The fixed original native-request bound and distinct reservation/challenge limit remain; expiration/refusal retires the actual local owner and authenticated socket. Windows native construction and two-copy latency testing remain manual.

### Signed optional remote native NPC detail

On the exact acknowledged native remote movement/scene lane, independently signed current detail may describe original native NPC names, observed held equipment/add-ons, authored action and creature/stalker cycle phases. The guest matches each detail against the current complete canonical alive incarnation and exact already-rendered model, and reuses the original local installed model/rig, weapon mount, animation partition and native phase readback. The renderer does not invent a weapon, fire edge, name, faction or animation clip when a detail is missing/expired/withdrawn. Actual receipt age and independently measured local residence remain the only timing inputs; no estimated one-way transit or refreshed stale frame is used. A name/host role uses the same nearest visible detached-mesh ray, intervening meshes and static wall check, and original yellow font. No remote NPC body, AI scheduler or stock mutation is created.

The underlying signed complete living scene can remain available when optional detail is absent. Any changed/expired detail at the actual native row publication boundary is withdrawn before presentation; old geometry/clip/gear labels cannot survive a mismatched render frame. Corpse rigs, world props, other players' bodies/nicknames, actual shot events and remaining world/quest/combat streams still require their own authenticated current observations; this detail extension does not claim them or complete campaign synchronization.
### Independent common writer and detached member continuity

The actual host's local stock `CALifeStorageManager::save(NET_Packet&)` entry can now prepare an enrolled remote party's next common save before stock lifecycle teardown. The separate one-use packet owner audits every current authenticated native role/solver/condition and each exact complete StockRuck/Handoff. Pending roles, uncertain effects, mismatched source history, partial groups, and unsettled native custody refuse the common writer. Actual detached Handoffs survive Registry/socket destruction; same-world authenticated reconnect prepares the last audited member bag rather than resetting it to the old exported inventory. Only a genuinely newer completed stock reader may intentionally restore the previous checkpoint instead.

The writer starts from the complete immutable group, overlays only independently audited member rows, and leaves absent established members unchanged. It invokes the existing exact native retirement while the old listener/leases are still current, compares every actual detached bag against the frozen capture, then verifies the actual native stock writer proof. A single locked Store publication rechecks the whole previous group, independent revisions and approved stable roster before publishing the new immutable group. No individual profile is overwritten. A repeated byte-identical stock image may reuse an identical group but cannot attach changed member state to the same existing checkpoint key. Successful publication releases only the captured detached value slots; failure leaves the prior immutable group and audited detached bags intact.

This path deliberately retires the old listener/roles on common save; verified new-listener reopen, fresh guest rejoin and a unanimous manual common-load vote are guarded separately below. The ordinary travel/sleep/native-load guard is not relaxed. No Windows gameplay validation has been run.

### Unanimous manual common-load vote

An actual attached launcherless CoP host with native guest owners can open the original main menu without stopping the common world. The native menu's normal single-player pause and removal of the Level frame are skipped only for this exact current host scene/epoch/world source. Rendering, menu input capture, original layout/music and local stock save/load controls remain stock. The active guest owners still advance through their real stock frame, physics and authenticated OR feedback; no stale role is counted. Stock game-save screenshot handling adds/removes only the temporarily hidden render callback in this live menu, never duplicates or removes the continuously running Level owner frame. The host Pause key cannot stop the independent players' clock while these native owners exist. If the exact source cannot be established, the menu request is refused instead of silently pausing/detaching guests. Solo and legacy paths retain their original pause and registration behavior. Selecting a stock save still closes the menu via the original selector and invokes the real manual ballot; no stock read or vote is initiated merely by opening the menu.


A normal local stock load selection while the host actually owns remote native roles is interrupted before `M_LOAD_GAME`, lifecycle teardown or any actual stock read. The requested stock file must byte-match an already published verified original CoP Zaton/Jupiter/Jupiter Underground/Pripyat/Laboratory X8 campaign snapshot with the complete existing stable private group. The guest sees the exact destination map in the vote, not a local filename or path. The signed active-role ballot uses only the existing baseline identity and ticket; peers never choose a path, slot, map or console command. F6 accepts and F7 refuses on the existing remote renderer, only with exact current installed role/solver acknowledgement. Every actual current guest must explicitly consent; one refusal, changed membership, timeout, lost source or stale acknowledgement cancels. Pending/unready guests cannot be silently omitted. Absence of detached members does not remove their saved profiles. Once the last actual guest is absent and the campaign has enrolled personal data, the same verified common-target gate still applies: ordinary solo load fallback is no longer allowed. The explicit local host selection supplies the sole active participant's consent without creating, advancing or consuming a synthetic empty transport ballot. Actual native registry/stock client retirement and both ENet hosts' completely disconnected sockets (including incomplete connections) must independently agree at selection, the one-use deferred event, local M_LOAD_GAME acceptance and cross-map departure. A new/pending connection cancels this attempt. The original host-only stock menu may be paused; the explicit local selection queues the same one-use native event immediately instead of waiting for a guest vote or Level frame. The same pinned reader, closed independent group, and fresh verified destination writer are required, even when all other enrolled members are absent. A pristine never-enrolled host and ordinary solo mode retain their stock behavior.

The native packet and QuickLoad gates retain a single-use host-selected local image. Only the exact deferred stock event may consume unanimous transport consent, after another native life/custody inverse preflight. The actual original loader reads the pinned bytes, checks the completed stock reader's campaign, map, actor and exact durable group, then may create a new verified common snapshot for reconnect via the existing exclusive checkpoint writer. Automatic death rollback has its original independent tagged authority and is not voted. Same-map restores use stock QuickLoad. Cross-map restores consume the same unanimous local ticket then send the original local direct-single M_LOAD_GAME; only its actual accepted stock server response for the requested basename and independently verified map can execute MakeReconnect. The real old CLevel retirement and strictly new destination scene birth are checked before the original loader can borrow the immutable selected bytes. Actual ALife graph/actor/group readback and stock load-return callback precede fresh destination export; no old actor, lease or source is revived. Failed or missing reply, wrong map/scene/bytes, unsupported/missing/foreign target or historical group omitting an enrolled member is refused. A retained verified transfer pair is no longer the sole lookup source: every newly verified native common writer with a complete independent group (including the original first-cohort publication on its exact writer) records a compact owner-private no-clobber archive receipt outside the bounded transfer cache. It contains only the historical canonical manifest, SHA-256 of the original stock image and SHA-256 of all canonical independent member state/revision rows, including V12 weapon/ammunition and V13 belt/clock values. If an old transfer pair has been evicted, the host may still select the existing original local stock file; its actual SHA, header, size, receipt, full protected group and archived group digest must all agree before a vote. No stock bytes are duplicated or restored from archive metadata, no peer supplies the file, and the same exact original native loader/consent lifecycle follows. Archive creation is bounded to 4096 small receipts per campaign and does not delete user saves or change transfer retention. An overwritten, absent, already-unarchived reclaimed or contradictory save remains refused; archive write failure keeps the current verified common save and reports that historical lookup still depends on its export. Ordinary save names accepted by the stock writer (up to 200 bytes within the actual local path limit) are also accepted by the manual common loader; generated private slot names keep their narrower validation. Previous stock and private snapshot files are never overwritten by the recovery writer. No guest or host playtest/build ran here.

### Cold launcherless Continue Campaign

The explicit cold title Cooperative → Continue Campaign → host's stock Load selector may now prepare a fresh common source without an extra manual save. Its one-use intent is consumed by the actual local stock reader. A completed marked CoP ALife load, canonical actor/graph and original `OnAlifeSimulatorLoaded` after MapManager/task reset must identify the same scene, stock read history and immutable member-group key. A failed native reader during this explicit Continue is fenced from the stock new-game fallback; no fresh world or unrelated solo profile is synthesized. The original verified host actor/server and authority must become stable on the actual owner frame, with no pending/active guests, private mutations, concurrent writer or travel. The existing exclusive `oxrmp_cp_154_…` writer then captures the exact existing dormant complete personal group (or truly pristine no-private-member namespace), validates and publishes a fresh common baseline using the normal native round-trip and archive proof. Exactly one automatic attempt is made. The selected original file and old personal profiles are never overwritten, a missing/foreign group withholds publication, and a user/manual save wins over this pending attempt. This does not open a new listener or authenticate a guest by itself. After a full host process restart the exact protected campaign now allocates a strictly higher native bridge epoch before opening another Endpoint, using actual current verified candidate, retained canonical export metadata, historical writer receipts and durable prior reservations. A separate owner-private OS-exclusive lock remains held throughout the native owner lifetime; no concurrent same-version host can reserve that campaign or publish with an old epoch. Each bounded immutable reservation is flushed and read back before issuance; no old record is overwritten, no wall time or remote value determines ordering, and a failed/unknown history or exhausted allocation withholds host publication. Initial unique native campaign creation records its already running real epoch once, before first marked output. Subsequent map/retry replacement cannot advance past the assigned durable epoch inside the bridge; after actual retirement the next real owner reserves again. The existing saved member authentication and retry floor are unchanged. A still-running previously admitted guest can therefore verify a genuinely newer source after the host reloads its common slot and explicitly reopens the same private listener. Existing old pre-migration history that has lost every distinguishing receipt cannot be reconstructed; use explicit saved-member selection rather than accepting a lower source. Pending never-admitted late-first generation floors and process-local unspent starter provenance are not weakened. Native Windows acceptance is still required.

### Authenticated guest automatic reconnect

An actual admitted remote guest now retains only the value-only continuation of their explicit Join: same private-network address/port, mounted world, campaign, previous checkpoint offer identity and exact stable member ID. The existing authenticated current-user credential persistence is attempted only after actual native role/solver readback is installed and acknowledged. On an involuntary link/receipt loss, the old input/render/body/Game/socket is retired normally; no old native role, lease or socket is carried into the next connection. The existing cold-title preflight runs a fresh authenticated member handshake, mounted-resource comparison, bounded immutable checkpoint transfer/private import and signed native loading challenge. A current unchanged baseline with a genuinely new token, or a verified newer same-campaign baseline, may reconnect. Stale/foreign offers are discarded before exposing the saved credential. The retry resolves the exact earlier member ID even if the user's vault contains other players, never creates a new starter profile or picks a nickname. Up to five minutes of bounded retries wait for the real host source; any explicit title action cancels. Explicit leave, local renderer/resource failure or an uncertain native install never silently retries. An already admitted guest whose separately authenticated native motion or actor/Game feedback exhausts its short freshness window also retires the exact local body and enters the same fresh bounded reconnect, even when the generic checkpoint link has not yet expired. If that replacement map loses its actual signed loading reservation or current native authority before the new role is acknowledged (for example, another host autosave or travel), the previous actually authorized saved-member origin alone may continue the original retry. A single monotonic five-minute/60-attempt budget and newest independently verified immutable baseline/token floor survives the title, replacement map owner and native setup. Nothing from the unadmitted replacement becomes gameplay authority; an older offered source or replayed token is rejected. A local map, private disk, VFS, renderer, actual actor/Game or integrity failure does not revive that candidate. An explicit leave cancels; only actual installed/acknowledged new gameplay with durable member continuity starts a new retry lifetime. A present but contradictory descriptor, damaged local native resource, map/renderer failure or backwards clock remains a non-retryable local failure. The signed supplemental first-member minimum-generation floor remains mandatory if the host transitions to a later verified native scene before the guest returns; ordinary older offers are still refused. This is source-level native integration; Windows four-player runtime validation remains pending.

### Genuine supplemental first admission after campaign start

The host's automatic listener resume restores only already approved/exported stable members. When 1–2 identities are retained and a genuinely unused third/two remaining party slot is available, the existing native Cooperative host modal offers **New invitation**. An explicit local click compares the entire current durable approved roster (including absent players), verifies the existing complete immutable private group or exact pristine namespace and current mounted writer, then appends one new durable host credential to the same live authenticated listener. No existing approval is removed or rotated; current peers' offers, roles, sockets and display slots remain intact. Private guest-to-guest transfer uses that same signed attachment slot together with exact native birth/role; an offline approved member's slot is never compacted into an active different recipient. Pending joins, native inventory/dialogue commits, sleep, manual load votes and non-exact native ownership refuse the append. Only actual successful local clipboard export makes the new invitation part of automatic host continuation; unused unpublished records are revoked on ordinary listener retirement. The new guest must still perform the normal authenticated late-first stock starter trial and fresh common writer before a role is activated. An absent previously enrolled member keeps their slot and personal profile; it is not repurposed for a stranger.


An authenticated approved invitation that has no existing independent profile is not automatically a returning member. Only a complete closed native campaign group, with every prior enrolled member and independent revision intact, can prove the exact new stable identity absent and permit a detached original armed starter trial. The actual host Registry creates and verifies that stock bag and independent actor/Game/role-request marks. A signed pending-first fresh-writer notice, bound to those exact marks and the existing checkpoint, reserves a strictly newer same-level reconnect; the guest must echo it using the actual prepared local owner. It does not activate a solver, native role, or gameplay. The owner continues its real stationary descriptor/clock evidence and refuses any missing or changed notice/trial/lease.

Only after receipt of that exact ACK and after the Registry/bridge owner frame unwinds, the host may independently capture every actual active and retired Handoff, preserve absent enrolled rows, and retire the old native scene ownership through the existing inverse. One new supplemental trial per writer is admitted; returning/pending or uncertain other trial rows cannot be omitted. An earlier newly enrolled but absent player no longer reserves the whole first-trial lane: a fixed bank of up to three exact independent unspent member proofs carries all prior unchanged rows through each verified stock group writer before appending the new genuine trial to a separate slot. Taking a returning member’s own first receipt cannot erase another absent member’s proof. The initial authenticated 1–3 joined stock-kit cohort transfers every genuine original first receipt (including its primary) atomically to the same exact common-key bank after verified first publication, rather than storing these proofs on provisional guest rows. A pre-role disconnect or failed staging before physical admission cannot erase that member’s once-issued receipt. Only the actual owned admitted body immediately before native condition binding consumes its own proof; uncertain binding failure cannot reissue it. An exclusive actual native common writer emits a distinct optional non-executable local marker and verifies the normal original saved world. The Store locks the full previous immutable group and all existing independent records, creates the unadvertised new immutable group and then the one exact new no-clobber independent standard member record. A group-only interrupted prefix leaves the old roster unchanged; a completed new group and new member are tied to the actual verified new host stock checkpoint. No previous group/profile is overwritten. A typed unconsumed first-survival confirmation is available only for the actual fresh admitted role after successful new package publication; unchanged normal later captures preserve that confirmation. If the newly enrolled member remains absent, the other players can still use the real original travel route: only the same unspent historical trial may move through both exact immutable groups, one verified destination stock load, and a verified follow-up writer. A verified voted common load or genuine automatic death rollback may likewise retain that exact unchanged first member only after independently proving the previous and selected complete saved groups and one real stock reader. A different/unknown stock load, altered profile, missing row, or spent proof cannot recreate first enrollment. Old active guests use ordinary authenticated reconnect, the new guest uses its strictly newer verified same-campaign member retry, and the fresh source still has to observe the new actual immutable group. No builds, Windows gameplay or four-player campaign validation have run.
