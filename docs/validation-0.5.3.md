# 0.5.3 manual validation

Protocol v7 pose packets are 73 bytes. Health is the local actor's GetfHealth() clamped to 0..1 and quantized to 0..1000. Remote snapshots are observational, not host-authoritative health, and never write to the local player. Both peers must update together.

The optional NativeMovement path implies NativeObjects. The private query owner now derives from CPhysicsShellHolder. A CPHMovementControl is allocated with the engine AI character allocator (not the single-player actor allocator), and receives a stance box and position. It never calls CreateCharacter, SetPhysicsRefObject or binds contact callbacks. The controller is destroyed before its owner. No dynamic body, physics shell or force response is created; the existing query-only form and overlap events remain. Verify allocation/destruction against actual game logs before advancing to solver integration.

WorldState is a standalone host-side candidate registry of door/container IDs, open/locked state and revisions. It checks stale revisions, duplicate transitions, unknown IDs, locked objects and invalid actions. It is not connected to the transport or real world objects. The host still needs a level identity catalog and permission/proximity checks before dispatch; no container contents or inventory mutations are implemented.

Ambiguous local outfit model associations are disabled, exact local appearance still has priority. No new mesh attachments.

Manual test order: core codec, replica, world state and relay; native compile; normal visual runtime; NativeObjects query; optional NativeMovement allocation/cleanup; confirm no campaign side effects. No builds or tests executed.
