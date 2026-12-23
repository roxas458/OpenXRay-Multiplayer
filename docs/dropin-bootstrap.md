# Experimental campaign admission (not the 0.14 gameplay handshake)

This is a portable coordinator and a typed, loopback-tested transport format.
The existing Free Play and Shared Campaign endpoints are unchanged. Sending an
OB packet to an old endpoint is **not** a supported way to join a game.

* One host session has a non-reused session nonce, one immutable baseline, and
  at most seven other peers. A bootstrap ticket belongs to a transport peer,
  not a persistent player identity. Restarting a host requires a fresh nonce.
* A baseline identifies both stock world GUIDs (through the exact campaign
  manifest), the host map, host connection epoch, verified checkpoint generation,
  byte count and receipt. Epochs from different processes are not comparable.
  The checked save stays local. A guest must verify its own native target
  context; comparing its own save bytes to the host's would be incorrect.
* The transfer carries a mandatory bounded sky/time row, at most 256 NPC/mutant
  observations and at most 128 quest status rows. Host rows come from one
  immutable capture, sorted by identity. No scripts, file paths, raw save
  payloads or personal inventories can be transmitted. Different data sets must
  get distinct baseline generations. Supersede/fence an old snapshot rather
  than mixing current updates into it.
* A compatible guest can learn the host's map from a different installed map.
  It is **not ready** until all rows pass their native observation validators
  and whole-content checksum, its current level and checkpoint context match,
  and its native installation callback succeeds. The host checks exact ticket,
  sender, version, contents and dispatch count before sending an idempotent
  confirmation. Checksums/receipts are consistency checks, not authentication
  or proof of a remote installation.
* Fence on local destructive load, rollback, travel and session replacement.
  Expire pending offers after 60 seconds of monotonic time and call leave on
  disconnect. On failed reliable enqueue, cancel the ticket and negotiate anew.
  Never feed a client-supplied ID into host admission as its transport identity.

The state machine and codec are not enabled in the game. A production adapter
still needs verified local staging of the host world (including saves, personal
state, complete journal, world and inventory state), live catch-up between the
immutable snapshot and the current simulation, durable campaign/player
enrollment, coordinated fencing and Windows gameplay validation. Existing
observations are not a complete native CoP campaign and do not load a guest.
