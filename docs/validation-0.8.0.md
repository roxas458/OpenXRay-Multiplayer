# Native actor and physics foundation (0.8.0)

Pinned upstream: [OpenXRay e973013](https://github.com/OpenXRay/xray-16/commit/e973013044fd9afcfa4eb214a811988d14b71a0d).

## Architecture and limits

The local single-player sample uses the engine's g_actor. The remote presentation remains a separate render proxy. The optional native CPhysicsShellHolder is deliberately not a CActor: the upstream Actor_Network.cpp net_Spawn and net_Destroy paths manage global actor, scheduler, script binder, map markers, inventory and engine IDs. Creating an unverified second campaign actor would risk corrupting those assumptions.

The new private ISpatial_DB is initialized from loaded level bounds, owned by a shared session handle, and contains only query bodies with STYPE_SHAPE. The body unregisters before its database is released. Explicit q_sphere is a broad-phase query; CCF_Shape ray query is a separate narrow-phase diagnostic. The default does not register native bodies. NativeMovement remains an independent inactive-controller experiment. No dynamic solver response, ALife, campaign CObjectList registration, save serialization, or native remote CActor spawn is added.

## Manual validation order

1. Build on Windows x64 only when requested. Run core/loopback tests on both operating systems.
2. Launch both test copies on Zaton with no experimental switches. Confirm each peer receives coordinates and visible models with nonzero renderer submissions.
3. With disposable saves, repeat with -NativeSpatial on both sides. Expect native shape diagnostics with spatial_registered=1 and spatial_found=1 for valid remote samples.
4. Walk, crouch, change focus and disconnect. Confirm no duplicate tokens, no lingering query bodies, and no engine assertion on level reload.
5. Only after these steps, consider testing -NativeMovement separately. This does not activate the solver.

## Follow-up gate

Do not enable full CActor registration until the server-side ID reservation, local singleton protection, script/save isolation, scheduling and teardown paths are validated against the pinned engine. Native physics and full campaign compatibility remain unverified. No automatic builds are enabled.
