# Verified native NPC identity preflight (local prototype)

Two separate single-player simulators do not share an identity namespace. A stalker at the same coordinates, wearing the same outfit or having the same nickname is **not** evidence that it is the host's stalker. A u16 network/server ID can also be reused after a stock object switches offline.

In a local campaign export the adapter watches the actual stock recursive registry writer, counts *every* serialized object (including unbound actor, story objects and children), and records the save ordinal, server ID, spawn template, class, full section and kind for supported parentless non-story stalkers/mutants. The trace is bounded (65535 serialized entries; 4096 candidates); malformed, duplicate or incomplete visits cannot install an observation. Object fields are not changed.

The host installs records only after matching writer bytes/count, verified image size and receipt, both world GUIDs, persistent campaign GUID, epoch, level and capture generation. A guest copy or matching fingerprint alone grants nothing. An explicit observation must verify the quarantined local file, witness **every byte** from the actual stock loader, witness a complete native registry walk, then see the actor-registered completion point. Registry erase, disappearance from the scene, unregister/offline, ordinary load, registry destruction and session fences retire candidates or the entire lease. No pointers survive these boundaries. Current scene presence, object class, ID, section and a still-current scope are required at lookup.

**Not a gameplay admission mechanism.** The current menu does not begin a guest A-Life load. Native AI, position, damage, death, script and quest authority are unchanged. In a separate SP game the actors and monsters are stock **Local**; the stock stalker/monster import routines require **Remote**. Calling import or setting a local position every frame is not authority transfer.

Tests:
* CTest `registry_origin_identity` and `registry_origin_lifecycle` cover descriptor/ordinal uniqueness, generation, removal, actual quarantine → exact reader input → registered completion, count mismatch and early/partial/stale rejection. Their per-object descriptors are fixtures.
* Patched pinned Linux engine target `oxrmp_check_registry_origin` runs the original CALifeObjectRegistry erase/reuse, native empty save/load and destructor with two seeded descriptor fixtures. This is a true engine registry lifecycle test, not a retail NPC load or a two-process playthrough.
