# 0.5.4 host world synchronization

Wire v8 retains the 73-byte pose format, adds 29-byte interaction requests and 26-byte host world snapshots. The catalog is bounded to 32 entries per endpoint. IDs and positions are supplied by the host adapter, not received from clients. Requests use a per-sender sequence, object ID, expected revision and open/close operation. Host checks session membership, ready state, recent reported pose (2 s), nonzero reported health, distance (3 m), revision and lock state. Reported position/health are not authoritative or anti-cheat guarantees. The host limits requests to one per 100 ms and ignores repeated or older sequences. It broadcasts changed snapshots; for stale, locked and unchanged requests it returns the current snapshot to the sender. This is a state mirror, not a transaction result/acknowledgment protocol; invalid requests may be silently ignored.

Clients accept only host snapshots and keep newer revisions of each object. On ready, the host sends the catalog's latest snapshots. Endpoint teardown clears the catalog and mirror. The bridge exposes register_world_object, world_object and request_world, plus diagnostic logging. There is deliberately no auto-catalog of retail doors or containers, no object ID mapping, no call into CPhysicObject or CInventoryBox, and no inventory ownership mutation. Catalog entries are synthetic in regression tests. A later real engine adapter must explicitly whitelist safe objects, map stable identities between independent campaigns, validate permissions and bind the actual state application path. No stock gameplay interaction is implied.

Native controller: still inactive, no CreateCharacter, physics shell or response. Check loaded level bounds before allocation and cache stance dimensions. Connection epoch changes clear remote actor/contact registries and local model caches. Validate old and new session IDs separately.

## RayLink architecture review
Pinned reference d93cb50cddead4ecfb1858665d47d0975586f3c3:
- [README](https://github.com/stormie-labs/RayLink-Engine/blob/d93cb50cddead4ecfb1858665d47d0975586f3c3/README.md): separates network core and game adapter.
- [Session](https://github.com/stormie-labs/RayLink-Engine/blob/d93cb50cddead4ecfb1858665d47d0975586f3c3/src/xrCoop/coop_session.h): typed handlers and game-thread dispatch.
- [Objects](https://github.com/stormie-labs/RayLink-Engine/blob/d93cb50cddead4ecfb1858665d47d0975586f3c3/src/xrGame/coop/coop_objects.h): host-owned world and request-based object interaction.
- [Containers](https://github.com/stormie-labs/RayLink-Engine/blob/d93cb50cddead4ecfb1858665d47d0975586f3c3/src/xrGame/coop/coop_trade.h): host validates state changes; repeated transactions must not duplicate changes.

OXRMP retains its own small ENet protocol and independent C++ implementation. RayLink targets Anomaly and is not integrated or linked; no code was copied. Full licensing and compatibility review remains pending.

Manual validation: codec truncation and invalid values, mirror revision order, proximity and dead-player rejection, duplicate request, host/client relay, late join snapshot, reconnect and controller cleanup. Run core and native workflows manually. No compilation or tests were run for 0.5.4; rendering fix remains unverified in-game.
