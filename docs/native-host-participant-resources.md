# Native host participant resource stage (explicit development source)

The preceding host participant creates one actual nonstory `CActor` with an independent empty real `CInventory`, mapped by exact committed server CSE/client but quarantined from generic stock ID lookup and all active scene queues. This stage prepares the actual local resources that a future host solver and AI-visible role need. It does **not** make a player Ready or claim stock NPC reaction.

## Matched build and local opt-in

Use a fresh pinned full source checkout, never one-DLL overlay: `--native-guest-host-resources-fixture` adds to all options required by `--native-guest-host-participant-fixture`. The optional source can compose with `--persistent-guest-frontend`; the complete xrGame/xrEngine/xrPhysics pair must be rebuilt. No normal MSBuild/packaging or current launcher accepts this additional flag. The running host fixture must have `OXRMP_HOST_NATIVE_PARTICIPANT_FIXTURE=1` plus `OXRMP_HOST_NATIVE_PARTICIPANT_RESOURCES_FIXTURE=1` and all prior explicit authorization/host runtime checks. Source patch alone does nothing. No new network messages are added.

## Actual owner resources

- Exact current native ordinary host `CPHWorld` identity: actual `CObjectSpace`, `CObjectList`, registered ordinary frame role, not the prepared-only guest world, not in processing/frozen state. Local authoritative collision-backed pose must be finite and in actual CFORM bounds.
- Real `CCharacterPhysicsSupport` and `CPHActorCharacter` native subtype attached to the same actual host CActor, distinct from story actor. The explicit new constructor does **not** call the ordinary origin `SetPosition` against a live map. It allocates a dormant native controller, sets the actual owner/restrictor and configures stock controller boxes/mass/speed/jump/material from validated actual local installed actor configuration. Reads the actual controller cache at the approved host foot, never the uninitialized empty character body position. No ODE body, space, solver object row, capture or spatial registration exists. The actual native movement owner can be used by a later proven activation stage.
- Native empty material/step/sound resources belong to this same CActor and actual movement controller. Condition resource was allocated previously; loaded movement thresholds/real condition updates still require the independently reviewed next stage.
- Real stock model is resolved from the actual story actor's default local outfit path and verified installed OGF, not an arbitrary guest path. Actual animated kinematics, 12 stock rig bones, three original native idle cycles, finite transforms, and only the four pure owned CActor look callbacks are checked. The model stays private/invisible; current existing pending mesh remains the only host presentation. No stock `OnChangeVisual`, `g_SetAnimation`, script, renderer queue or scheduler.
- Actual `CCF_Skeleton` owned by this exact CActor. Before calling the native private `BuildTopLevel` and `BuildState`, check valid local model bounds, exact owner/shape, finite positive bone transforms, pickable native sphere/box/cylinder dimensions. Read real native resulting elements. Initialize native frame stamps, do not call generic `_RayQuery` or register the CActor in the spatial database.
- Real `CAI_ObjectLocation` object seeded from the accepted current foot using actual current level graph and native game-level cross table, with a matching game graph level. Reject if a valid exact graph vertex isn't available. No ALife actor ID, story substitution or publish to NPC vision/relations.

Every fresh host accepted sample updates the existing native controller cache, actual AI location, model bone orientation and CForm. The old prepared descriptor is published only while exact private native owner/resources continue to resolve. If resources cannot be constructed, controller/graph/model evidence changes, or a pause/fence/teardown occurs, no new descriptor is issued and exact owner inverse runs. The stock Gate must consume the row before Level/ALife world destruction; a reentrant stock teardown during a model/resource transaction fails stop instead of freeing executing code. The inverse destroys owned CForm before returning the model to the stock pool, clears the actual actor-owned look callbacks/idle buffers, removes the private AI location, then unregisters exact map row and destroys the actual CActor resources before CSE/owner marks retire.

## Verified source/native compile

Against pinned actual native OpenXRay source (isolated clone): default and both new optional source combinations, exact build-helper plan, and 12 prior pinned/optional overlay audits passed. Separate actual g++ native syntax checks passed for patched `Actor.cpp`, `Level.cpp`, `PHMovementControl.cpp`, `CharacterPhysicsSupport.cpp`, `xr_collide_form.cpp`, `PHWorld.cpp` and the additional cold native world-negative fixture source. The cold negative test will require the exact fully matched native link; it has not been run with this stage. No installed retail skin/CFORM/host campaign resources were loaded or exercised, no solver/body was activated, and no Windows matched build was produced.

## Boundary remaining

This does not expose a native physical body to the running host solver, install AI/visibility/scheduler/script membership, provide actual damage/weapon interaction, or give the guest stock `Ready`. Stock `CEnemyManager::useful()` requires real AI vertex and can call Lua; `CGameObject::lua_game_object()` requires `m_spawned`, and standard net_Spawn/Die use story singleton effects. The next explicit active role must prove native body creation and checked solver, script/role/scene lifecycle and all inverse callbacks; stock story actor, A-Life and Lua quest singleton must stay protected. Only then can actual participant-specific inventory, quest execution, authoritative typed controls and NPC awareness become real gameplay.

Separate Linux source-build path (all stages explicit; old Body-only helper remains unchanged and refuses newer switches):

```sh
python3 tools/native_host_resources_fixture_build.py source-check
# In a fresh disposable committed source clone only, after source preflight:
python3 tools/native_host_resources_fixture_build.py linux-build --development-only --jobs 1
```

This path checks the exact full macro set (including both persistent guest and host roles), 12 source audits, portable resource/protection tests and the prior real cold native targets. It requires the exact real persistent guest-body and selective host map fixture output before reporting matching build success. It deliberately does not start either game, generate a distribution/manifest, or authorize Windows launch. The live host resources path still requires a genuine local game/asset test, which a cold target cannot establish.
