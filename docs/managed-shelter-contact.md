# Actual host marked shelter point contact (optional OV6 extension)

The host's active, original `hide_from_surge` task (or native dedicated shelter
spot) can expose a real registered map objective. The native source now also
checks whether each admitted managed recipient's **actual host-native foot
point** is in that exact marked restrictor. This is separate from sky rendering
and from distance to the objective center. It does NOT mean "safe from
emission", immune to damage, or recognize all scripted alternative shelters.

The same original exact task/active objective/map-location proof that supplies
the distance also resolves one actual native `CSpaceRestrictor`. Ambiguous or
unlocated task objectives have no contact result. The host checks real Level
object/CSE, ordinary ALife registration, host server owner, same graph level,
section/story, and the original actual `CCF_Shape` sphere/box list against its
CSE shape data. Only the exact stock restrictor type, valid nonempty bounded
shapes, and the actual current native managed CActor body/lease/solver step are
eligible. `CSpaceRestrictor::inside` is the same stock geometry function used
by `CScriptGameObject::inside(position, EPS_L)`; no Lua method, synthetic shape,
new objective, story actor substitution or damage event is invoked. The point
is the exact current native actor foot, never a camera or peer position claim.

Compatibility: the original OV6 subscribe/snapshot/withdraw layout is unchanged.
The upgraded client first sends the original subscription, then a separate
optional `subscribe_contact`. A legacy host ignores that unknown operation and
continues legacy snapshots; a legacy client never receives the new snapshot
operation. The upgraded host sends contact only to a currently matched
subscriber with the exact native role, acknowledged grant, current solved
body and matching actual host target. Each per-recipient result contains a
closed inside/outside enum, actual quantized position, native role/step and
source age. It piggybacks the existing replaceable sky snapshot, not an
unbounded queue. Unknown contact is explicitly absent. Old source ages,
changed/moved recipient position, missed role acknowledgement, role/step
mismatch, unavailable geometry or stale native source hide the result. The
persistent HUD says `INSIDE/OUTSIDE MARKED AREA`, not safe/danger or immunity.

Stock CoP emission damage, exact scripted safety membership, radiation, psy,
particles/audio, alternate shelters and campaign script-side effects remain
outside this change. Source checks prove the original pin and source wiring,
not native compilation or retail gameplay. `python3
 tests/check_shelter_contact_source.py [path-to-pinned-openxray]` is read-only;
codec, owner and ENet assertions are included for the manual test path.

A clean GOG CoP installation may have no loose `gamedata` directory. The opt-in
local console command `oxrmp_export_surge_source` in a newly manually built
OXRMP engine reads the two effective named surge resources via the mounted VFS
into a fresh private app-data directory. See [local source diagnostics
(Russian)](local-surge-source-ru.md). It neither installs scripts nor activates
retail emission logic.
