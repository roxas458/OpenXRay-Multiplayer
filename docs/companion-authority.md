# Host-owned companion contract (not a playable feature)

The sole story actor remains the host's. The optional **library contract** associates a separate transient server entity with a durable guest identity in one real, ready ENet session. It does not instantiate/register a live companion, admit a guest, translate input, clear a backpack or enable pickup. Production has **no** companion factory entry, installed entity section, packet verb or gameplay call site.

## Authority on the game owner thread

- The stock CSE subtype cannot save, spawn default supplies, become an ALife-controlled object or act as the local/story player by default. Clearing only the ordinary actor's save flag is insufficient: stock CSE_ALifeCreatureActor::can_save() always returns true. The native audit checks the subtype and actual flags, including absence of a simulator, story/spawn IDs, phantom/respawn, parent and children. Inspecting a vanilla actor or proxy cannot generate an acceptable witness.
- Recheck the *current* xrServer/CSE row, host's local stock client and its existing owner, ALife object registry, graph's canonical actor, current controlled CActor and frontend object identity before enrollment or lookup. The server client continues owning the entity; the guest has no stock ownership of the story actor. The extra guest mapping is host-local. No received numeric entity ID, nickname, address, roster position or flag can supply a durable identity.
- Configuration requires a locally trusted campaign GUID and story player's GUID. Enrollment requires a locally enrolled personal Binding for that manifest/campaign and a distinct actual ready ENet peer. There is intentionally no remote enrollment or menu button. The witness stores the native authority at CSE construction: exact host Endpoint, session serial, and world epoch. Attempts to adopt an older, never-enrolled CSE after rollback or from a different endpoint also fail.
- Each CSE has a non-wire, non-reusable lifetime. Quarantine drops authorization on rollback/link loss; a stale handle cannot become valid by reusing the numeric object ID or peer slot. Surviving CSEs from an old host listener prevent enrolling replacement actors until destroyed. An observed death of the native story or companion actor permanently invalidates that companion incarnation, even if health is later restored. Neither leases nor observations keep entities alive. The mapping holds at most seven guests. Normal passive saves do not rotate it.
- A future host-side quest handler must call the four-argument `companion_matches(lease, actualPeer, freshEvidence, expectedMember)` (or its `native::companion_member_matches` wrapper) against the exact manifest + campaign GUID + guest GUID. This only proves the link/actor identity now. Never use a lease as a native proof of quest eligibility, current inventory, achieved objective, reward, or readiness.
- The item-domain predicate is deny-only **for future hooks**: any stock item/parent interaction involving a companion is disallowed. Its other return means “not my domain,” not permission. It is not a live replacement for the engine ownership path. Stock OnTouch can return true without updating the ALife graph; attached Process_spawn adds children independently. Stock OnDetach can even bring an unregistered child into ALife, while destroy recursively detaches children. All these paths need a coordinated lifecycle/teardown before enabling a factory. Do not blanket-deny teardown of an already-parented child.

## Reproduce

With OXRMP_ENET=ON, run `ctest -R companion_host_domain_enet --output-on-failure`. Actual ENet sockets host two guests; the native registry is a stock-shaped controlled fixture. Checks duplicate peer/member/entity, wrong live endpoint, true native owner, stale cached observation, disconnect, numeric ID recycling, conflicting previous CSEs, passive saves, rollback, and close/reopen.

After building Linux xrGame with CMAKE_EXPORT_COMPILE_COMMANDS=ON, run:

```sh
python3 tests/run_native_companion.py --engine engines/openxray16 \
    --build-dir /path/to/engine-build --library-dir engines/openxray16/bin/x86_64/Debug
```

This separate test links the actual pinned OpenXRay library. A synthetic in-memory INI and C++ **test-only** catalog entry exercise F_entity_Create/init and allocate a detached CSE; an ordinary stock factory cannot resolve the test class. Stock CALifeGraphRegistry::update leaves the story actor intact, CALifeObjectRegistry::save omits the transient entity even in a fixture object map, and CSE_Abstract::Spawn_Write produces distinct local/remote flags with NO ASPLAYER. No world is running; nothing is spawned into a level. No retail scripts/assets, client controls, Windows playtest or inventory handoff are implied.

Next gate: design a trusted per-member host enrollment and native ownership/event path, validate explicit disconnect/travel despawn plus independent state/persistence, and test a second frontend without instantiating a second SP campaign or changing its story actor. Only then consider live actor creation.


## Cold server registry laboratory (Linux only)

`ctest -R companion_factory_exact_loopback` verifies that a lab capability is available only on the real listening host, bound to the exact 127.0.0.1 listener/peer, individual, ready session and world generation. The first trusted local enrollment is one-to-one for the lifetime of the actual connection; a different guest or a second local name cannot reuse it. It is not a playable actor lease.

```sh
python3 tests/run_native_companion.py --factory --network-build /path/to/oxrmp-enet-build \
    --engine engines/openxray16 --build-dir /path/to/engine-build \
    --library-dir engines/openxray16/bin/x86_64/Debug
```

This separate executable stages **temporary pinned source copies**: a single server-only catalog entry in stock `CObjectFactory::register_classes`, plus a test-only friend for the private entity map. It calls real `F_entity_Create`/CSE `init`, registers the typed object in a private `xrServer`, checks lookup and stock ID allocation/release, and calls `F_entity_Destroy` on retirement. The one in-memory story actor stays the stock server client's owner and canonical graph actor. Two real OXRMP ENet guest sessions drive inclusion, duplicate rejection, passive save, rollback, disconnect/reconnect and stale-handle checks. There is deliberately **no** preexisting world here: no Level, AI space, persistent game frontend, script engine, client actor, retail data, packet-based spawn, or item ownership event. The compressor's single-player game-mode query is substituted in this executable only because the normal implementation dereferences the absent frontend. No other stock compressor behavior is replaced. No production class, config or spawn path is installed.
