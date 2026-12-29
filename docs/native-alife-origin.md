# Verified native NPC identity preflight (local prototype)

Two separate single-player simulators do not share an identity namespace. A stalker at the same coordinates, wearing the same outfit or having the same nickname is **not** evidence that it is the host's stalker. A u16 network/server ID can also be reused after a stock object switches offline.

In a local campaign export the adapter watches the actual stock recursive registry writer, counts *every* serialized object (including unbound actor, story objects and children), and records the save ordinal, server ID, spawn template, class, full section and kind for supported parentless non-story stalkers/mutants. The trace is bounded (65535 serialized entries; 4096 candidates); malformed, duplicate or incomplete visits cannot install an observation. Object fields are not changed.

The host installs records only after matching writer bytes/count, verified image size and receipt, both world GUIDs, persistent campaign GUID, epoch, level and capture generation. A guest copy or matching fingerprint alone grants nothing. An explicit observation must verify the quarantined local file, witness **every byte** from the actual stock loader, witness a complete native registry walk, then see the actor-registered completion point. Registry erase, disappearance from the scene, unregister/offline, ordinary load, registry destruction and session fences retire candidates or the entire lease. No pointers survive these boundaries. Current scene presence, object class, ID, section and a still-current scope are required at lookup.

**Not a gameplay admission mechanism.** The current menu does not begin a guest A-Life load. Native AI, position, damage, death, script and quest authority are unchanged. In a separate SP game the actors and monsters are stock **Local**; the stock stalker/monster import routines require **Remote**. Calling import or setting a local position every frame is not authority transfer.

Tests:
* CTest `registry_origin_identity` and `registry_origin_lifecycle` cover descriptor/ordinal uniqueness, generation, removal, actual quarantine → exact reader input → registered completion, count mismatch and early/partial/stale rejection. Their per-object descriptors are fixtures.
* Patched pinned Linux engine target `oxrmp_check_registry_origin` constructs three real server-side CSE_ALifeMonsterBase objects from minimal C++ fixture configuration, serializes them with the original CALifeObjectRegistry writer, and checks that two ordinary same-section mutants get distinct ordinals and the named story object is excluded. It executes stock erase/reuse, empty native save/load and destruction. The game-mode query and debug editor property lists are the only engine initialization stand-ins; the test does not run retail scripts, AI, a second game, or a full save.

## Why an unmodified SP server cannot simply accept the guest

Pinned OpenXRay source (e973013): `xrServer_Connect.cpp::AttachNewClient` sets `SV_Client` to **each** joined client and sets its local flag in direct-connect mode; `xrServer.cpp::SendTo_LL` delivers **all** recipients through the local `Level().OnMessage` while that mode is set. Changing an address does not create a second game client. `xrServer_CL_connect.cpp::SendConnectionData` visits the shared live entity registry; its parent-first `Perform_connect_spawn` assigns an unowned entity to the joining client, may transfer player association, and may clear stock client data. This is not a read-only world snapshot.

The same opt-in native target executes the real connect-spawn routine and real Spawn_Write/Spawn_Read. A sink captures addressed packets in memory (no sockets). For an already host-owned player-flagged **spectator fixture** it confirms only remote wire flags, preserved canonical owner and a suppressed duplicate. For an otherwise unowned **real server mutant**, sending the stock join baseline instead transfers ownership to the virtual guest, emits LOCAL=true, and clears previously populated client data. This test demonstrates the regression an implementation needs to prevent; it deliberately does not enable that stock path.

A prospective native guest needs a single host-owned simulation, separate recipient routing, immutable host-owned spawn descriptions, and a distinct guest-controllable avatar. Present the canonical campaign actor as remote. Never persist ASPLAYER on a second direct-controlled A-Life object: `CALifeGraphRegistry::update` uses that flag to set its single `m_actor`. Only the intended guest's own native player spawn may have LOCAL+ASPLAYER on that recipient's wire copy (`Level_network_spawn.cpp` uses both to choose control). Before enabling gameplay, a real host/guest test must prove canonical actor, NPC ownership, player storage, reconnect, removal and script routing stay separate. Do not pass client-authored stock CSE packets, reassign local A-Life NPCs or remove assertions to manufacture that proof.

## Same-location stock A-Life availability around the full party

In the managed native host campaign, the original A-Life online/offline
distance test also considers the current solved native position of each of the
three possible admitted guests. Besides ordinary creatures and original
squads, the stock switch path now supports 44 witnessed retail factory pairs
and 63 direct native classes of parentless supplies, artefacts, detectors,
outfits, helmets, handheld lights, PDAs, physical props, inventory boxes
and ordinary loose equipment. The additional 27 retail pairs and 30 native
classes cover original portable weapon/optic/add-on objects, ammunition boxes,
and unarmed inventory grenades. Every class uses its exact original native
server subtype, including the distinct magazine, underbarrel, shotgun and
automatic shotgun rows. The new equipment branch requires the raw original
`flCanSave` flag and an exact inventory base, no parent, no children and no
phantom association. This excludes thrown fake missiles (whose stock
`spawn_fake_missile` clears that flag), rockets, stationary weapons and
unregistered aliases; no projectile or explosion behavior is changed.
The party's positions and retail factory proof bits are immutable, short-lived
owner-thread data; the A-Life worker never accesses the Lua factory. A box must
have a consistent bounded original child roster before the additional distance
criterion can apply. The actual host's canonical A-Life registry, level, graph
and story registry must agree; expired or unrelated observations grant nothing.

During late join/rejoin, one pending or temporarily unacknowledged additional
member no longer withdraws a different member's independently confirmed native
body from stock streaming. A separate, same-load/same-level, owner-published
positive availability image uses each actually active authenticated role's
current solved body and exact owner-frame position. Only A-Life distance tests
and the native NPC scheduling scale can consult it. The complete cohort image
is still required for script geometry, actual AI attack/contact, artifact
reveal, quest and zone/condition paths; a partial image is never accepted as
a complete nearest-body or negative fact. Both images expire within 250ms
and are separately revoked on lifecycle loss; no queued input coordinate,
previous-world body or pending guest is admitted.

Only the original distance criterion is extended. Original stock virtual
`can_switch_online`/`can_switch_offline` decisions (including the original
secret-item gates), spawn/unspawn, physical objects, item attachment, and box
child lifecycle remain authoritative; already-always-online restrictors are
not changed. No new item is spawned by the adapter or duplicated in a guest
world. This lets relevant native host objects remain available to existing
validated observation/interaction providers when guests roam beyond the host's
vicinity; it does not itself implement arbitrary quest pickup, door control,
container transfer, complete equipment pickup/replica support, or detector reveal. Ordinary solo switching is unchanged.
The source audit checks the exact pinned stock calls, native CSE/factory
registrations and, optionally, the owner-supplied original Lua factory and
secret-item gate source. Windows gameplay/remote rendering for these cases is
not yet validated.
