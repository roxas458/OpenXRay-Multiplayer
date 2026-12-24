# Native guest actor preparation boundary (0.15 experimental)

The private pending observer is **not** an admitted player. Its host-side
native body is not a guest-side CActor. An ordinary call to the pinned
`CLevel::g_sv_Spawn` is not valid in the serverless map viewer.

## Concrete barriers in the stock player path

| Pinned function | Reason the ordinary path is not a guest install |
| --- | --- |
| `CGameObject` constructor / `CAI_ObjectLocation::init` | Lazily enters `CAI_Space::GetInstance`, loading EF/AI assets; not merely an empty game object's fields. |
| `Feel::Touch` / `pure_relcase` constructor | Registers a stock ObjectList release callback immediately; no detached resource registration allowed. |
| `CPhysicsShellHolder` / `CPHSoundPlayer` | Even an unused player's sound-helper destructor reads the global sound manager. |
| `CActor` constructor / `CActorMemory` | Parses and changes global PSP camera mode; its vision client registers a scheduler callback. DEBUG also registers a draw callback. |
| `CActor::_construct`, `CActor::Load`, `CActor::reinit` | Full physics support, required game settings/real GameID and material/physics world; reinit creates character physics. |
| `CActor::net_Spawn` | Sets global story actor (ASPLAYER/local flags) before the complete operation succeeds. Registers inventory/known-info, scheduler and map locations. |
| `CGameObject::net_Spawn` | Generic factory path registers ID, sets native ready, runs scriptBinder reload/reinit/spawn and `spawn_supplies`, and activates processing. |
| `CActor::net_Destroy` and inherited destruction | Assume completed spawn and active Game/Map/physics/registry state. A partial failure here cannot safely be rolled back through the ordinary path. |

`guest_actor::Prepared` is specifically resource preparation. The actual
native CActor owns a stock first-eye camera and native condition, but has no
assigned network entity, no visual, physics character/sound helper, AI location, touch release callback, observer
memory or scheduled callbacks. The original constructor remains the default
for the stock factory; the protected argument is passed explicitly through
the stock base chain, never ambient global mode or network input. Empty
visual deletion in the two stock destructors is a no-op, allowing proper
C++ destruction even without a loaded renderer.

The opaque birth mark witnesses this private, unregistered object only.
The class exposes no CActor pointer, cannot bind host IDs, and is not called
by the viewer or ordinary game. It does not assert host membership,
canonical personal inventory, loaded map or game-ready status.

## Next actual integration

The loaded serverless scene and local world asset proof must be bound to the
host's separately authenticated native registry owner receipt: exact live
Offer, local member Binding, grant serial, host entity/client ID and birth.
A retained guest-side birth alone is insufficient. Real gameplay then still
needs an audited native physics/view/input/UI scheduler path and transactional
registration and retirement. Do not assign g_actor, Level.bReady, or call
the stock generic spawn path merely because this preparation succeeds.

Only an explicit clean pinned source patch with
`python tools/patch_openxray.py --check --prepared-guest-actor` followed by
`python tools/patch_openxray.py --prepared-guest-actor` enables these changes
and the CMake target. This requires rebuilding the matched engine and xrGame
locally. The default patch and standalone xrGame overlay are unchanged;
never install this experiment over another engine DLL.

`oxrmp_check_prepared_guest_actor` is a Linux pinned source-build check. It
creates the true stock CActor/base/condition/camera resources in a synthetic
persistent spatial owner; no retail map or GPU is necessary. It verifies
empty native registration, invalid owner identity, unchanged global PSP,
retired births, config rejection and genuine C++ teardown. This is not a
Windows retail playtest or scene admission.

## Exact host receipt to local resource lifetime

The optional source-matched fixture can now request NPSB, distinct from the
ordinary NPS9 actions and NPSA/NPSD visual/corpse observers. A local build
that applied `--prepared-guest-actor` has the experimental internal
`OXRMP_LOCAL_PREPARED_ACTOR=1` mode (also requires the existing explicit
control/action mode). No standard launcher or release is switched to it.

After the real loaded static-surface map and its local world-asset proof:

1. The local guest explicitly requests personal pairing. A pending movement
   body or successful pairing with no native registry descriptor is not
   enough.
2. Ticket rechecks the verified Offer, live socket, local profile marker,
   successful pairing and exact own control grant, then reads only the
   current typed native owner descriptor from Endpoint.
3. The map owner checks the same level instance, real loaded collision/model
   resources and mounted local world GUID proof. It allocates a detached
   Prepared resource, re-reads the live descriptor and verifies that the
   same host native client, entity, birth, member, world, Offer and grant
   still exist. Nothing from this descriptor can assign the local stock
   actor ID or set stock Ready.
4. The owner pins the real resource's opaque birth with this exact scope; a
   fresh sequence may describe a moving host body but cannot substitute
   another native owner. An expired descriptor, modified local marker,
   map replacement, pairing/grant loss, socket fence or local candidate
   lifetime loss retires this owner forever. Invalidated resources are
   released by the viewer's owner-thread teardown before level/renderer
   destruction, not within a rendering callback.

This is **resource preparation only**. The previously working controlled
observer still uses the host-body camera; the Prepared resource is never
installed as CurrentEntity, control, HUD, scheduler, or a gameplay player.
If the explicit native mode receives no authentic host registry descriptor
after pairing, it closes rather than silently pretending to admit a player.
The native host source still needs its live owner-frame publication path;
the transport fixture's descriptor is not a retail game installation.

The portable `prepared_guest_scope_fence` test validates immutable identity
and lifetime rules, `prepared_guest_resource_owner_order` executes the real
native owner-sequence source with stubbed map/Ticket/resource services, and
`prepared_guest_exact_ticket_negative` runs the real menu/local/loopback
pairing without a native host source (must never yield a descriptor). The
separate matched native constructor/destructor fixture remains necessary;
none of these tests alone prove retail guest gameplay.

## Pinned client-side activation audit

A real client-only Game context is part of the future gameplay transaction,
not a switch to flip after resource preparation:

- `CLevel::InitializeClientGame` reads stock network data, instantiates a
  generic game class, invokes `set_type_name` and `Load_GameSpecific_After`.
  The `game_cl_GameState` constructor immediately creates a stock account
  player and registers its scheduler. `set_type_name` invokes
  `IGame_Persistent::OnGameStart` for clients, while the actual game's
  `m_type` is filled later by `net_import_state`. Calling this sequence
  with a synthetic packet would therefore neither establish real membership
  nor be a safe standalone Game context.
- A future explicit remote campaign client context needs genuine local
  typed ownership, the current host phase/clock and its own player state
  initialized without the stock scheduler/profile side effects. Stock
  `game_cl_Single` clock getters call `ai()` even when no ALife exists; a
  remote context must use scoped host clock data rather than lazy-start local
  AI or perform stock host clock writes.
- `Load_GameSpecific_After` loads static particles/sounds and level script
  processes; `net_start_client4` creates the physics world and registers
  stock network callbacks, and client6 waits on native connection state.
  A remote-world physics/presentation stage needs an explicit local
  acquisition/retirement sequence, not these native network routes. The
  normal `CLevel::OnFrame` still calls stock receive/disconnect, correction
  and world callbacks even before its old readiness checks.
- The prepared CActor lacks spawned visual, actor physics/material/sound,
  touch/AI resources and registry ownership intentionally. A separate
  transaction must reserve the exact host-native ID without replacing an
  unrelated object, create the approved local visual/physics/inventory
  resources, register spatial and CObjectList slots, initialize exact
  private state, and document inverse cleanup for every completed step.
  Neither assigning the ID nor calling `CActor::_construct` alone supplies
  those resources.
- `IGame_Level::SetEntity` invokes actor callbacks before setting entity/view
  pointers; `CActor::On_SetEntity` loads the player HUD/outfit. Stock
  `CHUDManager::Load` creates the Game's full UI and OnConnected installs
  frame callbacks. `CActor::UpdateCL` and `shedule_Update` access physics,
  inventory, camera, contact, condition and game state, including the
  inherited update branches for not-ready actors. None is a read-only
  projection routine. Local input/quest/item writes must stay host-owned.
  Only after actual initialization and ownership/cleanup proof may a true
  local actor receive control/view/UI or required scheduler registration.
- For future actual stock transform installation, canonical wire yaw
  `atan2(+x,+z)` and upward pitch differ from stock CActor torso signs.
  The pinned basis audit requires stock model/torso yaw = negative wire
  yaw, stock torso pitch = negative wire pitch, and stock first-eye camera
  yaw = wire yaw, pitch = negative wire pitch. Verify real native forward
  vectors (+90° yaw/+30° pitch looks toward +X/up), not a numeric CSE
  round-trip. This bridge deliberately does not install any transform.

There is no second ALife, generic spawn/import, local Game/HUD activation,
native actor ID assignment or local actor-control path in this bridge.

## Host-side real actor visual admission: pinned blocker and next boundary

The detached `Prepared` CActor is a genuine stock object, but it does not yet
own character physics, a visual, an AI location or a stock object-list entry.
It must not be promoted merely to make something resembling another player
appear. The ordinary stock visual/registration methods are **not** safe
initialization shortcuts for this object:

- `CGameObject::cNameVisual_set` calls the actual renderer model allocator and
  then calls virtual `OnChangeVisual`. For a CActor with an animated model,
  `Actor_Network.cpp:CActor::OnChangeVisual` reloads the step/damage setup,
  installs skeleton callbacks, loads the stock motion tables, reattaches the
  inventory and unconditionally calls `m_pPhysics_support->in_ChangeVisual`.
  The detached actor explicitly has no such physics support. Stock `Load`
  also requires the movement controller, and normal `CActor::_construct`
  creates `CCharacterPhysicsSupport` and other native resources. Skipping the
  physics call or directly writing `renderable.visual` on a detached CActor
  would make another render shell, not a fully initialized actor.
- `CObjectList::net_Register` writes the exact ID map without a Ready check,
  and `net_Unregister` clears by ID. A dormant map entry may be looked up by
  `CLevel::cl_Process_Event` and immediately dispatched to `OnEvent` (including
  stock destroy processing) or by `CObjectList::net_Import` and immediately
  dispatched to `net_Import`. Neither dispatch first checks Ready, processing
  or remote role. The standard active/sleep lists have additional update,
  export and destroy responsibilities. Merely adding the candidate to a
  sleeping list, without admission and a symmetric stock-compatible lifetime,
  is therefore not safe. This applies even to a host-local CActor, distinct
  from the story actor.

The next actual milestone needs to initialize one nonfocused host CActor
under the exact host-owned CSE/lease/birth: verified local stock actor section,
role-appropriate movement/physics, required actor memory/location and inventory
resources, actual model with stock local skeleton/motion prerequisites, and
an explicit stock-dispatch admission/withdrawal boundary. The story actor,
`g_actor`, and `CurrentEntity` must remain unchanged. After genuine admission,
use the **existing** `CActor::renderable_Render` path: it submits the real
`Visual()` and `XFORM()` and then renders its own inventory/attachments. Do not
retain that lease's `PendingMesh` as a second visual, or bypass the stock actor
with another proxy. Model root is horizontal `rotateY(-stock_model_yaw)` and
position; wire look pitch belongs to the validated torso/camera, not root tilt.
Movement must come from the actual host-applied body, not untrusted keyboard
input or an independent client simulation. Until a symmetric, verified
native lifetime exists, there is no stock registration, script/AI activation,
new physics simulation, or gameplay Ready. Actual game assets and main-pass
visibility still need the matched retail CoP test.

`tests/native_actor_visual_admission_audit.py --engine <pinned-checkout>`
checks the exact stock dependency and unguarded map dispatch against pristine
source at the pinned revision (even if local engine overlay edits exist).
This is a low-memory source witness, not a renderer/physics runtime test. It
complements the existing native `Prepared` fixture which verifies the real
stock CActor object is detached and has neither visual nor physics during
allocation/teardown. No incomplete actor is put into a live ID map or fed a
stock packet merely to provoke failure.

## Explicit native client Game resource prerequisite

The next source-matched fixture adds an isolated native single-client Game
resource alongside, but not inside, the actual loaded observer. A generic
stock Game construction is still unsound: `game_cl_GameState()` loads its
MainMenu account and schedules itself; `WeaponUsageStatistic::Clear` reads
`Level().timeServer()`, and `OnSwitchPhase` assumes a live statistic object.
The ordinary `ScheduledBase::~ScheduledBase` even queues `Unregister` in a
non-DEBUG build. Skipping the derived constructor's scheduler call alone
would leave an invalid deferred scheduler operation at teardown.

Use the separate full-engine source option `--prepared-guest-game-context`
only together with `--prepared-guest-actor`:

```
python tools/patch_openxray.py --check --prepared-guest-actor --prepared-guest-game-context
python tools/patch_openxray.py --prepared-guest-actor --prepared-guest-game-context
```

This changes actual pinned `game_GameState`, `game_cl_GameState`,
`game_cl_Single`, `game_PlayerState`, offline account and ScheduledBase
constructor/destructor paths only for the explicit prepared role. A reserved
bit in `SchedulerData` (checked for unchanged size in the native fixture)
is initialized and read only by `ScheduledBase`, not the independent
`CGameObject` scheduler; in that role the original unregister operation is
not enqueued. The default engine overlay does not edit these scheduler or
client constructor sources, and the stock authority clock-write guards are
preserved in the explicit full-kit patch. All engine modules must be rebuilt
from the same source; this is not available in a standalone xrGame DLL.

`guest_game::Prepared` is an actual private `game_cl_Single` subclass resource
with a stock, fully initialized offline local_player. It has no supplied or
loaded online account, keeps its native local-client ID zero and local actor
GameID `UINT16_MAX` (SKIP, not LOCAL/READY), and initializes campaign
phase/round plus exact full captured calendar clocks. The expected host
entity/client IDs in `guest_game::Seed` are a *construction input*, not an
installed local ID or an ownership claim. The object exposes no Game pointer.
Its clock getters use only the captured sample and its local clock mutation,
network import, spawn, pickup, UI connection and scheduler callbacks are
refused. The original factory path and ordinary SP client behavior are
unchanged. Its stock Game and PlayerState destruction is explicit and
never touches an installed world, story actor or local profile.

There is **no live caller** of this resource; current NPSB receipt has identity
and body state, not the complete clock/phase fields. The fixture accepts a
validated local seed for constructor verification only. The actual host
clock source must sample the current native Single `IGameState` under the
same exact live owner/Offer/lease, including campaign-start, current game,
current environment and finite **positive** time factors, INPROGRESS phase,
round and host phase-start tick. Zero or fabricated clocks are refused;
`EnvironmentState.clock_ms` is only time of day and cannot establish the
calendar epoch or campaign start. The `phase_started` field belongs to the
host's 32-bit server time domain; it is not a guest timer. A future admitted
context needs a bounded host sample/age mapping and fence on load/epoch
replacement. This fixture performs no local extrapolation or clock replay.

The `prepared_guest_game_seed` portable test checks accepted full clock/owner
inputs and rejects missing/invalid IDs, missing start, wrong phase, invalid
calendar, nonfinite/zero/negative factors. The `check_prepared_guest_game_overlay.py`
source audit checks the new explicit constructor/scheduler guard, preserved
ordinary behavior and no `CLevel::game` installation. The separate
`oxrmp_check_prepared_guest_game` Linux native target is intended to exercise
real patched stock Game/PlayerState constructors, no-global-state changes,
exact sampled clock getters, invalid local IDs, stale configuration fencing
and repeated destruction. Until that target is built and run against a
matching full engine, source validation is not a native execution result.

The audited next admission barriers remain concrete:

- A stock CObjectList sleeping row is not a safe dormant actor: `net_Register`
  overwrites blindly, `net_Unregister` clears by ID irrespective of pointer,
  and `CLevel::cl_Process_Event` / `CObjectList::net_Import` can dispatch to
  `net_Find` rows regardless of local Ready/processing state. Do not insert
  a partially prepared actor into that table. Native ownership, dispatch
  role guards, active registration and inverse unregistration require a
  single owner transaction after the dependencies actually exist.
- `CPHMovementControl::AllocateCharacterObject(actor)` calls
  `IsGameTypeSingle()` via the persistent GameType, not just Game::Type.
  The actual active guest controller needs a consistent explicit persistent
  role and host difficulty. The stock `CPHWorld::Create` registers its
  Device frame callback before finishing collision initialization; a real
  serverless role must acquire a single world under an owner barrier and
  destroy its actor physical objects before removing the world callback
  and freeing collision/model state. Do not call generic net_start_client4.
- `CUIGameSP::SetClGame` requires a real `game_cl_Single`; this fixture provides
  the native type only. Stock HUD/PDA immediately uses task manager, story
  singleton and inventory; `CGameTaskManager` creates actor0 storage during
  Level creation, while direct script/task UI calls bypass periodic task
  suppression. A guest-specific HUD/diary role must consume exact host
  journal observations and never activate local actor0 task mutations.
  Clear view/control before stock actor teardown references its old UI.

No local Game/HUD install, stock actor registration, physics world activation,
new ALife, generic stock packet dispatch or Ready is enabled here.
