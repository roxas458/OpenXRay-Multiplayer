# Native actor and physics foundation (0.8.0)

**Subsequent user playtest (Windows, 0.8):** a two-copy session showed the other humanoid. The equipped weapon was not visible and characters passed through each other. No screenshot is included. This does not validate the later 0.10 changes.

Pinned upstream: [OpenXRay e973013](https://github.com/OpenXRay/xray-16/commit/e973013044fd9afcfa4eb214a811988d14b71a0d).

## Architecture and limits

The local single-player sample uses the engine's g_actor. The remote presentation remains a separate render proxy. The optional native CPhysicsShellHolder is deliberately not a CActor: the upstream Actor_Network.cpp net_Spawn and net_Destroy paths manage global actor, scheduler, script binder, map markers, inventory and engine IDs. Creating an unverified second campaign actor would risk corrupting those assumptions.

The new private ISpatial_DB is initialized from loaded level bounds, owned by a shared session handle, and contains only query bodies with STYPE_SHAPE. The body unregisters before its database is released. Explicit q_sphere is a broad-phase query; CCF_Shape ray query is a separate narrow-phase diagnostic. The default does not register native bodies. NativeMovement remains an independent inactive-controller experiment. No dynamic solver response, ALife, campaign CObjectList registration, save serialization, or native remote CActor spawn is added.

## What can be tested without retail files

* Host plus two real ENet client processes: pose publication, the host pausing pose publication long enough to expire from both guests’ views while the guests still see each other, host recovery, and a guest leaving/rejoining with a fresh ID. Backlogged snapshots are coalesced per peer so the host and observer converge on the final pose. This does not start the game or simulate a campaign.
* `oxrmp_check_actor_spatial` links to the pinned engine's `xrCDB`. It queries the real render frustum with an offset mesh, moves it out, retries an invalid sector and checks that destruction removes the entry. It also checks empty mesh bounds. It does **not** load an OGF or draw pixels.

To repeat the Linux checks in a fresh checkout with the upstream Linux build dependencies installed:

```sh
git submodule update --init engines/openxray16 third_party/enet
git -C engines/openxray16 submodule update --init --recursive
cmake -S . -B build-net -DOXRMP_ENET=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-net --parallel 2 && ctest --test-dir build-net --output-on-failure
python3 tools/patch_openxray.py --check && python3 tools/patch_windows.py --check
python3 tools/patch_openxray.py
cmake -S engines/openxray16 -B build-engine -DCMAKE_BUILD_TYPE=Release
cmake --build build-engine --parallel 2 --target xrGame oxrmp_check_actor_spatial
```

A remote appearance is never a filename from the wire. Prefer a local match or known outfit; keep an existing working proxy when the next skin is unknown. A new unmatched peer can use the current/last verified local actor mesh, the engine's default actor outfit or a locally verified model in `-ModelCatalog` (semicolon-delimited). Catalog order sets fallback preference; use humanoid third-person meshes only. Without a trusted mesh the actor is tracked but is **not** rendered.

## Windows two-player acceptance test (not yet verified)

1. In a fresh checkout of this revision, run `tools\build-playtest.ps1` with VS2022 Desktop C++, CMake, Git, Python 3 and NuGet. Use the resulting matching engine files on two disposable copies of a legally installed CoP 1.6.02, per the [local packaging guide](playtest-packaging.md). Do not mix in an older DLL. No remote build is necessary.
2. Start the roles with `tools\start-playtest.ps1 -Mode host -GameRoot <host-copy>` and `tools\start-playtest.ps1 -Mode client -GameRoot <client-copy>` (localhost default). Use the host's private LAN IP on both launches if testing across two machines. Use identical builds, manifest, level and disposable saves, without experimental switches.
3. Load Zaton. Identical saves may put both players at the same point: have one walk several metres away, turn to face the other, and confirm visually from **both** windows. Check the engine logs for `actor visual ready`, `sector_valid=1` and positive `submissions` (main scene, not shadow passes). These counters alone are not proof that the model was visible.
4. Check walk, crouch, loss of focus, guest leaving, guest reconnecting and both sides reloading. Verify the missing guest disappears, the new character appears exactly once, and neither copy crashes. Keep host and client OpenXRay logs separate.
5. Only after the default run passes, repeat with `-NativeSpatial`; expect `spatial_registered=1` and `spatial_found=1`. `-NativeMovement` is a separate inactive-controller experiment, not an active solver.

## Follow-up gate

Do not enable full CActor registration until the server-side ID reservation, local singleton protection, script/save isolation, scheduling and teardown paths are validated against the pinned engine. Native physics and full campaign compatibility remain unverified. No automatic builds are enabled.
