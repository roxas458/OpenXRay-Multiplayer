# Local companion input contract

One ready guest may send **intent for its own separately enrolled companion**
in an explicit same-computer test. This is neither a guest spawning system nor
a stock multiplayer entry point. The registered-actor lease path described in sections 1–4 remains a laboratory; no native registered actor is moved or used by it.

1. A Shared Campaign host on exact IPv4 loopback opts in with an issuer nonce
   unique to that listener. The guest completes the ordinary gameplay handshake,
   opens its current world gate, then requests this extension on that connection.
   An OB drop-in/menu observer, Free Play participant, LAN listener, or another
   process's unbound token cannot acquire control.
2. The host chooses the durable member from its own trusted enrollment, not a
   wire nickname or player ID. Arming accepts a native companion lease, current
   actor evidence and that exact durable binding. The destination comes only
   from the lease's active ready ENet membership; both socket addresses must
   actually be 127.0.0.1. A different actor, member, or session is rejected.
3. OC-v1 carries only constrained local forward/side axes, absolute look angles,
   or a one-shot, targetless **use request**. Movement samples supersede older
   samples on a disposable channel. A separate reliable ordered use stream has
   its own monotonic sequence, rate cap and one pending pulse. It is not a
   license to interact with arbitrary entities, accept a quest or transfer
   inventory. No native packet, entity address, player ID, GUID or path is sent.
4. Permits rotate every 300 ms, bound to this live host session, unique lease
   serial and world generation. A previous permit can overlap briefly during
   normal transit. A queued packet can never extend a host grant past 650 ms
   after its **issuance**, even if first received much later. A held input
   expires within 220 ms without new samples. The native witness is rechecked
   when receiving and immediately before exposing an intent to the owner.
5. Native death/retirement, disconnect, destructive save/rollback and travel
   revoke input. An old body or numeric stock ID is never adopted on reconnect;
   the host must enroll a new native incarnation. Explicit retirement cannot
   be undone with the same lease. This is trusted loopback session binding,
   not Internet identity authentication or a solution for public servers.

`companion_input_state` checks two distinct leases, old input, rate, use,
short grants, expiry and the bounded field codec. `companion_input_three_process`
runs one real ENet host and two guest **processes** over localhost. Its fixture
drops a real move datagram and duplicates a real use datagram for each guest.
It checks independent movement, single consumption, foreign evidence denial,
native-death signal, disconnect, replacement, rollback and exclusion of the
observation-only preflight. The same three-process case also runs at 180 ms nominal round-trip time in `companion_input_wan180`. The actors are controlled local fixtures using the
same inspection code, not retail game actors.

## Private host-resident movement extension (0.15)

This path deliberately does **not** substitute a detached presentation body for
registered `companion::Evidence`. The game-owner `resident::Book` provides a
weak lease for one existing private host body: exact ready loopback socket,
body's own lifetime, native host session and world generation. Neither a peer
ID nor a client-supplied pose can create or authorize this lease. The native
owner must independently verify the actual host, level, story actor and body
before stepping it; slot retirement invalidates the mark before destruction.

The host opts in with `OXRMP_HOST_RESIDENTS=1` and
`OXRMP_HOST_RESIDENT_WALK=1`, and the ordinary same-PC Shared Campaign guest
with `OXRMP_RESIDENT_CONTROL=1`. All remain off by default. Early guest hello
records only a bounded opt-in bit for its actual ready link, even when the
host has not created a body yet. No permit can be issued until a trusted host
has enabled control and bound the corresponding live body's lease. The guest
bridge samples only four-direction stock locomotion and bounded look angles;
the legacy local actor remains separate and is not installed from host state.
The host's native body owner uses fresh local collision observations to decide
actual movement. A detached resident never accepts the use pulse, quest,
item ownership, stock packet, guest position or damage.

Optional OC-v1 feedback (operation 6, 48 bytes, disposable channel) contains
only the host's measured body position in centimeters, yaw, and normalized
positive health, scoped to the current permit and recipient. It is not a
broadcast, a gameplay admission receipt, a guest camera correction or a
substitute for a native actor. Foreign, expired, reordered, and retired
feedback is ignored; the view expires after 220 ms without a fresh frame.
A withdrawn body cannot be rearmed while its previous mark survives, and a
new connection must obtain a distinct host body lease. The registered lease
path does not change and cannot share that connection's resident control.

`resident_control_state`, `resident_control_local`, `resident_control_wan180`
and `resident_control_wan200` check real ENet delivery with independent test
bodies, early request, loss/duplication, stale input, private feedback, body
replacement, reconnect and world fence. They are transport fixtures, not a
retail gameplay or full shared-world claim. Native geometry and actor-side
movement are separately validated by the host-body integration.
