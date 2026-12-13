# Architecture and first milestone

Use a transport-independent shared core, with separate adapters for X-Ray 1.0, 1.5, 1.6 and mod-specific forks. Do not merge incompatible engine trees. Begin with OpenXRay 1.6 and Call of Pripyat 1.6.02. Shadow of Chernobyl requires a separate adapter. Clear Sky and mods require their own compatibility validation.

A server-owned session validates protocol version, game/adapter identity and an exact mod manifest identifier before admitting a participant. The current C++ core implements only this in memory. Manifest values are placeholders until deterministic file hashing is implemented; they are not security credentials. Future transport should provide bounded message decoding and authenticated connections. Select one transport after comparing ENet and GameNetworkingSockets. Do not expose a server on the internet until security review.

Milestone gates:
1. Build the unmodified OpenXRay engine for the first target game.
2. Locate actual lifecycle hooks and implement adapter calls into the shared core.
3. Establish local two-client transport with version/manifest handshake.
4. Replicate player presence and movement in one map; validate disconnect/rejoin.
5. Introduce authoritative world entity IDs, NPC simulation, persistent world state and quest events with real game testing.
6. Port tested behavior to other games, then individual mod profiles.

Only the in-memory session foundation is implemented. No engine hook, networking, A-Life, quest or launcher feature is asserted as functional.
