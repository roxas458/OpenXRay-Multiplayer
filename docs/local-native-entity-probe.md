# One host-owned stalker: observation, not guest simulation

The opt-in same-PC drop-in host may publish **one non-story stalker from its
last verified save**. Public/LAN listeners, regular Free Play and ordinary
Shared Campaign do not implement this extension. No client chooses a server
object to spawn, reward, destroy, mutate or navigate.

* Stock `xrServer::Process_update` supplies the exact local sender and live
  CSE only **after** its stock update was fully consumed. A host-written save
  lease and its spawn/graph GUIDs, campaign, epoch, level, receipt, generation
  and byte count must match. The object's native save ordinal, server ID,
  spawn ID, class and section must still match the tracked lifetime. The owner
  must be the accepted server client in SP. Invalid revisions, wrong graph
  levels, attachments, player/phantom flags and unbounded values are rejected.
* Only the detached typed record crosses threads. A stock registry erase,
  scene removal, new save/travel or two seconds without a native observation
  withdraws it. The same stock ID cannot revive that lifetime. An unrelated
  NPC is not automatically substituted to hide a failure. A fresh verified
  host save can introduce a new scoped lifetime.
* The OE-v1 channel carries at most 192 bytes per message on the existing
  reliable ordered loopback peer. Subscribe only after verifying the current
  OB-v2 offer and receiving the live challenge response. Server binds the
  request to that actual ENet peer; a ticket or number is not an Internet
  credential. Per viewer: one create, coalesced newer values and one
  terminal withdrawal, or a full revocation on world transition. Late join
  observes the current value, never a backlog of old positions. The normal
  preflight stays compatible when no entity subscription is requested.
* For experimental menu diagnostics, set `OXRMP_LOCAL_ENTITY_PROBE=1` on
  the preflight **guest**. If an observation arrives before the existing
  file check completes, stderr prints its section/stock ID/save ordinal.
  Absence is valid; the menu never holds a session open for this row.

A withdrawal means “the host can no longer vouch for this observation,” not
“kill a guest NPC.” This is current post-save telemetry, **not** a source for
world restore or Ready. No raw stock packet, save, host path, native object
pointer or factory callback travels on this channel. There is no guest CSE
registration, AI, player, remote input, combat or retail-playtest claim.

Tests: `entity_probe_enet` exercises two distinct real subscribers and a
legacy read-only guest. Native Linux target `oxrmp_check_native_entity_probe`
uses a real CSE, stock graph, production bridge, a loopback guest and stock registry erase; its single registry
membership and saved writer facts are fixtures, not a loaded retail level.
