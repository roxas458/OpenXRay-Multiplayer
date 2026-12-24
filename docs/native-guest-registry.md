# Native guest entry: pre-admission stock registry transaction

**Status: real native CSE/registry/owner lifecycle fixture, not playable guest admission.**
The running game still uses the separate pending private-body observer. This
stage does not enable a gameplay socket, stock packet dispatch or any Ready
bit. No retail data or Windows scene is used by this fixture.

## Why native CoP client/server cannot simply be switched on

The pinned engine `e973013` has useful lifecycle pieces, but they do not
constitute SP multiplayer:

- `game_sv_mp::SpawnPlayer` calls the stock factory/serialized spawn path,
  sets LOCAL|ASPLAYER and changes the recipient's owner. SP
  `game_sv_Single::OnCreate` registers ALife-controlled CSEs; it does not
  allocate a personal guest actor. The stock ALife graph keeps a single
  story actor.
- `xrServer::SendUpdatesToAll` explicitly returns for Single Player, so
  simply enabling a remote socket would still not replicate the SP world.
  Nor is `SendConnectionData` a safe read-only snapshot of that world:
  it may adopt previously ownerless entities.
- `CActor::net_Spawn` assigns `g_actor` before inventory and inherited
  scene registration have succeeded. On server it forces LOCAL. The
  later `CLevel::g_sv_Spawn` LOCAL|ASPLAYER path changes view/control
  entities. A host-side guest must never use those story actor flags.
- `CGameObject::net_Spawn` runs script binder reload/reinit/spawn, supplies,
  scheduling and registration callbacks. `CActor` also adds map markers,
  camera effects and SP registries; its constructor needs a real persistent
  scene and local camera/inventory definitions. The static serverless map
  viewer deliberately lacks the full game/physics/script/AI context.
- A disconnected native MP client may migrate owned CSEs, and `SLS_Clear`
  destroys the stock registry; those callbacks cannot automatically
  manage a staged co-op guest. The registry must retire before either
  native owner/client/level teardown or stock save/load/travel.
- Existing companion enrollment expects an already-Ready OX peer. That
  is circular for real guest admission; the pending exact local Offer
  and paired identity are a separate preparation phase, not proof of
  a gameplay actor.

## Demonstrated native side effects

`native_guest_registry.hpp` implements a closed native owner-thread
transaction. It binds a locally supplied, independently allocated and
non-ready `xrClientData` candidate to one separate genuine stock
`CSE_ALifeCreatureActor`. The current verified pending Offer, native body
lease, host-local paired Binding, stock story owner/registry and a local
collision-validated native Body seed all have to agree. The candidate's
own lifetime mark is separate from pending socket/body marks. A native
client ID is not a pending peer ID, a render serial or durable member ID.

The CSE uses the approved local actor constructor tag, checked class,
actual host pose and accepted yaw/pitch. No actor inventory or custom
data is copied. It carries no LOCAL, ASPLAYER, ALife/direct-control,
spawn story, parent, children or net-ready state, and cannot be saved.
The local native version is set to the pinned `SPAWN_VERSION` exactly
as the stock ALife constructor does; a raw CSE constructor defaults to
version zero, which would violate stock `verify_entities`.

The transaction reserves its real native entity ID, inserts the CSE into
the stock `xrServer` entity map, records both client↔actor ownership
directions, revalidates the pairing and native exclusion proof, and
only then returns an opaque handle. If the post-insertion proof fails,
it removes the exact inserted object and clears owner links/ID. Resolve
rechecks the actual native object, owner slot, scope, member and current
lease. An old offer, reused slot, wrong member, foreign thread, missing
native owner lifetime, or second actor for the same lease cannot grant
a new native identity. Fence/disconnect revokes resolution; the owner
reaps only the exact childless, pre-admission native row.

The helper is not compiled into the normal game. The fixture stages an
access-only native header friend in a temporary directory, builds real
CSE/xrServer code against the pinned Debug libraries, and owns its own
isolated native server and story graph. It verifies the stock
`xrServer::verify_entities` result, both exact ownership directions,
no change of canonical story/host owner, a distinct native client ID,
and the actual stock save loop emitting zero guest objects. A deliberate
local exclusion-proof failure after real insertion rolls the exact actor
and ID back. It also checks duplicate requests, stale grants, fence,
explicit retire and a fresh offer, disconnect, and foreign-thread
refusal. The transport is real same-PC ENet; the fixture does not set
Ready or an ordinary OX player ID, and the native server never sends or
receives a gameplay packet.

Run with the patched pinned Linux source and matching native Debug build
(with compile commands), plus a matching standalone ENet build:

```sh
python3 tests/run_native_guest_registry.py \
  --engine engines/openxray16 \
  --build-dir /path/to/engine-build \
  --library-dir engines/openxray16/bin/x86_64/Debug \
  --network-build /path/to/oxrmp-net-build \
  --repeat 3
```

`--ubsan` instruments the transaction/test code and links the sanitizer
runtime. This does not claim that linked stock native libraries are
themselves instrumented.

## Required next native boundary

Before any live activation, attach this preparation to real native
Level/server lifetime management: reserve an exact independent candidate
native owner, retire all staged actors before stock clear/disconnect/
save/travel, and prove no other stock path can migrate, save, update,
or destroy those staged rows. Native failures must unwind safely in the
real game, not rely on the isolated fixture's invariant termination.

Then build a separate client-only local actor installation with a verified
map, game/front-end/physics resources and scoped actor factory roles.
Observe its actual stock CObjectList registration, local own-control
entity and independent backpack **after** successful spawn; isolate stock
scripts, scheduler and supply callbacks from host-only campaign logic.
Never choose LOCAL|ASPLAYER just because a peer sent a flag. The guest
client must not initialize a second ALife or load the host story actor.
Only an exact live receipt from that actual guest scene, plus the distinct
host registry and personal inventory proof, can support a later admission
transition. No current path mints that receipt or marks the guest Ready.

## Recipient-only prepared native descriptor (NPSB / OV1)

This is the next explicit preparation-only transport capability, separate from
NPS1–9 and the NPSA movement-only observed visual mode. It is not selected by
the ordinary launcher or any admitted game mode. The test guest opts into
NPSB through the trailing native-preparation argument of `connect_dropin`
after requesting the existing scene/control/action modes. The host must also
explicitly enable the native descriptor while its own independently configured
local pairing witness is current. The legacy NPS9 viewer cannot receive this
descriptor even if the native Registry has produced a valid local proof.

Only `Registry::evidence` can construct an opaque source from the actual
registered actor/owner and exact pending member lease. Synchronous owner-thread
`publish_guest_actor` re-reads that source, checks its current live paired
Offer and stamps the actual recipient's control-grant serial. The **single**
bounded reliable OV1 row contains the exact Offer token, grant, world,
native entity ID, independent native owner ID, actor birth serial, paired
member GUID, and actual position/yaw/pitch/health. It has no section/path,
stock packet, command, claimed client actor, or Ready/installation receipt.
The host ignores all incoming OV1 traffic; other viewers cannot observe
another participant's native candidate through this stream.

The transport deliberately retains only weak native registry/actor/client
lifetime marks and the immutable typed identity, never an engine pointer or
cached native callback. Polling ENet can occur before the next engine frame:
it must not run a native scene callback to refresh a stale proof. A normal
owner frame supplies a new verified observation; reliable refresh is bounded
to one per 250 ms. A missing native proof for 400 ms, an invalidated mark,
unpairing, or explicit host disable withdraws the descriptor. Queue congestion
cannot make a row immortal: the guest view expires after 750 ms. Withdrawal
or expiration cannot revive that native identity in the same grant, and new
Offer/control grant, disconnect, or pairing loss clears the local view.

The guest API `native_guest_actor_view(verified_offer, local_binding,
expected_grant)` additionally requires the *current* local verified
Offer, explicit pairing of that local Binding, and a fresh own host-body
control view. The returned data may only help a separately prepared local
guest scene verify which authoritative actor it belongs to. It is not
proof that a stock CActor has been spawned, registered, equipped, or assigned
local control, and cannot grant gameplay admission.

The native tests now send this descriptor from the real stock registry over
actual loopback ENet to NPSB, refuse NPS9 and duplicate local pairing, deny
wrong member/Offer/grant, verify that transport polling makes no native
registry reads while publication is absent, withdraw expired/dead sources,
and confirm fresh Offer/disconnect reuse without reviving old native identity.
A second simultaneous Registry and a sequential Registry replacement while
the original body lease is still alive cannot mint a duplicate native actor.
The single owner domain, process-wide birth serial, and bounded weak claim
ledger survive replacement until that lease expires.

For eventual activation, the native owner must withdraw/fence the transport
and retire the registry **before** its candidate client mark, stock server
or ALife source can disappear. In particular, same-map QuickLoad reaches
`Level().remove_objects()` and `SLS_Clear` before the normal native load
receipt, and a stock native connection's `SendConnectionData` enumerates
stock entities even with `net_Ready=false`. Until live lifecycle hooks
prevent those stock operations from touching prepared rows, the registry
and descriptor remain deliberately fixture-only. A new prepared resource on
the guest is still separate from any actual native scene installation.

## Closed host-owner frame adapter

The next fixture step is `Registry::frame(optional<Lease>)`. It is called by
an explicit owner-thread harness after the actual native Body/CDB step and
publication of its normal control feedback. There is deliberately no game
frame caller or new launcher option. `Endpoint::native_guest_actor_binding`
requires the host's separate NPSB opt-in, exact current paired local Binding,
current Offer/body lease, and fresh native feedback. It returns neither a
native client ID nor a gameplay permission. NPS9 and an unpaired NPSB do
not even allocate a candidate.

The frame requires the stock story owner to be the only actual registered
native client and no existing registry row. It allocates a real but dormant
`xrClientData`, assigns a monotonic host-local preparation ID independent
of any pending socket, and initializes no verified/connected/accepted/ready
state, player state, password, or network route. It enters the stock
`PlayersMonitor` only in this closed fixture, then stages the real actor and
both exact owner links. Stock `client_Find_Get`, `new_client`, and
`client_Destroy` are intentionally not used: they can query network address,
queue game-create events, or mutate the ordinary disconnected client pool.

One exact native candidate attempt is permitted per live grant, including a
post-insertion refusal. The managed owner is retained while its exact grant,
world, story owner, and stock owner row remain current. Each frame refreshes
the dormant CSE from the actual local CDB Body, then creates the same scoped
read-only descriptor; it cannot switch native identities on congestion.
Disabling the host mode, a missing/currently invalid lease, lost pairing,
foreign native owner, or expired descriptor source withdraws preparation. A
foreign thread cannot allocate, update or erase the actual native objects.
On cleanup the CSE ownership links are removed first, its actual ID is
released, the exact `PlayersMonitor` entry is unlinked, then the candidate
mark and native owner object are retired. `close_prepared()` is explicitly
available to a future pre-teardown lifecycle callback, but it requires the
stock story/client/server anchors to still exist. It does not activate the
stock game scheduler, native transport or Ready state.

The native lifecycle gate must be connected before enabling this in a live
engine: track each candidate before `PlayersMonitor::AddNewClient`, track
its row and reserved native ID before inserting into `xrServer::entities`,
consume the row ticket after exact actor/ID removal, consume the candidate
ticket after unlinking its native owner, then retire its mark. Native stock
connection/export/destroy callbacks must not observe or adopt the unready
row or client. A candidate-only failed transaction must also unwind its
lifecycle ticket. Stock network callback threading remains a separate gate;
no live allocation is enabled by this fixture adapter.

### Native facing convention

Wire yaw is +Z at zero and +X at +90 degrees, and positive pitch looks up.
Stock `CActor::g_Orientate` rotates around Y by `-r_model_yaw`, so staged
CSE `o_model` and `o_torso.yaw` store **negative** wire yaw. Stock
`CActor::net_Spawn` sends `(-torso.yaw, torso.pitch, 0)` to the first-eye
camera; its transposed quaternion basis looks down at positive camera
pitch. Therefore stock `o_torso.pitch` stores **negative** wire pitch.
The shared `native_guest_orientation.hpp` converts these angles only at
this native boundary, and reads actual CSE values back in the unchanged
wire convention. The regression compares the actual pinned `Fmatrix`
model-forward and camera quaternion-forward vectors with independent wire
directions at cardinal yaw and positive/negative look pitch. This catches
a sign mismatch that a numeric wire→CSE→wire round trip would miss.
The staged `o_Angle` follows stock CSE state convention (`STATE_Read` seeds
`torso.pitch` from `o_Angle.x` and `torso.yaw` from `o_Angle.y`). It is not
the final visible body transform: a future native scene installation must
establish the horizontal model basis and independent camera/torso look at
the actual `CActor` boundary, rather than take generic
`CGameObject::net_Spawn`'s initial `setXYZ(o_Angle)` as proof of correct
look or local control.

## Joint managed owner + lifecycle Gate fixture

The managed `frame` is no longer callable with only an enabled endpoint.
`attach_lifecycle(gate, scope)` requires exact stock server (and its
`IPureServer` base), Level, canonical stock story CSE pointer and ID, and
local stock `IClient` owner. The lifecycle mark is independent of transport
row/registry/client marks. No prepared row may exist when attaching. Once
the Gate has been consumed by a stock boundary, this Registry cannot
reattach or create another managed row; a new exact native scope requires a
new Registry. An empty Gate also disappears at a stock boundary without
calling back, and the next frame detects that loss before touching a native
candidate or endpoint. The original borrowed-client transaction remains
available only to its isolated fixture and cannot bypass an installed Gate.

The managed native stage is part of Registry-owned state from before
`track_candidate` and `PlayersMonitor::AddNewClient` through ID reservation,
`track_row` and stock map insertion. Both Gate pointers are the canonical
stock pointer types (`IClient*` and `CSE_Abstract*`), not addresses of
arbitrary derived objects. The local `Excluded(u16,const CSE_Abstract*)`
proof checks the exact candidate before and after the stock map insertion;
the actual host runtime must prove ALife absence, not infer it from a peer
ID or an empty descriptor. A lifecycle callback can synchronously close
candidate-only, reserved-ID, linked, or already committed state. Row
lifetime is revoked first; exact stock owner links, entity map and ID are
removed; then the row ticket is consumed. The exact native client is
unlinked next, its candidate ticket consumed while its separate mark still
lives, then its mark/object retired. Only after all tickets are consumed
can `Gate::before` allow the stock boundary to continue. A normal frame
never holds a usable borrowed row pointer across Current, Excluded, Pose
or Evidence callbacks; it resolves its opaque handle again after each.

During a Gate callback the exact committed row was already verified to be
excluded from ALife at publication; cleanup verifies its independent
stock monitor/entity identities, clean dormant CSE, and both exact Gate
exclusions without re-entering the proof callback that may have triggered
that same boundary. This is safe in the closed single-writer fixture. It
is **not** license for a live engine to erase a row that another stock
system has adopted: all such stock paths must be excluded before turning
on a real runtime owner.

The actual native registry/monitor fixture now drives the Gate synchronously
at candidate-only registration, after exact reserved row ticket but before
map insertion, after both actual ownership links, on an active managed
refresh, and on a committed row. It proves exact exclusion at the pre-map
stage even though `ID_to_entity` returns null, and exact native unlink before
continuation, including rejection/foreign-thread cases and an empty Gate
cleared without a callback. These are real stock objects linked from the
pinned native build, with fixture-driven `Gate::before` boundary calls;
they do not by themselves run a retail game or prove all Windows stock
lifecycle callbacks are owner-thread-safe. The separate opt-in checked
engine hook fixture and endpoint-owner reset boundary must be verified
before any live runtime installation. In particular retiring a pending
observer after its privately owned `Endpoint` has already been destroyed
is not valid.

## Optional actual-host Game context (OV2 on existing NPSB)

The native actor descriptor remains the unchanged OV1 own-row message. A
new viewer can explicitly subscribe to a separate bounded OV2 clock context
only after it has a current locally verified own OV1 descriptor. OV2 shares
the existing `OV` prefix and NPSB connection capability. Old hosts already
ignore incoming OV messages, and old NPSB viewers never issue this
subscription, so no additional frame is sent to them. The subscription only
compares the exact already-published actor/client/birth/member and
Offer/grant/world plus known sent actor sequence. It is not a guest native
installation acknowledgement, actor selection, gameplay readiness, or
native packet ingress. Legacy NPS9 remains ineligible.

`GameClock` carries the actual full 64-bit campaign start, game time and
host environment time in milliseconds; the exact finite positive IEEE float
factors; stock single-player type, active phase, round, difficulty; actual
paused state; and a bounded relative phase elapsed duration. The latter is
calculated from the actual host's u32 `Level().timeServer()` sample and
server Game `StartTime()`, with modular subtraction limited to INT32_MAX.
No host boot tick or modulo-day sky time can be used as the client's local
phase timestamp. The consumer must project elapsed duration using its own
verified local clock, and a paused observation cannot activate control.

The production source helper `native_guest_game_host::capture` requires the
current exact collision-verified `native_guest_seed::Nomination`, native
host Level/Server and initialized ALife story graph, both actual stock
client/server Single game types/active phase/round, actual independent host
ownership and current matching session/world. The full campaign time/start
and factor come from the initialized stock `CALifeTimeManager`; these are
checked against the actual host Level getters in that same engine frame.
Environment time/factor use the host client Game getter (not the server's
inherited factor fallback); initialized stock Single defines both through
that same ALife time manager. Difficulty and pause are read from actual
stock globals. The helper rechecks scope/native pointers/frame/phase and
returns no sample if any proof is missing; it has no fallback constants,
guessed calendar or synthetic Game. The future explicitly owned host frame
supplies this helper as the optional `Registry::GameRead` callback, after
its exact current own native Body nomination. Until the full native runtime
owner is authorized/installed this source cannot publish retail gameplay.

`Registry::Evidence` may read the clock only for a managed native row with
an exact live lifecycle Gate and paired member and after the host has an
own OV2 subscription. It revalidates the native actor and independent
client identity before and after the clock callback; the final actual actor
row is re-read even if the clock callback fails. Neither ENet poll nor the
viewer has a mutable native callback. Game capture/refresh is bounded to
four samples/second and remains valid only while actual source freshness
is within 400 ms and the guest context/underlying OV1/control receipt are
current. A missing or regressing sample after publication, lost own native
source, expiry, unpairing, fence or host disable withdraws that Game context
for the exact grant; it cannot revive on delayed packet replay. Equal times
and observed factor/difficulty/pause changes are accepted, but a different
campaign start, backwards full game/environment time or phase elapsed time
is refused. An otherwise current OV1 actor remains available if only the
clock context fails. All fields are fixed typed bounded values, no raw
stock spawn, game-state packet, directory or gameplay admission.

The portable codec and real loopback ENet tests exercise NPSB with and
without a subscription, full times beyond 32-bit/day limits, exact float
factors, regress/missing/invalid sample, actor proof invalidation during a
clock callback even with weak marks still alive, fence and fresh actor birth.
Their test-only clock source is explicitly synthetic. The native registry
fixture additionally uses an actual pinned stock `CALifeTimeManager` and
managed stock CSE/PlayersMonitor owner to transmit full stock clock values;
with no live Level/A-Life world present the production capture helper must
refuse (fixture-only phase metadata is explicit). This validates the stock
clock boundary and does not claim a retail Windows campaign has run.
