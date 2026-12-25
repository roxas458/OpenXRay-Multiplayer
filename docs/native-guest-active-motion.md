# Managed native host movement boundary (0.15 experimental)

The managed host participant is the actual local stock `CActor`, separate
from the story actor. The private NETID row is deliberately invisible to
ordinary stock object lookup and never enters stock actor update/schedule,
view, control, or Ready. This movement owner does not create that actor or
body and does not change those exclusion rules.

* `HostController::open` requires a Registry-issued managed provisioning
  ticket, independent current owner proof, exact actual protected CActor
  row and loaded stock actor condition. The native physics proof requires a
  genuine `CPHActorCharacter` in the ordinary live stock world with exact
  owner, real ODE body/space, native physical spatial row and consistent
  activity membership. A dormant resource, PreparedOnly world, frozen or
  processing world, and actual MT solver registration cannot qualify. The
  single-use controller initializes only the own acceleration-lock field
  (stock `reinit()` initializes it to zero), motion flags from the actual
  collider, and saved acceleration. No generic reinit or Ready state.
* `drive` first accepts neutral input only, permitting a real initial solver
  step without circularly needing a guest gameplay ACK. Nonzero intent
  requires current actual managed role ACK; original host receipt time and
  one-shot jump edge are retained. The native grant issue and ACK receipt
  have different freshness clocks; a brief lack of a current grant can
  happen while the exact role remains live. Neutralize current movement,
  clear the held sample and pulse, and retain the sequence/lifetime fence.
  Only a genuinely new exact-role receipt strictly after the last gap
  may resume movement, with no pre-gap jump pulse or banked stamina time.
  Actual transport withdrawal, body loss or lifetime teardown remains
  irreversible. Native callbacks are followed by exact current actor/body
  re-resolution before
  further mutations. No local guest pose is accepted.
* The closed movement plan uses the real local actor configuration and
  independent actual inventory/backpack and condition. It calls native
  `SetCamDir`, `SetMaximumVelocity`, `SetAcceleration`, and actual native
  `Jump`, with accepted horizontal stock actor orientation and first-eye
  pitch. A crouch change uses stock dynamic collision box only in an
  independently verified local stance-probe phase with no unreviewed own
  collision callbacks; the actual accepted box determines movement. For
  the exact protected body's successful `Jump`, or the stock destructive
  `ContactWas` latch on a later real solve, rearm the same `s_fJumpTime`
  recovery interval used by stock CActor. Only subsequent completed ground
  intervals measured by the ordinary native physics clock progress it.
  Long flight, network delay, duplicate solver reads and paused wall-clock
  time do not pre-spend landing recovery. The persistent guest can hold X
  to request sprint while moving forward; Shift remains ordinary run. The
  actual single-player actor `CanSprint`, installed `sprint_koef`, valid
  standing collider, ground and forward intent are required. No sprint
  while jumping, crouched, aiming, sideways/backward or without sufficient
  actual local condition; these wishes use ordinary run/walk. An unsupported
  coefficient/aggregate falls back to the real normal run. Only solved
  forward grounded movement receives native `mcSprint`, actual stock
  `norm_escape_00` rig treatment and the existing stock sprint stamina
  multiplier. If the installed private rig lacks that optional sprint clip
  in its proven native partition, the actual installed stock run pose may
  render instead; this does not change physical sprint or condition. No generic stock `g_Physics`, stock keyboard callback, `SetPosition` on the
  body, or raw native packet is used.
* `observe` is separate from application: only a strictly later genuine
  stock solver step may yield actual foot, look, health, velocity and
  stance. The actor/controller presentation cache is reconciled to that
  real solved body, not the command. The first positive observation requires
  an actual per-body `PhDataUpdate` from a newer ordinary non-frozen step;
  a mere world counter without a solved body cannot qualify. Later stable
  sleeping bodies retain the last real body step. `SolvedBody` includes
  exact controller dimensions checked against stock native wheel/cylinder
  geometry, stock control environment (`grounded`/`at_wall`) and a positive
  support-contact flag only when this very step's real native contact branch
  and post-solver body readback agree. No stale ground normal or fabricated
  local floor. The actual solver records its used fixed-step seconds and
  cumulative ordinary completed step duration, excluding frozen stance
  probes and refusing mid-step duration changes. This permits bounded guest
  swept readback across real movement gaps without using world-counter delta
  as wall time. The concrete stock zero setter and these native shape facts
  execute inside xrPhysics behind narrow exported calls (including Windows
  DLL linkage). The Registry owner should observe the
  previous step, update the exact native CSE/role proof from that observation,
  consume current input, and drive the next owner frame before native solve.
* `close` neutralizes while actual ownership is still valid. If a scope was
  revoked first, its actual body and protected actor row must be removed
  before retirement. The actor lifetime mark is retired only after actual
  native resource teardown; the independent CSE/client row remains available
  for the subsequent ordered retirement.

## Exact own-role transport

OV4 op6 uses disposable channel 2, exclusively on the existing paired
loopback development session with explicit host managed-role enablement.
The guest must have a current exact OV4 role grant and have sent its own
ACK. The host checks a bounded history of actually issued grant receipts
(the existing clock/role/identity and 750 ms ACK limits remain unchanged).
It accepts only that exact acknowledged role of its own paired socket. The
closed fields are normalized axes, centidegree look, walk/run/sprint, crouch,
movement precision and held jump. Sprint uses the spare flag bit 16; the old
walk/run encodings are unchanged, mixed/unknown flags are invalid. An older
receiver rejects the new sprint wish; use matching native host and guest builds. There is no pose, object target, raw
stock packet, script, fire, zoom, damage, inventory or quest action field.

One latest sample and one jump edge are retained with original host-local
arrival. Both expire after the existing 220 ms movement hold, duplicate or
rate-rejected edges cannot become delayed jumps, and replacing movement
never renews old edge time. Host polling before the first ACK is neutral;
no input is admitted until a current exact positive receipt. The host
Endpoint alone can mint the `AcceptedWish` consumed by the native owner.
Stale lease/role, new world, missing ACK or proof loss cannot replay it.
A renewed exact ACK on the same live role does not port a previous held
sample across the gap. A fresh ordinal and original arrival strictly after
the gap are required; an older jump edge is discarded even when carried
by a new movement sample. No ACK/source/input TTL or protocol is extended.

This is not standalone gameplay readiness. Stock participant damage,
condition progression, animation, item/combat actions and interactive
campaign behavior require their own verified owners. A real Windows CoP
host+guest test is still necessary; source compilation and local ENet
fixtures do not establish retail playability.
