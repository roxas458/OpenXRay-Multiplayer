# Original shared campaign restrictors

A verified active native guest can satisfy a positive physical story
predicate using the same stock position/shape test as the host. This
supports both the original direct `on_actor_inside` and named-zone
`on_actor_in_zone[digits]` branches of `xr_logic.script`, including
conditions within a multi-condition active `sr_idle` scheme.

The adapter does not hardcode the original info portions or perform the
quest effects. It derives the bounded positive-effects descriptor from
the source-pinned, actually mounted native ini row and independently
compares its destination, signed requirements and complete effect list
with the actual currently parsed Lua condlist. Randomness, arbitrary
functions, alternatives, negative effects and unknown syntax fail closed.
The sole permitted function shape here is one exact latched, two-argument
stock encounter action, subject to the live checks below. The exact stock owner, named target, Lua wrappers, active scheme,
current source/section, pristine owner/world, and the complete currently
solved native guest cohort all have to agree.

Both original actor0 predicates remain first. Only the fallback boolean
is inserted before `then` at stable original lines 782 and 798. The
original `pick_section_from_condlist` and `switch_to_section` still do
all flag changes and transitions exactly once, under their original stock
ordering. The adapter does not spawn anything itself or award items, advance timers,
play cutscenes or teleport anyone.

The supplied original 1.6.02 configurations contain 35 direct positive
inside conditions and 125 positive named-zone conditions. Much of that
catalog is actor-specific (teleports, cutscenes, puzzles, tutorial UI,
health, inventory, hostility or reversible actor-presence flags). A
generic any-player rewrite would incorrectly trigger actor0 effects.
The present source-state safety anchors admit eleven reviewed flags-only stock rows:

* Jupiter science investigation: two distinct damaged-room entries; disarmed once the original shared flag is set. Both use a destination followed by the condition list.
* Disappearance: two original direct triggers and four original named
  medic-location investigation states.
* Plateau: the original armed arrival trigger, not the teleport itself.
* Snag's stolen-equipment search: a stock shared information pulse after
  the actual original stolen-equipment prerequisite.
* The subterranean package approach: a stock shared location flag, not
  the later separately scripted encounter or reward.

These anchors refer to exact owner-supplied configuration hashes and
original active sections, not custom quest definitions. One further family contains eleven reviewed encounter rows: three possible
first approaches and six later approaches in Lab X8, the Pripyat corridor
encounter and the second snork wave on the package search in Zaton. These
are **eleven rows, five squad descriptions**, not eleven quests. Only an
unconsumed original positive latch followed by the exact authored
`create_squad(section:smart)` is eligible. Rows with timers, actor UI or
other effects remain vanilla-only. The host checks both elements and their
ordering against the running condlist, the actual system.ini, source-pinned
stock callbacks, board singleton, both smart registrations, live A-Life
entity/graph, actual configured faction and member list, the original patrol’s
first vertex on this level, and absent forward/reverse story identity. A broken,
busy, uninitialised or already-consumed encounter never becomes a guest
fallback. No guest-supplied command, coordinate, entity ID or spawn
parameter is accepted. The one actual stock Lua dispatch still creates the
squad; there is no second dispatch. Other rows and all negative/outside
conditions remain unmodified.
The source checks optionally inspect the private script/config archives
and verify all 22 descriptions and both insertion lines. Raw game
resources are not distributed. Windows compilation and campaign
playthrough are still acceptance gates.
