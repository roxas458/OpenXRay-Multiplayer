# Native same-location party controller ownership

The movement controller no longer uses one global owner pointer. A bounded
owner-thread registry accepts up to three distinct native movement sources,
with exactly one slot for each peer, native actor ID, client ID, lease,
native actor/controller/solver-body address, native birth and managed role.
Every owner shares the same scene, session and world generation. Foreign
or replacement identities cannot silently take an occupied controller.

Each controller already owns its own exact input inbox, step fence, jump
window, and stamina clock. The retained per-body ownership is now checked
against the resolved actual source on submission, every solve/observe frame,
stance update, stamina and close. A native body swap under an old role
cannot inherit these counters. Only explicit native stop or a verified
actual detach frees its slot; an expired network binding does not free
another live native body, and retiring one controller does not erase the
other two.

This is the native motion-ownership prerequisite for four total players.
It does **not** make a second/third role active: the existing managed-role
admission, stock story exclusion, private inventory handoff, current OV4/OV8
acknowledgements, contact-pair admission and shared checkpoints still have to
prove those independent guests. No new gameplay, world mutation or
inter-guest ODE contact is authorized by acquiring an ownership slot.

Static source checks verify the native call order and exact-body fence.
The portable C++ regression fixture covers three claims, fourth refusal,
duplicate IDs, foreign world/thread, stale lease and independent retirement;
it still requires the user's manual build to run.

## Pending body movement among current companions

Pending bodies now collect reservations for the exact current link/lease.
If a link has transitioned to a native managed solver, its reservation comes
from the latest actual solved owner sample rather than the transport-paced
seed. A missing, dead, stale or incompatible sample is not interpreted as
empty space: defer new pending spawn and retain existing pending positions
without generating new admission seeds or accepting old interaction verbs.
The explicit current owner can still report a stationary pending pose.
Overlapping known footprints permit only monotonically outward horizontal
escape from an already intersected volume; new penetration and crossing
remain blocked.

These are deliberately conservative local CDB movement reservations, not
simultaneous inter-guest native ODE contacts or a guarantee of no overlap
between real physical solver frames. No extra gameplay role is admitted.

## Protected native NETID bank

The optional matched native host fixture has a three-row protected ObjectList
bank in place of its original single private row. Each entry must be an
exact dormant owner-thread native object in the real NETID map, absent from
active, sleeping, crow and destroy lists. Duplicate IDs/pointers, ordinary
map occupants, a fourth row and cross-thread insertions/removals are refused.
Removing one exact row cannot release the retained other rows. The
prepared frontend's full empty-map census still detects every protected
row, and its own private owner cannot coexist with the host bank.

In this matched build alone, map slots store a pointer-sized lock-free
atomic word; the protected pointer is tagged in that **same** atomic word.
The public lookup observes this tag before converting a value back to a
pointer. It cannot return a formerly protected pointer just because that
row's separate ID marker was cleared while a reader was in flight. Normal
entries get an untagged value through the same map lookup. Existing internal
map-only ownership/empty-map checks see the actual unmasked identity;
private release compare-exchanges only the precise tagged pointer to zero.
Compile-time checks require a lock-free atomic, unchanged map-slot size and
alignment, and an aligned native IGameObject type. The ordinary non-fixture
OpenXRay path remains the original unmodified pointer array.

The portable native host-row fixture source covers three actual dormant map
objects, fourth/duplicate/foreign-thread refusal, ordinary import behind
the three protected IDs, separate retirement and replacement, and repeated
same-ID transitions during concurrent ordinary lookup. This is still a
source-only result until the user's manual compilation and execution.

The actual HostParticipant construction/attach and active Registry
admission remain deliberately single-active; the physical world and
contact-pair owners are not widened by this map prerequisite.

## Independent protected native PHWorld bodies and contact pairs

The optional matched ordinary host world now maintains three physical body
owners, with distinct actual native IGameObject/ID, CPHActorCharacter,
IPhysicsShellHolder, ODE body and space, creation/solver birth steps and
configured geometry. Exact protected NETID and spatial/active membership
remain required; an occupied/overlapping native footprint or fourth body
is still refused. Each held body is observed across the real stock solver
frame with separate measured path and one-use native static impact. The
exact inverse clears only that body's measurements and contact witnesses
before retiring its ODE body. Unexpected native teardown is not permitted
while a protected row is held; ordinary never-enrolled bodies are unchanged.

Each body slot has its own actor0 contact receipt, last-step/joint count,
stance parameters and bounded eight-creature census. Replacing or retiring
one body does not clear a different body's contact or impact state. NPC
witnesses are still short-lived and stock canonical body class/identity is
rechecked before the ordinary solver attaches contact joints. Stock NPC
retirement invalidates that object in every retained per-body census.

Managed-body pairs can pass the native NearCallback guard only if *both*
physical bodies and their independently armed actor0 receipts remain current
and name the same exact ordinary actor0 object, native body, ODE and creation.
Only the existing exact solid primary-shape contact route is used. It denies
motion rays, cap/restrictor/foreign shapes, invalid material and any generic
near/object callback or pair damage. Managed↔managed and NPC joints never
increment another body's actor0 receipt. Stance resizing remains restricted
to the requesting body and exact current stock CDB/physical broadphase.

The expanded cold fixture source exercises three actual renderer-less CActors
and the ordinary actor0, cross-owner rejection, dual receipt gating, physical
noncrossing of two guest bodies, zero actor0 joint receipts for that pair,
independent measured path and retirement without clearing the surviving
pairs. This fixture has not been compiled or run. The production
HostParticipant construction/attach and Registry active admission remain
single-active. This change prepares real solver/contact isolation; it does
not yet claim three simultaneously active networked gameplay roles or
a complete four-player campaign.

## Independent native HostParticipant allocation and retirement

The optional matched host can reserve three separate dormant CActor owners
instead of refusing any additional protected native NETID row. Each claim
is bound to the exact live scene/session/story client/Registry incarnation,
committed CSE and private native client pointers, native IDs, member/offer/
birth, and distinct native row/client lifetime marks. Duplicate or cross-
scope claims and a fourth reservation are refused. An expired weak mark is
not permission to erase a retained native object.

Allocation and attach require an exact complete set comparison between the
attached owners in this bank and the native protected ObjectList bank and
atomic map tags. Unknown, incomplete, duplicate, ordinary or prepared-
frontend rows cannot be mistaken for this party. An available ID and map
slot are preflight evidence; the actual atomic insert independently rechecks
ownership. Each participant keeps its own claim held through body/ODE,
resource, protected map entry, actor and lifetime inverse. Other claims are
not cleared by one participant's inverse.

Native mutable camera, condition, inventory/character information, local
managers, physics support/controller/body, renderer instance, retained
outfit visuals, collision form, AI location and sound instances must be
independent of actor0 and other participants. If an unexpected actor visual
instance aliases another owner, its bone callbacks and pool lifetime are not
changed by the requesting participant. The rig/AI/CForm refresh and solved
native animation check this independence before touching these resources,
not only at final readback; contact pairing also rechecks it.

The portable claim regression fixture covers three owners, fourth and
cross-scope/native-identity/mark refusal, foreign thread, expired claim and
independent release. The native map fixture exercises actual complete set
and available ID checks, duplicate/substituted rows and replacement. Neither
fixture has been compiled or run. Higher-level Registry single-active
managed-role admission and private story/inventory/recovery proofs remain
fenced; this is not yet a four-player campaign runtime claim.

## Whole-cohort physical NPC contact observation

Host contact refresh now collects each exact current sensory-cohort member's
own eight nearest canonical living supported NPC/mutant physical witnesses,
including a genuinely empty local set. The xrayPhysics layer has a bounded
collect/commit census phase. Staged rows are not visible to NearCallback,
and commit requires every actually held physical body exactly once, same
owner thread/frame/solver step and exact native body, owner, ODE body/space,
creation and birth. A false/incomplete visitor or a mismatch withdraws the
whole staging attempt; no prefix can authorize one recipient's contacts.

For existing single-active gameplay with additional unadmitted invitations,
the prior exact managed-motion visitor can still be tried only after the
complete attempt was discarded. This fresh fallback is committed only if
there is exactly one physically held native owner. It cannot accidentally
publish the first of several active native bodies. Native NPC retirement
removes its retained witnesses; changed guest membership invalidates the
old committed census until the next complete owner frame. Existing separate
actor0 and guest-to-guest contact receipts are not cleared by the NPC census.
Ordinary stock collision class filters, allowed primary geometry/materials,
no generic object/near callbacks or damage, and all prior gameplay admission
gates are unchanged. Expanded cold fixture source checks incomplete and
model-less census denial and unaffected independent actor0 pair witnesses;
no compiler or real game has run in this source-only stage.
