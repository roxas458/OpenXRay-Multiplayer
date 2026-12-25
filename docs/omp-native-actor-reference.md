# OMP native actor comparison and independent OXRMP adaptation

The original OMP source was inspected at `xray-omp/omp-engine` commit
`0edc9b6c4ac08654aec9d59aabf75fc493a750ae`. The revision's root has no
license file or GitHub-recognized license. The separate x64 fork
`xrLil-Batya/xray-omp-x64` at `88820ce3b4f0647264b34206e7e641482508ae1f`
has a root AGPL-3.0 license, but its README identifies multiple inherited
engines and modifications. Neither the absent original grant nor the
x64 fork's license establishes a right to relicense all inherited code
under the OXRMP original-code MIT scope. No OMP source code/assets were
copied, translated, compiled or vendored into this project.

## Observed architecture

The original [actor network lifecycle](https://github.com/xray-omp/omp-engine/blob/0edc9b6c4ac08654aec9d59aabf75fc493a750ae/src/xrGame/Actor_Network.cpp)
and [x64 actor network lifecycle](https://github.com/xrLil-Batya/xray-omp-x64/blob/88820ce3b4f0647264b34206e7e641482508ae1f/src/xrGame/Actor_Network.cpp)
assume fully registered native actors. Their ordinary actor export/import
paths contain health, position, body/torso orientation, movement flags,
acceleration and the active inventory slot. Their spawn path uses the
normal actor/inventory spawn and processing lifecycle and can select the
story/current actor. The [original inventory](https://github.com/xray-omp/omp-engine/blob/0edc9b6c4ac08654aec9d59aabf75fc493a750ae/src/xrGame/Inventory.cpp)
and [x64 inventory](https://github.com/xrLil-Batya/xray-omp-x64/blob/88820ce3b4f0647264b34206e7e641482508ae1f/src/xrGame/Inventory.cpp)
perform ordinary slot activation, placement, owner/item callbacks and
object processing. Both weapon implementations use real native weapon
spawn/import/export, ammo and state; the actor animation paths select
leg motion from actor movement and torso motion from the actual active
native item and its animation slot/state rather than from a welded mesh.

That confirms the architecture difference: OXRMP's managed participant
is a special protected non-story native CActor in a local private NETID
row. It deliberately does not enter generic stock `net_Spawn`, Ready,
actor control, scheduler or broad item callbacks. Receiving an OMP active
slot or raw actor update would not establish actual local ownership of a
weapon; nor would it make the original single-player story callbacks safe.
The current native managed inventory remains a verified six-supply ruck;
no PM or ammo, detector, torch, armour slots or firing support is claimed
by this work. Those require a coherent actual independent native item
lifetime and custody/inverse, not a received visual label.

## Independently authored native landing presentation

This adaptation uses *our existing pinned OpenXRay* source only: the
stock `Actor_Movement.cpp` landing threshold/short and hard landing
windows, `ActorAnimation.cpp` conditional normal/crouch landing clips,
and OXRMP's already existing exact stock static-contact read, true
solver step/elapsed/support and private rig. It adds a local landing cue
only for an acknowledged managed body's same-step selected solid upward
contact, actual contact-regained latch and current native ground support
following observed airborne time. The real local crash thresholds choose
light vs hard motion; actual damage retains the existing separate native
condition and terminal proof. The actual owned installed rig must have the
stock corresponding leg clip in the same native leg partition. Each cue
can start once, at its own solved step, with no gameplay callbacks. Its
bounded stock presentation window uses actual solver time. Completed,
expired or invalid clips revert to the actual normal solved gait without
replaying one-shot animation. Unknown clips are optional, not counterfeit
body/weapon state. The original managed body/lease, shared world and
authoritative HP proofs remain unchanged.

No network schema changed. No generic actor animation, weapon action,
Ready or inventory adoption is added. Source checks inspect the actual
pinned engine and new local integration, and portable policy tests cover
fresh/duplicate impact, no-contact/wall/wrong-step and stance invalidation.
The user alone launches builds; actual Windows retail validation remains
outstanding.

## Independent sprint path

Both reviewed OMP native actor paths carry the actual movement state and
select stock sprint animations from that state. OXRMP does not import those
raw states. Its closed typed motion wish now supports an explicit sprint
pace, with the original native OpenXRay `CanSprint` checks and the installed
local `sprint_koef`. Only the host's actual completed standing forward
movement is marked as sprint and gets the stock `norm_escape_00` leg clip
and native `ConditionWalk` sprint multiplier. A refused, crouched, airborne,
side/backward or aimed sprint is ordinary movement; a sprint input is not a
new stock action/weapon operation. Hold X while moving forward; Shift is the
ordinary run control and old wire walk/run flags remain unchanged. The new
sprint wish is meaningful only on matching builds. No OMP code imported.
