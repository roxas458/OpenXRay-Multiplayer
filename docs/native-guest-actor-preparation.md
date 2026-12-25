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

The explicit matched full-kit Viewer mode `OXRMP_LOCAL_PREPARED_GAME=1`
(requires the existing NPSB actor opt-in) subscribes to OV2 **only after** the
actual map, local pairing, exact current own actor descriptor and member
marker have been rechecked. The shared `native_guest_actor::GameClock` DTO
samples actual host Single Game/ALife under the exact current owner, Offer,
grant, world, actor birth and member. It contains complete calendar times,
positive factors, INPROGRESS phase, stock round, difficulty, paused flag and
relative `phase_elapsed_ms`; it never uses the weather clock-of-day fallback.
Host elapsed time is not a local stock phase-start tick. The private dormant
native Game holds only the immutable captured sample and forbids `StartTime()`;
its inherited phase-start fields are sentinel values, not a local time
projection. Only a genuinely admitted future Game may derive a local modulo
u32 phase-start tick using its actual local server clock and current host
elapsed sample. Nothing extrapolates or executes a clock replay here.

The native Game owner re-reads both the current actor and Game descriptors
after allocation (and after optional dormant controller preparation), checks
the actual local asset proof, retains the exact actor and Game resource
births, and validates monotonic fresh clock receipts each frame. It never
substitutes a newer Game resource or local owner into the old fence. A pause
in explicit physics preparation, changed difficulty, replaced member/actor,
expired receipt, withdrawal, map or lifetime change retires the dependent
resources. Old hosts silently lacking OV2 time out; the original actor-only
viewer is unchanged. The additional `OXRMP_LOCAL_PREPARED_PHYSICS=1` requires
the explicit matched physics fixture and holds only the actual dormant
controller/material/step/empty sound resource proof, not an ODE body. Teardown
revokes evidence immediately and destroys actor resources before their Game
resource at the Viewer owner boundary. No stock Game is attached to Level,
no native actor is registered and no Ready is sent.

The `prepared_guest_game_seed` portable test checks accepted full clock/owner
inputs and rejects missing/invalid IDs, missing start, wrong phase, invalid
calendar, nonfinite/zero/negative factors. The `check_prepared_guest_game_overlay.py`
source audit checks the new explicit constructor/scheduler guard, preserved
ordinary behavior and no `CLevel::game` installation. The separate
`oxrmp_check_prepared_guest_game` Linux native target is intended to exercise
real patched stock Game/PlayerState constructors, no-global-state changes,
exact sampled clock getters, invalid local IDs, stale configuration fencing
and repeated destruction. The modified pinned Debug stock translation units (`ISheduled.cpp`,
`player_account.cpp`, `game_base.cpp`, `game_cl_base.cpp`, `game_cl_single.cpp`)
and the native fixture were compiled separately and linked with the real
pinned native Debug libraries. Five repeated fixture executions passed.
The ordinary and combined optional source overlay audits and portable
Release/UBSan seed tests also passed. This validates the edited native
construction/destruction under Debug; it is not a complete optional-engine
kit build, a native Release execution of the non-DEBUG scheduler path, a
real host clock receipt, or retail guest admission. The revised shared OV2
relative-phase construction also passed a current three-run native Debug
fixture recheck and optional Level_start TU compile, as noted below.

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

## Remaining native CActor resources without a physics world

The optional `--prepared-guest-physics` source fixture requires both
`--prepared-guest-actor` and `--prepared-guest-game-context`. It extends one
already-created `guest_actor::Prepared` resource exactly once. It does not
construct another actor or run `CActor::_construct` a second time (the stock
chain would replace the existing actor condition), nor call `Load`, `reload`,
`reinit`, `net_Spawn`, create an ODE body, or register an actor/character.

The internal fixture transition requires an actual matching dormant stock
Game resource and expected native owner seed; it retains only the Game's
weak resource lifetime. Source or config retirement and a different Game
birth invalidate the actor proof. A successful transition checks the same
original condition and first-eye camera identities. Repeated preparation with
the same Game returns false without creating duplicate resources. The explicit OV2 Viewer mode now calls this resource-only transition only
after the exact current Game witness and repeated receipt/world checks. An
arbitrary local seed still cannot establish host ownership, clock or actor
admission.

The real `CCharacterPhysicsSupport(etActor)` uses a narrow explicit local
single-controller role instead of reading or mutating the persistent GameType
before actual activation. Its stock `CPHMovementControl` owns a genuine
`CPHActorCharacter(true)` with the stock restrictors and exact actor backpointer.
It does not run the ordinary allocator's `SetPosition(vPosition)` path, which
in DEBUG reads global physics boundaries even before a body exists. The
controller has no body, geometry space, active physics island registration,
capture, or physics spatial node, and its owning physics world is absent.
The fixture also builds the real `CMaterialManager` with exact movement and
actor owners but no loaded physics material, the existing `CStepManager`
owner, and distinct real holder/support `CPHSoundPlayer` objects with no
sound handles. The empty sound helper destructor avoids a null Sound manager
only when there is no real source; regular active sound teardown is unchanged.
There is no global dedicated, difficulty, camera or GameType mutation.

Both default and combined optional overlay source audits check that the
ordinary controller and sound paths remain available, the explicit dormant
path skips world-relative pose application, and previously integrated actor,
Game and host lifecycle hooks remain present. The separate Linux target
`oxrmp_check_prepared_guest_physics` is intended to run real patched native
resource ctor/dtor, verify independent Game lifetimes and exact retained
actor condition/camera, and confirm empty world/registry/spatial states even
with the persistent GameType deliberately set to Deathmatch. Eight edited/current pinned Debug stock/test translation units
(`CharacterPhysicsSupport.cpp`, `PHMovementControl.cpp`, `PHSoundPlayer.cpp`,
`entity_alive.cpp`, `game_cl_single.cpp`, `Actor.cpp`, `step_manager.cpp` and
`native_prepared_guest_physics.cpp`) were compiled serially and linked with
the actual pinned Debug libraries plus the previously verified unchanged
stock constructor/base objects. The actual native fixture passed five
repeated executions, including same-Game duplicate rejection, different
Game birth invalidation, retired Game resource fencing, genuine teardown and
unchanged persistent type, actor flags and object/physics spatial counts.
This is edited-native Debug resource execution, not a complete matched
engine kit, native Release run or active-world/retail playtest.

This is not an active character physics test. The next actual activation
needs the locally mounted verified collision/material world, the exact typed
host clock/difficulty/current controller owner, an initialized role-bound
Game and the local scene's stock dispatch/registration ownership. A stock
`CPHWorld::Create` installs a Device frame callback before completing the
world, while `CPHMovementControl::CreateCharacter` activates an ODE character
and registers its spatial node. They must be separately transacted at a
quiescent owner boundary. `CPHSimpleCharacter::Destroy` requires an existing
world that is neither processing nor frozen and a nonfrozen character;
freezing everything is not a valid destructor prerequisite. The active body
must be removed before its exact world, not leaked into generic Level cleanup.
No admission or co-op gameplay is claimed by this resource-only fixture.

The new `prepared_guest_game_binding` UBSan and `prepared_guest_game_owner_order`
portable tests verify the exact OV2 capture/freshness/birth fence, relative
phase sample, no Game creation before the verified snapshot, post-allocation
withdrawal, duplicate resource prevention, paused physics refusal and
actor-first owner cleanup. The actual real ENet Ticket regression (including
explicit Game opt-in and a portable host with no native CSE or OV2 source)
rejects subscription/observations both before and after pairing and after
member replacement. These tests are not a live retail map or proof of native
Game admission.

## Exact one-shot quiescent stock solver proof on the local loaded map

The next explicit source-matched fixture option is `--prepared-guest-world`;
it requires all three prepared Actor/Game/Physics options and a matching full
engine/renderer rebuild. There is a separate internal local mode
`OXRMP_LOCAL_PREPARED_WORLD=1` on top of the explicit local Game+Physics
preparation flags. No release launcher sets it. It is not a continuous
spectator/playing mode: after the exact local static map, host OV1/OV2 owner
and both actual native resource witnesses, it performs the one synchronous
world proof and closes to the title. It denies a paused host clock or
changed difficulty and never introduces a world before these prerequisites.

The `xrPhysics` role initializes the actual stock `CPHWorld` core, including
its stock collision mesh/ray/contact resources and configured solver
parameters, under an exact process-local serial and owner thread. The active
world singleton is real, not a stub or a substituted Game. The prepared
role does **not** register itself in Device's frame sequence. Stock
step/freeze/object/update/commander and contact callback entry points reject
the prepared role, and ordinary world destruction cannot steal this owner.
The known character-body constructor rejects the role before creating its
ODE geometry or registering anything. No stock Game, HUD, actor, task,
connection or simulation callback is activated.

Before the real native allocation, the engine verifies an actual nonempty
synchronized CDB model, coherent finite local bounds/vertices/triangle
indices, valid remapped material indices in the actual loaded CoP GMLib
material table and CRC, sane local solver/configuration values, an empty
CObjectList including its native ID map and active/sleeping/deferred/crow
state, and no existing world/custom ODE class or contact allocation owner.
The constructor is the same stock core; there is no replacement collision
mesh or invented material in the production native path. The exact
world witness keeps native pointers, material table identity, CRC and bounds;
its real stock body/update/frozen/recent/commander/contact state must remain
empty, with zero solver steps. A new stage cannot take over an already
existing active or prepared world.

The Viewer checks the fresh actual paired host receipt and mounted world
proof again while the native lease exists. Even on this recheck's failure,
the one-shot owner destroys the dependent actor resources first, then the
Game resource, then the exact empty native solver, restores idle physics
parameter/bounds state and proves the singleton gone. The world does not
survive the owner frame, so existing cold spectator guards stay unchanged;
no stock Level callback or destruction inherits a prepared world. Native
stock allocation/solver initialization is not recoverable by pretending to
be ready on a partial failure; uncertain nonempty or foreign teardown is
fail-closed in this explicit development role.

The portable `prepared_guest_world_order` test verifies success, refusal,
withdrawal and thrown recheck all unwind actor/Game before the owned world.
The actual source audit covers the optional shared stock constructor,
frame/body/solver and exact registration guards while ordinary source is
unchanged. The separate `oxrmp_check_prepared_guest_world` native Linux
fixture constructs a tiny **synthetic** local CDB and CoP material file
through the real stock engine loaders, checks rejection of an invalid
remapped triangle material and duplicate/stale world serial, creates the
actual quiescent native solver with the genuine prepared actor/Game
resources, and then checks exact inverse teardown. The edited pinned Debug
`PHWorld.cpp`, `PHSimpleCharacter.cpp`, `Level_start.cpp` and native fixture
TUs compiled individually. The actual native executable linked against the
real pinned native Debug libraries plus the previously verified unchanged
constructor/resource objects, and passed three repeated executions of real
CDB/material loading, actual solver resource creation and actor/Game-first
world-last retirement (including a refused recheck and recreate). Zero
solver steps, no body and empty registration were checked. This is native
Debug resource execution, not a fully rebuilt optional kit, native Release
execution, active controller or Windows retail playtest. No protected retail
assets are needed or included in this fixture.

The prior OV2 dormant Game integration's updated `Level_start.cpp`, stock
Game and actor sources compiled in the actual pinned Debug engine context;
current native Game/controller fixture binaries ran three times each against
the pinned libraries, using the common relative-phase GameClock DTO. They
still validate only resource construction, not a live retail map or actual
Windows gameplay.

## Exact private native body proof (optional source fixture)

The next matched local full-engine option is `--prepared-guest-body` (requires
all earlier prepared actor/Game/physics/world options). The internal
`OXRMP_LOCAL_PREPARED_BODY=1` selects this one-shot path only when the
existing actor/Game/physics/world local fixture options are all explicitly
enabled. It is not a normal launcher mode, release build, or stock player
admission.

On the owner thread, after the exact fresh OV1 native host owner and OV2
sampled game clock, local scene identity/CFORM and real dormant controller
resources are verified, the proof reads the installed stock `[actor]`
configuration and material library. It does not accept a network-defined
actor section, body size, or local position. Actual standing capsule
dimensions and local static CDB support/clearance at the host-approved
centimetre foot are checked conservatively (including the outer wheel
footprint, local slope/material and interior box). A valid host kinematic
foot may still be refused by the larger local stock controller. A moving or
changed host receipt during this synchronous probe is also refused; there
is no guessed position, local prediction or teleport.

A dedicated stock `CPHActorCharacter` preparation route uses the existing
native ODE body/space/island and all actor restrictor geometry constructors.
The true detached CActor horizontal root and first-eye view direction are
seeded using the stock yaw/pitch convention before publication. The upright
axisymmetric physics collider retains its stock body orientation. Unlike
ordinary stock character Create, the explicit path defers native world and
physics-spatial registration until the body has the host-approved **foot**,
all local geometry/material parameters have been applied and actual native
geometry/readback are checked. The prepared world authorizes only this one
exact native pointer to enter and leave its lists. The normal scene index
allows only retained static renderer light/hemi entries (no spectator
projection, campaign object, AI or collision row), and the native physics
index is checked in full. Stock ObjectList/NETID, stock Game, actor/control/
view pointers, rendering/AI/story/HUD, packet export, solver stepping,
physics callbacks and Ready remain unavailable.

The exact native body is destroyed before actor/Game/solver, even when the
host/asset evidence is withdrawn. The empty solver restores its actual
custom ODE gravity, ERP, CFM, iteration and auto-enable-depth scalars as
well as xrPhysics globals; a changed light-only presentation invalidates the
proof but doesn't strand an otherwise safely retired solver. No physical
body, participant, inventory or world state is written to a campaign save.

The source fixture extends `oxrmp_check_prepared_guest_world` when this
option is enabled. Its cold synthetic CDB/material scene tests native initial
foot, horizontal root basis, positive-up first-eye look, actual health,
geometry ownership and zero solver ticks, exact body/world inverse and
bad/retired owner evidence. Pinned Linux Debug verification compiled the
actual PHWorld, PHSimpleCharacter, PHActorCharacter, PHObject,
PHMovementControl, Actor, Level_start and native fixture translation units.
The executable linked the changed real native objects with the already
fully built matched pre-body engine libraries, then ran the actual native
body/empty-solver fixture **three times, all passed**. This verifies the
edited constructor, geometry, registration and inverse paths against the
stock pin, not a complete newly linked body-enabled engine kit. Portable
nested owner-order (strict C++17 and C++20 with UBSan), the extracted actual
Viewer Game owner fixture including body success/withdrawal/moved-receipt
paths, and pristine default/composed pinned source-context audits passed.
Neither these tests nor the native cold fixture establish playable retail
Windows co-op, independent guest input/combat or stock game admission. Those require subsequent real active actor,
controller, Game/UI and scheduler transactions.

## Persistent quarantined guest frontend (matched source-only option)

The explicit `--persistent-guest-frontend` overlay composes the prior prepared
actor/Game/physics/world/body options. The controlled spectator may request
this developer-only route with `OXRMP_LOCAL_PERSISTENT_GUEST=1`; it is not a
production installer or default launcher mode. It is not a stock campaign
client and does not advertise Ready or allow gameplay actions.

The verified static viewer reservation is consumed before CLevel constructs
its task manager and HUD, installing a deny-only immutable frontend role. The
ordinary stock actor0 task manager, stock HUD and native network ingress are
not activated on this level. Once the guest has explicitly paired, the scope
must match both the current native host actor descriptor (OV1) and the sampled
host Game clock (OV2), exact local asset identity, member, grant, world and live
socket. The loaded map's own native name is verified independently. The owner
then prepares its actual CActor and Game, actual local solver and correctly
configured native body, and registers the actor's exact nonzero host native ID
in a protected local NETID row. Stock `net_Find`, ordinary native packet/event
routes and object/scheduler lists cannot discover or act on this quarantined
row. The actor has a distinct genuine empty constructor inventory bound to its
own native InventoryOwner; stock inventory operations and item attachment are
not enabled. No second ALife, story actor, stock current control/view, actor0
story state or `bReady` are installed.

The actual owned single Game context is attached to the local CLevel only
with the matching actor/body and the current host clock sample. It has a
separate local player state but is neither connected nor scheduled. `StartTime`
is projected using the real local Level server clock and the verified host's
relative elapsed phase time, not copied from the host's raw boot tick. Real
clock context, difficulty and physical body remain scoped to one owner.
Later frames accept only the same exact fresh native owner identity and
monotonic receipts, advancing the body through actual local swept CDB clearance
at the configured native size. The native body foot, root orientation, health,
movement cache and independent native first-eye camera use only confirmed host
pose. Actual model, bone/animation and local camera height preflight use local
stock configuration/assets; no generic spawn/Load, local pose prediction or
solver stepping. The Scene publishes its exact own render-only native spatial
rows alongside the original static lights, never wildcard gameplay objects.
Input remains the existing pending typed host authority, not native guest
stock controls. Personal actions are suppressed while the quarantine is held;
the shared journal is still read-only.

On stale receipt/clock, changed scope, partial preparation, scene/model/pose
refusal or disconnect, presentation and new work stop immediately. After
render callbacks drain, the exact Scene rows are removed, the own camera/model
is retired, the private actor NETID row and empty inventory bind are unwound,
the native body and actor destroyed, then the attached Game detached and
retired, and finally the quiescent solver and static map are released. Nothing
is written into a stock campaign save. Ready, actual independent host
participant admission, active physics/input/quest authority and new item
ownership are separate implementation boundaries.

### Verification and limitations

Pinned Linux Debug source verification compiled all changed actual native
translation units: ObjectList, PHWorld, PHSimpleCharacter, PHActorCharacter,
PHObject, PHMovementControl, Inventory, InventoryOwner, Actor, game_cl_single,
Level_start, Level, Level_network, Level_network_messages and
Level_network_spawn, plus the native fixture. The edited actor/body/row/
inventory fixtures linked with known matched pre-body native libraries and
ran **three times, all passed**: actual protected native NETID registration,
independent empty native inventory, confirmed host foot and +90/+30 degree
orientation, actual local configured first-eye height, native swept body move
without solver ticks, exact duplicate and stale/blocked path refusal, real
native scene-row empty publication/foreign row refusal, and complete reverse
retirement. This is a cold native resource fixture; it is not a complete
newly linked persistent engine kit. The extracted actual `PersistentFrontend`
orchestration also runs against receipt/resource spies under UBSan and checks
one owner held across frames, partial failures, withdrawal and inverse order.

The actual persistent Level/Game attachment and native renderer integration
compile, but have not yet been executed on a loaded retail map/GPU in the
newly matched full engine. The host's current OV1/OV2 provider still represents
a pending participant, not production admitted gameplay. No claim is made of
playable Windows two-copy co-op, live stock input/combat, quest turn-in or
shared ordinary item pickup. A future admitted host/guest transaction needs
real host native actor ownership, binding/phase/ack authority, exact appropriate
active native controller and story/item callback boundaries before those
operations or production Ready can be enabled.

### Typed managed-role handshake (OV4; no current native host grant caller)

The extra local-only developer option `OXRMP_LOCAL_MANAGED_GUEST=1`, on top
of the matched persistent frontend, requests an independent typed managed
role **only while** the exact actual local actor/body/Game/camera and Scene
rows are retained. The request names the verified current Offer, pending
transport grant/world, exact native ID/client/birth/member and actual observed
actor and Game sequences. It is not a stock packet, installation proof the
host can trust, or native Ready. The host can see the exact request only when
its explicit role listener is enabled and current own OV1/OV2/pairing/lease
remain valid. Requests cannot activate the host on their own.

The host's `native_guest_role::HostEvidence` is privately constructed by the
actual native Registry; source identity must equal its exact already
published native actor source, with separate current role and controller
lifetime marks. Its synchronous owner-thread read callback must check actual
managed host actor, native independent owner, story exclusions and active
stock controller, then report a strictly scoped role generation and an
actual nonzero solved physics-step count. The current native host
quarantine deliberately **does not call** this grant publisher. The only
current proof source is test-only; an ordinary native pending CSE or detached
host actor is not a role. No callback or engine pointer is retained by ENet
polling, and role source revalidation is required on current frames.

Guest acceptance is separate from stock Game state: it acknowledges only a
fresh exact own role receipt whose OV1/OV2 sequence is already installed in
its retained local native body/Game/Scene, not merely received from ENet.
Host authorization remains absent until a scoped acknowledgement is received,
and expires unless new receipt sequences are actually acknowledged. A cached
unchanged solver count cannot extend the separate solved-step freshness window. An old
receipt, missing current source, stale ACK, socket/pairing/owner/clock loss,
explicit release, or changed grant/birth withdraws the role without same-grant
resurrection. Before native managed input is implemented, a locally acknowledged
managed role suppresses pending kinematic movement (zero axes heartbeat only);
there is no new gameplay item or quest action, no host pose override, and no
stock connected/Ready flag.

Portable strict C++17 ENet verification linked the edited actual endpoint
with matching portable core/ENet libs: exact request, wrong binding/mark/source
refusal, host candidate not yet acknowledged, new solved-step acknowledgement,
source withdrawal, new Offer/birth and stale-ACK expiry with no resurrection
or Ready passed. The codec and lifetime mirror pass C++20 UBSan; extracted
actual persistent owner sequencing with spies proves waiting without receipt,
no acknowledgement before the matching local actor/clock sequence is installed,
acknowledgement only on exact retained context, and withdrawal/retirement.
This adds the transport and guest owner boundary, not a gameplay host actor.

### Exact managed story exclusion and action witness

A separate `managed_host_participant` Book role uses the verified campaign
GUID only as a **tagged canonical story-owner key**, not an account, ordinary
player GUID, or personal inventory Binding. Its actual guest member remains
independently verified and distinct. The managed identity includes the host's
native birth, pending grant, separate managed generation and exact protected
IGameObject row pointer. The ordinary stock role verifier is unchanged and
cannot claim this managed role merely by setting a wire flag.

Only the native Registry can construct `ManagedEvidence`, with independent
real role/controller/scene/actor/owner/lease lifetime witnesses. A deny-only
Book claim must exist before activating the protected actor's native body.
The matched native verifier resolves the exact private map pointer (before
casting), independent CActor/CInventoryOwner/CSE/client backreferences, actual
actor0 story owner, current native host Level/campaign GUID and ALife
exclusion. It rejects stock guest Connected, Ready, spawn and ordinary
control/view flags. A separate controller scope requires actual loaded native
movement condition and a genuine body in the active stock solver, but is
only for zero-input provisioning and solved native observation before OV4 ACK.
Typed action scope additionally requires independent current role/ACK evidence;
`verified_host_actor` returns only that exact actual host actor/inventory/CSE/
client/Level view. Protected map erase and actor lifetime retirement are
required before releasing the deny-only Book; ordinary hidden `net_Find`
absence alone never releases it.

Portable C++17 and C++20 UBSan managed-scope and existing stock role tests pass
with pinned source audit. The active solver/native movement checks require the
matching host participant and movement source kit. This stage does not mint a
host role from the detached resource fixture; actual body installation and
owner-frame controller bridge are subsequent integrated native verification.

The native pending-resident owner also now has an irrevocable, exact local
handoff for a single verified managed role. It retains the existing privately
paired lease, but once the role takes ownership the old CDB body cannot move,
perform legacy item/dialogue actions, supply contact/custody positions, or
resume authority after role withdrawal. The existing OC transport heartbeat
can only be refreshed from actual native solved host state after takeover;
rate-rejected feedback cannot refresh the old reported seed. Host/remote
presentation of this private participant uses only a subsequent real solved
sample, never the older pending pose (the separate renderer proxy remains a
proxy until genuine managed actor rendering is installed). Portable owner
contract tests cover exact lease/mark, strictly advancing solved steps, stale
sample expiry and same-Offer no-fallback. Activation remains contingent on the
actual managed Registry/host native body/controller transaction.

### Actual host neutral solver owner frame (matched bootstrap only)

The full matched host body fixture can be requested with the additional
explicit `OXRMP_HOST_NATIVE_MANAGED_ROLE_FIXTURE=1` alongside the previous
host private native participant and resources options. An exact guest OV4
request and real host candidate resources are required before taking over.
The Registry installs the distinct deny-only managed Book first, then holds
the exact pending lease (no old kinematic movement or actions), then creates
the actual host's protected native body and opens its own real HostController.
This fixture is not enabled by ordinary `HostObserverWalk` or production
launcher paths. A missing matching build/owner proof refuses this route.

Each host Level owner frame (before the actual non-MT stock solver) observes
only a genuine advanced physical step. Motion controller observation and
independent actual HostParticipant body/CForm/AI readback must agree exactly
on step, body and pitch before the canonical private CSE is updated, the
verified actual solved OC heartbeat/presentation supplied, and native OV1/OV2
published. No pending CDB seed can move the native actor after takeover.
Neutral control is then applied for the next stock step. An advance without
both genuine native readbacks, wrong step, stale scope or failed exact inverse
is a refusal, not an accepted position.

The current stock body bootstrap intentionally excludes dynamic object
contact/merge callbacks. Its actual static contacts and physics solve are
useful provisioning evidence, but **do not create a gameplay managed role**.
The actual Registry claim has no action-admission witness, and this owner
frame does not publish an OV4 grant or consume managed movement wishes. When
actual dynamic role authority is implemented, it must independently prove
that native role before role publication and guest ACK. No stock Connected,
Ready, ASPLAYER, ALife takeover, story actor or quest/item mutation is created
here. Withdrawal disables the role listener, retires the exact pending control
lease/role, closes the actual native actor/body/protected row, retires its
movement owner against the real detached actor, then releases Book and removes
its CSE/native client. No reversion to old pending CDB authority occurs.

Native integration check: exact committed matched source tree
`94f9243c95d597413738f0238f02c3b0b668dbd0` at `95565aa`, stock engine pin
`e973013044fd9afcfa4eb214a811988d14b71a0d`, all eleven optional source flags
applied. The actual edited `Level.cpp` (including Registry/Runtime,
pending-resident handoff, typed quest/currency and host body integration)
compiled successfully. `actor_communication.cpp` initially caught the real
stock `GetServerClient()` return type `IClient*`; the independent actor0
owner-backreference check was corrected through the already matched typed
`story->owner` and that actual TU compiled successfully too. This is native
source compilation only, using the exact current core/adapter headers and
matching pinned external headers; no old ABI binary was linked or claimed as
the new full kit. Full linked cold fixture and actual retail runtime remain
separate verification.

### Optional actor0/companion motion (matched development kit)

With the pinned host body/contact and persistent guest frontend targets built together,
the host can explicitly set `OXRMP_HOST_NATIVE_MANAGED_MOTION_FIXTURE=1` in
addition to the host preparation, runtime, participant, resources and managed-role
switches above. Keep `OXRMP_LOCAL_MANAGED_GUEST=1` on the retained local viewer.
The switch is ignored when the managed-role path is not requested; a
body-only build cannot admit physical movement by setting an environment variable.

The story actor stays under stock control. The companion controller is independent.
Before the viewer can move it, the host must arm and recheck the *actual* solid
actor0/companion body pair, publish its own solved body for that recipient, issue a
role citing a published step, and receive the viewer's acknowledgement. Only that
recipient's typed input reaches the controller. An in-flight newer role is not
acknowledged on the viewer's behalf. Release, stale proof or replacement of the
body/model withdraws motion; it cannot re-enable the old kinematic input on that lease.
A pair does not have to collide to be real. Static-only mode remains neutral.

This is movement permission only, not stock Ready, combat, NPC interaction,
automatic quest/action authorization or a retail gameplay validation. With the contact kit, a grounded viewer may crouch or stand only if the
installed stock boxes have the same horizontal dimensions and the actual
level floor, ceiling, and current physical neighbors permit the new capsule.
A blocked change leaves the native stance and eye height unchanged. The exact primary collision test and the live loopback ENet role/body/input
test exercise different boundaries; neither substitutes for testing both GOG
instances with the matched Windows binaries and the original level data.

### Actual managed avatar skeletal presentation

The matched host body path now selects the installed stock actor's looping
`norm` / `cr` legs, empty-hand torso and head cycles from the completed native
solver's stance, velocity, yaw and actual acceleration state. The same-step
CForm is refreshed only after these verified local animation partitions have
been selected. The existing host display mesh receives a copied, exact
native skeleton (model fingerprint, local rig signature, body root and
visible bone transforms), not a newly invented walk/aim state or a borrowed
actor pointer. Its role mark is distinct from the pending lease; withdrawing
it hides the exact presentation even if the old transport lease survives.

A missing/non-looping clip, unsupported installed rig or active item without
an admitted native animation hides the managed visual, without changing its
independently valid solver body. No weapon, outfit, firing, reload, death clip,
stock HUD or gameplay Ready state is created by this path. This is a local
host presentation change; legacy observer wire layouts remain unchanged.
The portable solved-animation and owner-retirement tests and the pinned
renderer rig capture/override fixture cover the local contracts. Original
retail actor animation assets, Windows MSVC build and gameplay acceptance
remain to be checked using the installed game.

### Stock equipped-item animation evidence (render only)

The active actor's actual ready CWeapon, inventory slot, loaded numbered
animation group, local model fingerprint and current native stance, zoom and
reload phase now determine the exact **eligible already-playing** stock
actor action clip. The public actor0 OV9 source no longer picks a higher-weight
old weapon's attack/reload/aim blend merely because its name contains the
appropriate verb. NPC clip naming and previous wire layouts remain unchanged.

A managed protected actor can show an equipped torso only after independently
confirming the real stock CWeapon object, real active slot, exact CSE child
and native owner, live local row and visual. Its stock looping hold/aim
pose is applied to the genuine actor rig. A one-shot action is preserved only
if the actual expected torso blend is already playing without a gameplay
callback; this code never invokes equip, fire, reload, hit or stock actor
animation events. The same-step local bone frame stamps the native held item,
mesh, section and add-on flags; a later source cannot attach a different
item to an older grip pose. Unsupported or changed custody hides the display,
not its independent solver.

The current protected personal inventory still supports only the closed
ordinary supplies, not an equipped weapon. This is native read-only
presentation and a stricter live stock actor observation, **not** a new
managed weapon inventory, shooting, damage or death system. Portable
selection/receipt tests and the pinned stock source audit verify the
contract. Native Windows compilation and the actual installed animation
assets require the matching Windows test build.


### Managed cold guest rejoin from a verified live host snapshot

The explicitly retained managed local frontend now checks for a verified
common snapshot after its **actual acknowledged native role** loses authority.
This is enabled only with the existing persistent managed native developer
switches; set `OXRMP_LOCAL_AUTO_REJOIN=0` to disable it. Explicit Escape/leave
does not arm a retry. A key, click, controller action or mouse wheel in the
title menu cancels the pending retry.

The old CActor/Game/body/renderer and input are fully retired first. The title
uses a new loopback probe (bounded to 90 seconds and 15 attempts). A new save,
rollback or map change requires a strictly newer host baseline; a transient
socket loss can instead use the exact same still-live host baseline only with
a newly issued higher peer/serial, identical host session/epoch, unchanged
live-after-save basis and snapshot checksum. The host fences that baseline
before a save/load/travel, so the local file alone never qualifies. Both paths
require the same campaign/world GUIDs, local member and port, an existing
exact returning inventory checkpoint, live complete host offer, byte-verified
local export and mounted matching assets. The existing managed custody
handoff independently restores the actual audited prior guest bag if the same
live host still owns it; a new slot does not mint a second bag. A host map
change needs a new session and later epoch. An old map or another campaign is
never loaded automatically.
Only the existing restricted stock CLevel queue may open the new viewer. It
performs one fresh pairing after the new host control grant, not a replay of
any input or a stock Ready event.

This can follow a verified post-rollback snapshot or the automatically emitted
fresh common export after an actual verified private destination load. The
new host owner must match the previously sealed arrival group; it may create
only one new exclusive native save. If any host export check fails, the host
must load/save a verified checkpoint manually. If any guest check fails or
the host was fully restarted with a lower epoch, the ordinary cooperative menu remains the manual fallback. The
client never writes a stock save or creates a new starter kit through this
route.

When the host transport itself is recreated but the actual marked stock
world and CLevel birth are unchanged, the old managed body inverse retains
its audited personal bag against the original immutable private group. The
next ordinary verified host save can re-seal that exact audited bag for the
new transport epoch. This is intentionally not an automatic import across
an actual stock load, new game, or different scene: those native teardown
paths destroy the unsealed custody. Missing/changed group, different member,
foreign world or newer mismatched package never falls back to starter or to
an older current profile. A new host save is still required after a host
transport epoch change so the guest can verify a fresh common baseline. The current bounded group/native-role model and retail Windows
playthrough remain development gates, not a claim of full campaign admission.

### Native terminal edge at a stock save/route boundary

The matched owner now samples the same retained exact managed life/physics
edge both on its normal owner frame and immediately before save or travel.
This earlier preflight runs through the actual existing owner borrow; stock
checkpoint writes and route capture cannot erase a newly terminal private
CActor before its host-local life observer sees it. A negative preflight is
an ordinary veto, not a failed inverse. The confirmed terminal edge freezes
new native writes, consumes the exact previously sealed group once, and
retains its immutable stock bytes. The next Level owner tick retires the
old protected native registry before queuing the existing tagged QuickLoad.
The ordinary story actor is never killed to manufacture the rollback.

The extracted-guard regression uses actual native adapter sampling and
rollback dispatch with explicit CActor, solver and transport doubles. It
exercises the real `ManagedLife`, pinned recovery coordinator and durable
private group, including an unverified owner, typed transaction, and a
terminal contact between an owner frame and save/travel. Actual native
retail Windows condition/physics/save integration and multi-member private
checkpoint providers remain distinct acceptance gates.

### Untagged manual shared QuickLoad

A same-CLevel stock QuickLoad requested locally by an explicitly configured
managed host can now re-export the actual older shared checkpoint even while a
guest was previously connected. The original owner is retired by the existing
native lifecycle hook and its transport world fenced before the stock reader.
The request matches the exact requested stock basename, actual successful
reader receipt, marked same campaign/world/level and replacement owner. Only
an already durable, supported exact private bag group for those loaded bytes
may be carried. Current unsaved guest custody, the newest unrelated export, a
current standalone profile and starter enrollment are not substitutes.

After the ordinary event returns and the actual living replacement actor is
verified, the host uses the existing exclusive `oxrmp_cp_153_…` native writer
and freshly rechecks the exact older group before capture and writer entry.
The previous stock save/name is untouched. Its new host baseline can be used
by the existing guest reconnect runner; neither this writer nor a marked
file itself establishes Ready. A replaced scene/transport session, unsupported
or missing group, mismatched lineage, failed reader, or incomplete writer is
not automatic rejoin authority. Cross-map ordinary menu loads with actual scene replacement use the
separate local request and birth receipt below; coordinated verified travel
still uses its own arrival proof.

### Cross-map ordinary shared load

The checked local stock load console command creates one local dispatch tag
before `M_LOAD_GAME`. The actual successful direct-single local server call
must acknowledge it during the synchronous stock `Level::Send`; a queued or
unrelated stock request cannot create this permission. On the existing
cross-map response branch the target from `CSavedGameWrapper`, selected stock
server options and read-only VFS save bytes must match a previously durable
supported private group. The old transport world is fenced before the actual
stock `MakeReconnect`; native owner retirement remains the stock lifecycle
Gate's responsibility.

Only scalar old/new CLevel birth IDs, old connection epoch, campaign/world,
selected basename, compressed file receipt and the verified member group are
retained across actual CLevel destruction. The old borrowed engine owner and
unsaved private bag are not retained. The next stock reader and actual
OnAlifeSimulatorLoaded return must match the new birth, exact selected bytes,
marked world and destination. The first matching living, independently
verified stock destination owner with a newer host connection epoch may
adopt the existing one-shot exclusive writer. Its new common baseline is
eligible for the already installed bounded guest cold-rejoin runner. A missing
or mismatched group still allows the user's ordinary stock load but never
creates new guest equipment or Ready. In addition, the agreed travel arrival
writer now uses exactly the same managed inventory mode gate as route
capture, rather than the obsolete legacy-only item environment test.

The cross-map source oracle checks the actual pinned console/server/receive
composition, scene retirement/birth, loader and owner-frame call order. The
separate portable regression covers wrong request tag/options, missing group,
new scene without old retirement, changed input/world/epoch, exact older
destination group and one writer. These are not a retail Windows playthrough.
