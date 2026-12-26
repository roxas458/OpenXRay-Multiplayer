# Same-PC Shared Campaign: live preflight, not a playable drop-in

**What works:** a separately opted-in host on `127.0.0.1` publishes a verified
local CoP save package. A guest menu can ask the live host for its current map,
campaign and checkpoint identity, independently verify the local package and
see a complete validated set of bounded host observations. Nothing is loaded
into the guest, and the guest is *not* shown as an admitted player.

The experiment needs `OXRMP_LOCAL_DROPIN=1`, Shared Campaign and a configured
private `OXRMP_LOCAL_DROPIN_DIR` on the same computer. Use the dedicated
launcher instructions for the host and guest copies. The experimental host
accepts only a separate OB-v2 preflight protocol on its configured port; it
cannot be joined by an old OX 'ready' packet. A preflight guest cannot
automatically join an ordinary host after starting a local game. Without
the opt-in, the ordinary Free Play and Shared Campaign handshakes are unchanged.

## What is compared

The host's offer binds its fresh transport session, peer-scoped ticket,
durable campaign ID, exact content manifest (both stock world GUIDs), current
level, native host epoch, checkpoint generation, receipt and size. File names,
file data, commands and guest inventories never cross this connection. The
local package verification is separate; a checksum is a consistency check,
not authentication or proof that a remote actor was installed. Peer numbers
are not durable player identities.

Each offer freezes a validated weather/time observation, the complete
current online NPC/mutant census (up to 256) and the phase/objectives of
every task in the current complete host journal (up to 128 tasks, 32
objectives each). Missing sources, stale census/sky, incomplete journal or
exceeded bounds withhold the offer rather than truncating it. Offline A-Life
and unrelated script state are not included. Once all typed rows arrive, the
guest asks the live host to confirm the same ticket; buffered rows by
themselves cannot complete preflight. Responses expire after 2.5 seconds,
and a paused guest must reconnect rather than replay old queued traffic.
An ordinary session probe lasts at most 60 seconds; starting another probe is safe.
The separately opted-in native managed CoP runtime can keep that same local
transport after the first minute: only a newly acknowledged exact OV4 role
grant from the installed guest and its live host solver renews it. A menu
query, repeated ACK, unrelated peer or incomplete baseline does not. This
retains a socket, not an installed checkpoint or permission to act. After
the minute mark, 2.5 seconds without a qualifying renewal closes it; native
source, role, action and query freshness limits remain independently shorter.
A new world/offer does not inherit the renewal.

Native-managed transport admits at most three remote NPSB sockets (including
pending preflight candidates), giving host + three guests. Independent peer
identifiers, leases, actual native actor/client incarnations and solver roles
must remain distinct. A conflicting local native observation cannot replace
another peer's established row. The host can read a complete current managed
cohort through `Endpoint::native_guest_party_members()` only when every
physical remote socket has its own current exact acknowledgement; pending,
legacy or ambiguous slots make that query unavailable. This is a read-only
cohort witness, not a grant for existing single-owner stock combat, sleep or
save providers. Verified end-to-end four-player CoP gameplay still requires
integrated native custody and the user's Windows tests.
The native managed role is scoped to the original socket's immutable offer
and its paired control grant. Publishing a later verified checkpoint (even
on the same map and host session) fences the old role. The native rejoin
coordinator checks the new exported world and sealed private inventory,
opens a completely new probe and obtains a fresh peer/offer identity. A
route change also requires the new host session. Thus the new connection
has its own preflight budget even after hours of play; an old socket or a
replacement control grant cannot silently resume the previous authority.

**Important:** these are live observations assembled *after* the native
save, not an atomic sample of the same simulation tick. The production offer
carries the explicit `live_after_save` origin. The core guest refuses to
install it and the core host refuses to acknowledge it as gameplay, even if
the save receipt matches. A new snapshot supersedes the old one; travel,
loading, rollback and authority replacement revoke outstanding offers.
New offers require a new verified native baseline; an old package on disk
alone does not reopen a world.

## Before gameplay admission

A future playable mode needs verified loading/remapping of the guest's own
actor and personal inventory without leaking host inventory or triggering
scripts, trustworthy guest enrollment, and either a checkpoint-bound world
capture or ordered, verified catch-up to the host's current simulation.
It also needs Windows testing on separate licensed CoP installations.
The checkpoint-bound positive handshake tests exercise the coordinator with
explicit fixtures; they are not evidence of playable client admission.
