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
