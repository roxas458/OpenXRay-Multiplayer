# Co-op party markers and handoff preview

On the HUD minimap and the current level in the PDA, a colored diamond plus
`P<number>` identifies each live remote peer. It matches the ID used in shared
dialogue. The diamond is fixed-size and the coordinates use the actual map
projection, including heading, aspect ratio and zoom. Map clipping rejects
offscreen labels/points; no persistent PDA location or ALife object is created.
IDs/colors are stable for the current connection, not permanent player names.
The map shows teammates on this level in X/Z, not a different server/level or
an inferred floor. A disconnected peer vanishes on the next active frame.
Even if the UI keeps rendering without new data, poses over 2 s old disappear.

**Retail inventory transfer is NOT enabled.** No ownership packet, spawn,
delete or fake success notification is sent. The opt-in context diagnostic
is off by default. Launch both game copies normally, optionally setting
`$env:OXRMP_TRANSFER_PREVIEW="1"` in the shell that starts each copy. In
inventory mode only, right-click one unstacked bandage, medkit or antirad in
your backpack. A fresh, same-level teammate within 3 m in **3D** gets a grey,
disabled “Give to player P… (unavailable)” row (localized for Russian).
There is one row per nearby candidate. No row for remote/distant/stale peers,
quest/story objects, a script binder/spawn INI, helper/special/unknown items,
equipment, incomplete or unexpected metadata. Modified game catalogs can
therefore legitimately show no rows. The preview checks locally observable
restrictions only and does not prove that no external quest script refers to
a seemingly ordinary item.

The standalone host consent contract models exclusive reservations for an
exact item token, revision, owner, IEEE condition and use/quantity state.
It rejects changes, foreign acknowledgments, replays, unverified provenance,
expired consent (5 s), transfers across levels or distances, and releases on
disconnect. This is a gate, **not an inventory backend or a wire message**.
A real handoff requires authoritative records for both inventories, persistent
transaction IDs and a receiver receipt stored atomically with the save's
materialized item. The current item observer is host-only, uses coarse
condition and cannot prove that a guest's crash happened before or after an
item was created. Removing first could lose an item; creating first could
duplicate it. Do not copy vanilla local IDs or mutate inventory from the
synthetic test ledger.

Windows acceptance: launch host and guest on Zaton, move/rotate while watching
both HUD maps; compare positions on PDA; move off the map, then return. Drop a
peer, leave the level, rejoin and ensure one marker, not a duplicate. Repeat
with a third participant and a widescreen HUD. Preview with an eligible item
inside/outside 3 m, a quest item, and a scripted PDA: no action must change
either backpack. Save both copies before the playtest.
