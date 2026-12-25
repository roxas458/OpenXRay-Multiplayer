# Managed guest actions (development fixture)

OV11 is an optional reliable ordered transport for the exact locally paired,
acknowledged managed native owner. It does not extend the older pending OA
facility, authorize stock packets, enroll players, confer gameplay Ready,
or provide an arbitrary inventory/HP mutation interface.

The native host provider explicitly advertises its supported closed verbs
(`use_medkit`, optionally `drop_medkit`, and `pickup_medkit` only with the native pickup provider) and independently verifies its
actual actor, solver, role and private custody. The initial subscription
also passes through the native owner-thread handler: an idle reply requires
a verified medkit count, not a transport-only success. Only advertised
operations become available on the guest. The pickup bit additionally requires
a separate nonmutating ordinal-zero subscription extension from that exact
peer; the original subscription never receives a capability its older codec
cannot decode. New peers fall back to the original subscription on an older
host without retrying any inventory mutation. The packet has no target entity,
item identifier, amount, position, health value or script command.

Within one actual managed role, a single outstanding ordinal is retained.
The host checks the exact already acknowledged grant at packet arrival and
retains its original receipt time. Poll never invokes native mutation; the
owner-frame callback irrevocably consumes a fresh request before running the
provider. A deferred health or world-item operation preserves that exact
ordinal until the provider returns a definite completion, with no second
begin or retry. The UI gives a deferred native world drop or pickup up to ten seconds (and medical
self-use three seconds) before displaying unresolved status. A timeout is
unresolved rather than permission to repeat.
The callback or subsequent completion is rechecked against the current
same-role/lease ACK before queuing the reliable private result. No response
or mutation is inherited by a reconnected peer or successor role. Unconsumed
requests expire without mutating state.

The optional persistent guest Viewer accepts H for medkit use and G only if
the host's real provider advertises drop. It uses the exact installed native
actor/body ACK, one key edge and a current receipt. F requests a nearby
medkit pickup only with the separately advertised native provider. The host
chooses a genuine eligible world medkit; the guest cannot supply a native
item ID, position, arbitrary quantity or claim of success. Focus loss, role gaps,
dialogue and capability loss discard queued input without replay. The HUD
shows the actual last host receipt and verified medkit count, not optimistic
health or an invented item. Full inventory/equipment/weapon handling and arbitrary ground pickup are
not enabled by this stream.

Portable tests: closed fixed-width codec and input edges; real independent
ENet peers with exact action owner, delayed native completion, lost/duplicated
reliable request, reconnect and shared world observations. The simulated
180/200 ms RTT tests use only the fixture's own local sockets. These support
transport validation, not proof of actual CoP native inventory/health,
rendering or complete Windows campaign gameplay. Native medkit, world-drop and nearby pickup providers must be independently present and verified in a matched build;
normal binaries do not gain these abilities merely from the transport code.

## Ordered stream priority under latency

All native owner/control frames, replies and optional scene pages retain the
same reliable channel and wire formats. The pinned ENet implementation keeps
unsent reliable payload separately from its ordinary outgoing list. The probe
budget now counts those queued bytes and retransmissions as well as the
already-sent reliable payload and the ordered sequence span behind its oldest
unresolved command. An out-of-order ACK does not release that span.

The scene lane admits at most 8 KiB and 14 ordered command slots (with a
conservative per-frame allowance); faster native pose traffic has a middle
10 KiB/18-slot limit, requiring reserved body/clock/role follow-ups. The
original 12 KiB/24-slot control ceiling is retained, subject also to the
half-receiver-budget sequence limit for the actual MTU. Thus optional snapshots
cannot fill every slot before an actual owner action receipt. At 20 Hz the
actor publisher backs off fast updates when a private reply is pending, while
the established 250 ms native keepalive, exact role/ACK validation and all
original source/view/intent TTLs remain unchanged. Quest replies and personal
receipts are attempted before optional speech or scene pages; managed canonical
journal progression precedes presentation. No packet can overtake already
admitted reliable traffic and no intent is replayed.

The new local ENet regression constructs a real queued-reliable backlog *before*
flush, demonstrates the previous ordinary-outgoing counter is still permissive,
fills the bounded scene/pose lanes, queues control replies in the retained space,
holds ACK processing for 200 ms, and checks ordered arrival plus bulk resumption.
It is registered for the matched user-triggered tests; source review is not a
measured retail-game WAN benchmark.

## Deferred original dialogue transaction

The existing OV7 dialogue stream can retain exactly one genuine native
original-choice transaction while its stock item transfer is in progress.
`pending` is strictly a local callback marker and is not valid on the wire;
subscribing, beginning or cancelling a conversation cannot create a deferred
choice. The original verified offer, contact, selected row, ordinal and
actually received role ACK remain unchanged. The native provider may poll
only the exact still-current reservation, and completion additionally names
that original Request (including its original ACK), not only the peer/lease.
A wrong, duplicate or successor request cannot consume that reservation.

A native provider still has to revalidate its actual NPC, private custody,
stock world and canonical quest transition. The final host outcome must
follow the original selected text/contact; an incompatible deferred result
is recovery rather than an invented successful quest. Only then is a reliable
private response and accepted shared speech event emitted once. The existing
synchronous dialogue path uses the same final validation. Waiting beyond the
previous three-second client timeout does not clear an outstanding request or
permit a new choice/cancel; only the exact reply or actual new role clears it.
The already rendered prior offer remains an inert reference while the request
is outstanding, not a renewed NPC offer or an additional native action.

The extended two-peer ENet regression source holds a deferred choice beyond
that prior timeout, refuses wrong owner/ordinal and duplicate completion,
checks there is no speculative speech/quest success, then supplies a fixture
final result and verifies the canonical journal plus isolated reconnect.
This transport alone is not proof of arbitrary stock Lua item handoff support.

### Temporary issued-ACK age gap

The host role's existing lifetime is measured from the actual ACK arrival; a
native action's permission is measured from the original sent grant. At WAN
latency the latter can expire briefly while the *same* role is still live.
OV7 retains its original deferred reservation, ordinal and queued reply across
that gap. Pending unconsumed requests and visits still expire at their original
bound; there is no native mutation, speech, reply or TTL refresh without a
fresh issued ACK. The read-only `native_guest_dialogue_retained(lease, request)`
indicates whether a provider may keep waiting for that exact original request;
it is not action permission. The normal deferred accessor and completion both
still require the fresh ACK. A retired owner, disconnected socket or changed
world invalidates the reservation outright.

The extended real relay fixture pauses only Fox's own ACK stream at 180/200 ms
RTT while maintaining source/pose/control refresh, observes the issued-age gap,
checks that completion is refused but the exact reservation survives, then
resumes ACKs and completes once. A separate unresolved choice is actually
disconnected, and its old reservation cannot complete under the rejoined role.
These network regressions are registered but require the developer-run tests.

### Explicit personal PM readback and owner actions

The new optional OV11 weapon subscription uses a distinct extended receipt;
old clients keep their original 8/10-byte payload and closed supply masks.
Only a bound, actual native PM inventory provider can advertise individual
weapon action capability bits. The managed Viewer shows the most recent
verified personal PM hand/carried state and real magazine/reserve counts.
R requests a magazine refill, T equips and Y holsters, only if negotiated and
current exact private inventory state permits. Each key sends a single typed
ordinal tied to the current native role ACK, never a slot, item ID, quantities,
fire request or raw stock event. Applied receipts must match the preceding
actual state: move only the verified reserve into the magazine, or preserve
counts while changing the real hand state. An unresolved action cannot be
retried implicitly or inherited by a new lease. R denotes a magazine refill,
not the native stock reload animation. These actions do not add firing.

**Exact receipt recovery.** An already applied, synchronous native result
can outlive a brief gap in the *original issued ACK age* while its exact
socket and role remain live. Its consumed ordinal/result is retained, and
only a freshly acknowledged grant can send the queued response. The guest
also retains a reliable historical result across a temporary local actor/game
observation gap, but displays it or admits another action only under its
fresh exact role. An expired unconsumed ordinal reports definite `stale`,
never executes later. U explicitly refreshes the same verified private bag
through its read-only provider, after a definitive stale/denied result. It
never retries an unresolved mutation. A native terminal recovery fences
further mutations for that role. Inventory actions and pending/active original
dialogue are mutually exclusive because both may change the same private bag.

The local OV7 conversation lane and the OV11 inventory lane now use mutually
exclusive native mutation admission. An unresolved R/T/Y or supply request
cannot be overtaken by an original guest dialogue, and a pending E or a live
offer cannot be overtaken by an inventory mutation. Both guest submission and
host owner-frame admission independently check this boundary. Read-only
ordinal-zero subscriptions remain separate. A conflicting request from an
older client receives its exact definitive stale/denied ordinal without
running a native effect. A definitive normal closure permits new actions; an
uncertain native recovery receipt fences both mutation lanes until the exact
role/world is replaced or recovery is resolved. The complete actual bag proof
still includes every gear row, active hand, ammunition, condition, money and
native item identity. First-armed R/T/Y projections therefore invalidate only
the old choice, not subsequent supported original info and finite-money tasks.

### Reserved, explicitly disabled native combat action contract

The staged OV11 codec describes one future `fire_pm` intent with the same
exact role ACK and strictly next ordinal, and a 250 ms original host-arrival
admission bound. It has no peer-selected target, position, damage, weapon ID,
quantity, held trigger or synthetic projectile data. The optional op5 combat
receipt is separate from unchanged supply/weapon op2–4. A future applied
receipt must match the exact original ordinal and owner, monotonic committed
native source/receiver serial, actual previously held PM inventory and exact
one-round decrease with unchanged reserve, hand and supply counts. A magazine
decrement alone or a detached native projectile/target probe is not a genuine
discharge. This contract does **not** enable firing: the production host
capability mask still rejects `fire_pm_cap`, the reserved subscription is
ignored, decoded requests are denied before owner callback, and the guest
has no trigger or combat subscription. Only a future verified actual native
source, target receiver and durable ledger commit can activate it.

For all existing actions, an exact actually issued grant's request can arrive
while its separate ACK was never admitted. The host checks its bounded own
issued-grant history under the same retained exact live role and consumes the
next ordinal only as a **definitive stale, no-effect response**. An unknown
copy, different identity, retired/reconnected role or invented solver step
cannot create an action or a fresh ACK. A later fresh ACK can deliver that
response; no old native action is queued or replayed. These are source and
registered adapter fixture checks, not a completed native combat playtest.
