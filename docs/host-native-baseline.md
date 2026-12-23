# Host save baseline (native preparation only)

A normal verified save in **Shared Campaign host** mode now also captures a typed description of that exact local CoP save. It works before the first guest arrives. It does not activate a new join mode.

* The pinned OpenXRay serializer writes the ALife version, clock, spawn registry, recursive object spawn/update packets (including the host actor and their inventory), and registry into a single stream before compressing it. Only this local serializer callback is observed. Stock mod hooks/sidecars are not assumed to be transferable.
* The bounded observer checks chunk lengths and the pinned version, extracts the actual serialized spawn GUID, game time and object count, and skips packet bodies. It checks the GUID against the loaded spawn + game-graph headers and confirms the live native ALife actor's graph level agrees with the current game and host session. This identifies **a save**, not an entire campaign lineage.
* Only a successful stock post-close byte comparison exposes the capture. A future host-side coordinator may explicitly request the metadata through `party_rollback::host_baseline()`; this stages the already-captured bytes **locally**, once, in a generated immutable `oxrmp_cp_15_…_1.scop` slot and returns no path or payload. Repeated preparation compares all local bytes; a collision, altered slot, insufficient disk space or changed world fails closed. Do not poll this disk operation per frame.
* Existing saves and Free Play stay untouched. There is one shared in-memory image of the most recent validated host save, not a second copy, and no new disk write unless preparation is requested. A native load, rollback countdown, approved route, newer verified save or native session reset invalidates the old candidate.
* No file is sent to or loaded by guests. This is not a stripped guest baseline or a replay of actor/quest scripts. A playable host-world join still requires projecting world state and applying a distinct guest actor, plus a native acknowledgment on the target level.

## Stage 2: explicit localhost package rehearsal

Both installations must explicitly select the **same private local** campaign directory (`OXRMP_LOCAL_DROPIN=1`, literal `OXRMP_ADDRESS=127.0.0.1`, `OXRMP_LOCAL_DROPIN_DIR`). It must be absolute, outside each game's saves, and empty the first time, or already owned by this feature. UNC, remote drives, symlinks/reparse points, traversal, and unsupported filesystems are rejected. Only the opted-in host initializes it. Use private folders accessible to your OS account only; checksums detect accidental corruption and do not authenticate a hostile account/mod with write access to this folder.

On the first verified save attempt, the host claims a random persistent campaign ID and writes a small optional lineage chunk into the native save. Further saves must descend from this marked campaign: loading an unmarked, foreign or damaged save never silently reuses the folder. If the first write is interrupted before any marked save exists, select a new empty directory; nobody overwrites the original claim. An unrelated campaign requires its own separate folder. Free Play and solo never export packages.

Only after stock disk verification does the host publish the exact local bytes, checked manifest, and one fixed discovery hint; these are not a network transfer. The hint is **not** an active host. The menu must get the live loopback offer, compare session, campaign, map, both GUIDs, epoch, generation, receipt and size, then reread the exact committed package. A fresh save (even one that fails), actual load, rollback, route or teardown fences earlier offers. Native host packages are bounded to 24 immutable snapshots / 512 MiB per folder and 32 MiB remaining free; old files are not automatically deleted. Keep a backup of your normal save and periodically archive old package files when the session is closed.

Guest staging, when explicitly requested, compares every written byte against a pinned image and uses **only** a private non-stock `.pending` file in a quarantine subdirectory. A staged snapshot is not in the stock Load list, not a loaded actor, and not a grant of host inventory or quest script authority. Real guest dispatch stays blocked pending proven personal-state isolation. This is a same-PC interoperability test; it is not internet drop-in or a completed retail campaign.

### What was in the actual host save?

In the opt-in same-PC host, the native save writer can issue a **local read-only
witness**. It records the active actor, ready session members, the entire ordered
roster of objects actually written by ALife (including offline objects and
inventory children), elapsed game time and the complete stock task registry's
exact byte count, owner and task counts, digest and scope-local revision.
Object IDs/parents/spawn IDs come from stock v128 spawn packets in the final
uncompressed object chunk, not a later observation of the scene. The full
stock object packet block is fingerprinted as well. The task registry marks
its own start/end in that same CMemoryWriter; identical task bytes keep their
revision at subsequent saves in the same scope. Numeric IDs are only local
to that immutable image; none is permission to address a guest object.

The native writer runs after the stock before-save Lua callback and freezes
the observation before compression/after-save scripts. It checks actor,
members, level, host epoch and both loaded world GUIDs again when binding to
the post-close receipt/generation and only exposes a proof for the matching
published package. A nested/wrong writer, unsupported layout, absent actor,
changed membership/world or partial journal gives **no proof**; the ordinary
game save is unaffected. The party list is a game-thread observation, not a
claim that remote players' unsaved backpacks are part of the stock file.
External Lua sidecars, weather render state, local quest HUD text, current
live agent AI and guest personal inventory are **not** certified. Network
offers based on later observations remain live-after-save and cannot admit
a guest. A digest here checks consistency, not identity or authenticity.
