# Remote actor lifecycle and collision queries

Protocol v6 has 71-byte pose snapshots with three 64-bit section fingerprints: outfit, helmet and backpack (zero = empty/unrepresentable). These are observational IDs, not ownership or authoritative inventory transactions. Only the local actor inventory is read. Unknown equipment never creates an item or changes the campaign; mesh appearance continues to use the local model catalog.

A session-owned RemoteActor stores its participant identity, bounds, slots and replaceable visual. It is not a registered IGameObject/CActor. It owns no campaign object ID, script binder, inventory, physics shell or ALife entity. A missing/stale participant removes its wrapper and visual; level teardown clears the registry.

The independent upright cylinder uses standing/crouching heights and checks overlap with local actor bounds. At a bounded cadence the adapter calls CObjectSpace::RayPick against static geometry for a ground-distance diagnostic. These queries are not a collision body and do not resolve penetration, alter either player's position, affect AI, or generate game events. They prepare contact geometry and diagnostics for a future physics adapter.

## Native integration audit
Pinned GameObject.cpp net_Spawn registers with Objects.net_Register, spatial and scheduler, and invokes scriptBinder.net_Spawn; net_Destroy expects getDestroy and tears these down. Actor_Network.cpp also initializes news, camera and inventory. PHMovementControl requires IGameObject parent and a CPhysicsShellHolder reference for character creation/positioning. A renderable SpatialBase is insufficient; adding STYPE_COLLIDEABLE to it would be unsafe. A later native object implementation needs a dedicated factory/spawn route, non-campaign identity, explicitly tested ownership and orderly unregister/destruction. Do not reuse the campaign actor spawn route.

Interaction design: future requests need a server-issued world object identity, level scope, bounded action type, sequence and host validation against object state. Do not send raw engine pointers or dispatch arbitrary scripts. No interaction messages are implemented.

Manual validation: run bounds, codec, replica and loopback tests, then native builds. Verify slot changes, empty slots, fallback meshes, actor cleanup and ground/overlap logs in both clients; verify save/load unaffected. No tests or builds have run for this revision.
