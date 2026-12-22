# Co-op interactions: two-copy acceptance checklist

Target: two matching Windows x64 builds of this revision, original CoP 1.6.02, same level and content, disposable installations and saves. No game assets are shipped. Do not mix 0.8/0.9 executables with protocol 13. Use the native [Cooperative → Host/Join menu](cooperative-menu.md), then enter the same level on both installations. The existing PowerShell launcher remains available. Do not enable older test-only movement/spatial switches for this check.

## Held equipment

Place the same installed weapon section in one player's inventory (the other player's inventory need not contain it). Have one player draw it, turn, walk, crouch, run, switch to another weapon and holster. Watch from the *other* screen; the world mesh should follow the animated grip, not the camera or the ground. Repeat in both roles. Dying, disconnecting and changing actor models must not leave the old item behind.

Only an active, visible native weapon/HUD item broadcasts its **section fingerprint**; the receiver never accepts a path or spawns an inventory object. It resolves its own INI, third-person visual, configured hand bones and item orientation/position. Unknown/ambiguous sections, missing meshes or unsupported rigs safely show no item. Individual attachments, reload/fire simulation, first-person HUD-only props, grenades and arbitrary nonweapon items are not synchronized here.

## Player movement

Start apart and approach head-on from both sides; keep moving against an idle peer, release, move away and try a glancing pass. Check crouching, a raised walkway, spawning overlapped, a peer leaving, death, a paused connection, level reload and rejoin. There should be no persistent invisible barrier or automatic knockback, and an overlapping pair should be able to separate. Verify other world geometry still stops the local actor.

The local actor's native movement controller truncates an already world-accepted displacement at the first peer contact; it removes only inward velocity. Fresh poses of visible, living players block for at most 450 ms after receipt; long discontinuities and foreign sessions/actors do not. This is **not** shared rigid-body physics or a host-authoritative position reconciler. Under latency or independent teleports there may be transient overlaps.

## Radar and PDA

Walk apart and turn the camera: each peer's marker and session number should follow the remote position on the native minimap and matching level map, not the local facing direction. Check zoom/pan, map edges, leaving/rejoining and opening another level's PDA map. No permanent quest/map spot or guest save entry should be created.

## Item transfers are not enabled

A nearby-recipient inventory preview is off by default. If explicitly enabled, it is informational and disabled: it does not remove, duplicate or spawn a real item. The eligibility and transaction tests exclude quest/story/script items, but a durable, authoritative hand-off across two independent saves is not implemented. See the [map and inventory boundary](coop-map-handoff.md).

## Shared quest conversations

See [initiation, host confirmation and feedback](native-shared-dialogue-0.10.md). Prefer an unaccepted task from a unique story NPC. Record host PDA before and after each choice; verify choices and actor IDs in the transient top-right feed. The successful action should run exactly once on the host. A guest's separate save, rewards and inventory must not be updated by replaying the host's script.

## Evidence boundary

The two-copy Windows **0.8** playtest confirmed a visible remote humanoid with no held weapon or collision. The 0.10 regressions cover real pinned OpenXRay matrix transforms and INI resolution, a native xrODE body, actual OXRMP bridge/ENet peers and native source integration. No proprietary model, quest data or two-copy 0.10 retail run was used. User-visible alignment, collision feel and native quest grants still need the checklist above.
