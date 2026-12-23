# Local companion input contract (no native movement yet)

One ready guest may send **intent for its own separately enrolled companion**
in an explicit same-computer test. This is neither a guest spawning system nor
a stock multiplayer entry point. Production menu, engine input, quest and NPC
systems do not call the extension; **no native actor is moved or used**.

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
