# v14 movement transport

Use matching v14 builds. Three ENet channels are negotiated: 0 is reliable,
ordered control (membership, actions, actor metadata/lifecycle, quests,
dialogue, save/travel and item-consent messages); 1 carries sequenced player
poses; 2 carries sequenced NPC/mutant motion. A missing movement packet does
not hold up control-channel ordering. The transport is still intended for a
private LAN; it provides no account login or Internet security boundary.

Player capture timestamps are monotonic milliseconds relative to the sender's
clock, not synchronized world or UTC time. Each peer stream keeps at most 16
points. Rendering samples the source timeline 100 ms behind live time, rather
than restarting a lerp each time a packet arrives. Look and body heading take
the shortest arc; exact opposite headings have a deterministic direction,
including when crossing ±180°. Teleports (>25 m), long stalls, load/reconnect
and invalid clock discontinuities never interpolate through a level. When the
buffer runs dry, hold the last sample rather than guessing through geometry.
After 350 ms a stale player's walking animation stops; after two seconds the
player is hidden. Native movement can be sampled at 20 Hz. These are local
presentation rules: they do not authorize a remote position as game truth.

The host owns NPC incarnation, section, story ID, observed relation, health,
lifecycle and optionally its bounded real UTF-8 name; only reliable baseline
packets carry this metadata. Motion records are 34 bytes per actor plus a
13-byte batch header; each requires an existing living incarnation and a
compatible reliable metadata revision. Movement alone never spawns or revives
an NPC. A 150 ms presentation buffer smooths current-level NPC poses, including
yaw. Host AI, interaction checks and dialogue validate raw observations, not
smoothed render positions. Active stationary NPC observations send a bounded
heartbeat; old or disconnected actors cannot survive indefinitely in the
presentation list. Dirty queues coalesce by actor and reliably repair a final
position even when the last motion datagram was lost. Late join gets current
authoritative baselines, never a replay of a historical movement sequence.
A receiver that has not yet seen the reliable join/baseline drops early
movement and recovers on a subsequent sample. v11/v12/v13 are explicitly
refused during the handshake instead of decoding mismatched state.

Manual checks: `motion_pacing_tests` compares the old per-arrival rule and v14
on the same deterministic capture/arrival trace. It measures **RMS displayed
speed error**, not game FPS or WAN capacity. `motion_process` and
`motion_full_party` run independent localhost processes with intentional
datagram loss, delay and reordering; they assert remote visibility, reliable
quest/action, NPC motion/name, and convergence after dropping a recipient's
final NPC motion stream. Retail animation alignment, actual save/travel and
real quests still need repeatable tests with matching licensed installations.

### Late entry and final-position repair

A late join can receive a cached pose immediately before a live pose with a
much later capture time. If that difference would put the received pose more
than the maximum 165 ms playout buffer into the local future, the receiver
reanchors the existing sample timeline instead of slowly replaying the
backlog. This does not predict unobserved positions or accept out-of-order
sequence numbers.

A newer reliable NPC row supersedes an older motion path after a single
150 ms interpolation window without fresh motion. The renderer then uses the
row's position **and yaw**; when motion resumes it does not interpolate back
through the replaced path. A reliable row alone cannot fabricate motion
freshness or prevent the existing two-second expiry. This corrects the
presentation/marker of an observed NPC, not the independent AI on a guest.

In the v18 sender each recipient retains one pending repair per NPC incarnation.
When motion changes stop for 200 ms, the host queues that NPC's latest row for
reliable delivery without waiting for the next one-second periodic repair.
Other moving NPCs and unchanged heartbeat observations do not postpone it.
Continuous movement still gets periodic repairs; existing reliable send budgets
and backpressure can delay delivery. The receiver's visibility expiry is unchanged.

The four- and eight-process network fixtures verify the rendered position
and yaw of 24 NPCs with a finite blackout of lossy motion to one guest. The
host continues observing the now-stationary actors. Motion resumes only after
the guest has exact reliable state and has either rendered that correction or
hidden the expired tracks. Final success still requires the exact presentation.

`agent_motion_repair_liveness` separates two cases over real localhost ENet:
an early reliable-only correction updates the last pose but cannot extend
visibility; a reliable correction delivered after expiry changes only the
cache. The expired NPC must remain hidden for at least 300 ms, until a fresh
stationary host observation (same incarnation and revision) reaches the guest.
These tests do not imply that a retail guest's local AI has been replaced.

Each recipient's NPC movement and reliable dirty queues use the same fixed
256 incarnation slots as the campaign. Repeated capture preserves FIFO
position and allocates no heap memory on enqueue/pop. Retirement removes only
its exact token. Quest IDs do not share these slot semantics, and retain their
own queue. This changes neither wire format nor send cadence, repair priority,
freshness deadline, or maximum in-flight packet count. `bounded_agent_dirty_queue`
checks saturated enqueue/pop, wrap, duplicate updates and incarnation reuse.


### Reliable ordered backpressure

A sender's in-flight byte count is not the receiver's waiting-data count.
ENet acknowledges later reliable rows even while they wait for a missing
earlier row on that channel. Unbounded progression across this gap can fill
the receiver's existing 64 KiB cap and prevent the missing row from entering
at all. The ordinary NPC metadata and campaign journal senders therefore
bound their **outstanding reliable sequence span**, including already ACKed
later rows, to half that cap (conservatively accounting one MTU per command).
No protocol format or receive memory limit is changed. Critical world gates
and census refreshes precede bulk; when one is due but blocked by pressure,
bulk pauses while disposable motion continues. Cadence limits advance only
after successful bulk emission.

`journal_reorder_bound` withholds the first genuine reliable journal row
on a localhost test link, then releases it. Old transport filled the ordered
receiver waiting-data cap and never recovered; the new sender bounds the
later rows and both the complete 512-row journal and one checkpoint receipt
arrive. `campaign_saturated_wan200` exercises six initial guests plus a
late seventh guest, 256 moving NPCs, a 512-row advancing campaign journal,
checkpoint save receipts, and prepare/commit/recorded travel receipts under
actual ENet packet loss/reordering at nominal 200 ms RTT. These are transport
checks, not a retail save or location load, and do not claim throughput on
arbitrary Internet links or for arbitrary future message senders.
