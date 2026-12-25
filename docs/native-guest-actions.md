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
