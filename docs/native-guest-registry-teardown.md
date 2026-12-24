# Pre-admission native guest CSE: stock teardown boundary audit

Pinned OpenXRay `e973013044fd9afcfa4eb214a811988d14b71a0d`; observed source
paths are under `src/xrGame` unless otherwise specified. The current
`native_guest::Registry` has demonstrated actual stock registry insertion and
pre-admission owner links only in an isolated native fixture. It is not safe to
turn it on in live gameplay yet. Pending observer bodies are independent of
this stock-registry preparation path and do not become gameplay actors.

## Stock destruction order

| Path | Actual stock order | Implication for staged native rows |
| --- | --- | --- |
| `Level_network.cpp::CLevel::net_Stop` | Current overlay `runtime::shutdown` runs first; stock marks `bReady=false`, then `remove_objects`, `IPureClient::Disconnect`, `Server->Disconnect`, server deletion. | Owner-thread shutdown is a valid early place to retire all staged rows, before any native object destruction. |
| `GamePersistent.cpp::CGamePersistent::OnEvent(eQuickLoad)` | Direct `Level().remove_objects()`, then `game_sv_Single::restart_simulator` deletes old ALife and calls `server().clear_ids()` before constructing the replacement ALife. | Same-map QuickLoad does **not** go through `net_Stop`. The existing pinned-storage `recovery_image` hook is too late here. All staged rows must be retired before `remove_objects` even for ordinary (not tagged) QuickLoad. |
| `Level_network.cpp::CLevel::remove_objects` / `xrServer_sls_clear.cpp::xrServer::SLS_Clear` | Iterates every stock root entity, `Perform_destroy` recursively destroys children and uses `entity_Destroy`. | A pre-Ready, childless staged CSE is still in the stock map and is not excluded by its Ready bit. Retire before entry, not after this sweep. |
| `xrServer.cpp::xrServer::entity_Destroy` | Erases stock map, frees ID, clears both owning relationships and invokes `F_entity_Destroy` for non-ALife objects. | If stock destroys a staged actor behind `Registry`'s unique owner, both the raw entity and ID become invalid before its destructor; never let both stock and the unique owner destroy it. |
| `alife_simulator_base.cpp::CALifeSimulatorBase::unload` | Deletes objects, graph, story and supporting registries before `Level().OnAlifeSimulatorUnLoaded()`. | This callback is too late to dereference borrowed graph/story references. Direct ALife unload/new-game/native storage loads need a verified earlier fence. |
| `xrServer_Disconnect.cpp::xrServer::Disconnect` | Disconnects file transfers, calls `IPureServer::Disconnect`, then `SLS_Clear`, then deletes game. Windows `xrNetServer/NET_Server.cpp::IPureServer::Disconnect` closes the native connection object. | Do not wait for `SLS_Clear`: the native client can already be disconnected. An explicit earlier owner-thread fence plus a checked backup at server teardown is required. |
| Windows `xrNetServer/NET_Server.cpp::IPureServer::net_Handler` | On `DPN_MSGID_DESTROY_PLAYER`, marks `bConnected=false`, then calls `OnCL_Disconnected`, then `client_Destroy`. | `Registry::story_anchor` currently requires `host.flags.bConnected`; it cannot perform emergency erase after this transition. Network callback is not the native game-owner thread; do not invoke game-owner registry directly from it. |
| `xrServer_CL_disconnect.cpp::xrServer::OnCL_Disconnected` / `xrServer.cpp::client_Destroy` | Depending on client count/local status, stock may try migration or destroy the entity map; native `PerformMigration` is presently a no-op. `client_Destroy` erases the client from `net_players` before looking at its owner and moving the native client to disconnected storage. | Retire before either owner disconnection or client container erasure. The staged client lifetime mark must expire **after** exact row detachment (plus receipt withdrawal), not before. |
| `xrServer.cpp::~xrServer` / `xrServer.h::clear_ids` | Destructor enumerates native clients, destroys them and then clears entity map; `clear_ids()` replaces ID generator. | A surviving `Registry` cannot safely release a saved old ID or inspect a dead server here. Require explicit close before these paths. |

## Why a staged map entry is not yet isolated from stock simulation

`xrServer_CL_connect.cpp::SendConnectionData` resets `net_Processed` on every
entity and visits every stock map row; `Perform_connect_spawn` checks
`net_Processed` and PHANTOM, **not** the actor's `net_Ready`, before serializing
an existing entity with `Spawn_Write`/`UPDATE_Write`. A pre-admission actor
mapped into a live server could therefore reach an ordinary native connection
before admission. The individual update builder in `xrServer.cpp` does check
`net_Ready`, and the ordinary single-player update broadcast path is disabled;
that is not a guard for connection spawn, ownership, entity destruction, or
other ordinary stock management paths. Native client flags also change during
actual stock connection handling; `xrClientData::Clear` sets `net_PassUpdates`
true whereas the isolated candidate contract requires it false.

Production integration must explicitly distinguish staged identities from
ordinary stock objects at every relevant lifecycle boundary. No fabricated
ASPLAYER/LOCAL/Ready flags, ordinary player ID, arbitrary stock packet, or
stock connection should be used to jump over this gate.

## Required implementation order in the next live stage

1. Establish a distinct native owner-thread admission owner for an exact staged
   `Registry` and locally allocated candidate. Do not retain native references
   across Level/server/ALife lifetime transitions. Candidate's weak mark must
   remain live until its actual row is unlinked; transport holds only weak marks
   and typed identity, never cached native pointers.
2. Add explicit pre-stock teardown callbacks (same-level and direct native
   load, travel/save, level stop, server disconnect, native candidate close).
   First revoke preparation/admission evidence and future input; then retire
   exact childless staged rows, unlink owner directions, release actual IDs and
   destroy CSEs on the native owner thread while all native state still exists;
   then retire candidate lifetime and allow stock teardown. Do not depend on the
   fixture destructor's `std::terminate` as production recovery.
3. Prove a safe exact staged-row cleanup path under local teardown conditions
   (dead host, closing connection, flags diverging) without dereferencing
   already freed story/client/server objects, deleting another actor/ID or
   changing stock canonical ownership. Either maintain exclusive native
   ownership through the whole pre-admission lifetime or explicitly transfer
   it once to the stock owner; do not mix the two destruction mechanisms.
4. Exercise cancellation, refused/failed registration, owner expiration, save,
   same-map load, travel, connection replacement, host/client disconnection,
   shutdown and stock/native entity map interaction in a real native fixture
   before attaching the staged registry to a running retail game. Native
   client-only scene/actor/inventory installation and the real admission
   receipt remain a distinct subsequent prerequisite.

The current manual host-only checkpoint restore intentionally has no staged
stock registry attached. Its stock QuickLoad may be tested in the matched
Windows observer build, but that cannot prove or implicitly activate the
future independent native guest entry path.

## Controlled owner lifecycle guard and hook implementation

`adapters/openxray16/native_guest_lifecycle.hpp` now supplies the separate
native owner-side guard. It is not a new network protocol and cannot create
an entity or authorize gameplay. A trusted local admission owner can install
one exact server/base-server/level, story actor and native host-client scope
with an independent weak owner mark, owner-thread ID, and synchronous
retire-all callback. A distinct native client must be tracked **before** its
stock container insertion, and its CSE row before stock entity insertion.
Both operations return nonserializable opaque tickets. Each exact row is
removed and its stock ID/owner links released before the row ticket is
untracked; client removal and untracking precede expiry of the native client
mark. Evidence/body-row marks may be revoked before native unlink, but a
native client mark must remain live. A candidate with no CSE yet is still
tracked and must be retired on the same boundaries.

The guard excludes only exact `(server pointer, native ID, CSE pointer)`
entries from connection export; canonical story, unrelated IDs/objects and
servers are unchanged. The owner callback must retire all native rows and
clients and consume their tickets. A false result, exception, partial
cleanup (even if it claims success), reentry, wrong thread, expired owner or
expired native client mark refuses continuation. A failed partial close is
sticky until the same verified owner explicitly finishes exact unlink and
closes the empty gate. It cannot be retried automatically by an ordinary
stock call. The guard never invokes a callback from its own destructor and
never dereferences a native pointer itself. The actual admission owner must
remain alive on its game-owner thread and keep admissions fenced until the
next verified fresh world/Offer; do not install a new staged owner inside a
stock transition or from an asynchronous connection callback.

The normal Windows/xrGame overlay **does not install these stock hooks**, does
not define the fixture macro, and cannot access an active engine gate. To
prepare the separate full-engine source fixture on a clean pinned checkout:

```sh
python tools/patch_openxray.py --check --native-guest-lifecycle-fixture
python tools/patch_openxray.py --native-guest-lifecycle-fixture
python tests/check_native_guest_lifecycle_overlay.py --engine engines/openxray16 --mode fixture
```

This explicit local fixture option inserts checked hooks before QuickLoad,
level stop/removal/destruction, stock SLS_Clear, server disconnect and
destruction, native-client disconnect/destruction, ALife unload/restart,
ID-generator reset, all three save entry paths, travel, direct native load
and new-game. Vetoable save/travel/QuickLoad entry paths refuse before stock
side effects when exact retirement fails. A non-vetoable stock destructor or
irreversible operation in this **fixture only** fails fast before it can
consume a still-owned staged CSE. Ordinary connection export filters staged
rows on both traversal and recursive spawn; an attempt to connect the
pre-admission native client or destroy a still-staged CSE through ordinary
stock paths is also a fixture failure. No stock packet ingress is added. A
single gate definition belongs to the actual fixture engine module; do not
mix object files from fixture and default overlays.

The source-order test checks 22 stock call-site orders against the patched
pinned source. A default-overlay check (`--mode default`) confirms the
normal overlay has none of the lifecycle hooks or macro. The two portable
`native_guest_lifecycle_default` and `native_guest_lifecycle_fixture` tests
exercise exact owner-only tracking, candidate-only cleanup, every boundary,
wrong thread, expired owner/client, retired row mark, partial failure, reused
IDs with different pointers, cross-guard ticket rejection, export filtering,
reentry and repeat idempotence. Their native-unlink callbacks are controlled
fixtures, not actual stock registry destruction.

The actual native registry/owner fixture and this gate must next be wired
atomically at the owner allocation and CSE registration seams; the gate must
be activated only in that controlled fixture first. The ordinary network
callback thread cannot retire an owner-thread Registry after `bConnected`
changes; native admission still requires a genuine pre-disconnect ownership
and cancellation protocol. In particular, a non-vetoable fixture failure is
not a production recovery policy. Do not enable this overlay in a retail
build or attach prepared owners to stock native connections until complete
native teardown, disconnection/thread ordering, stock mutation isolation and
client-side admission proof have been demonstrated.
