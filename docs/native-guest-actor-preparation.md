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
