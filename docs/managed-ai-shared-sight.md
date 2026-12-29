# Canonical host native NPC attention on both players

The existing protected hostile-player reaction keeps its original exact stock
native relation, current visible-part ray, original weapon goal/marker and
private body admission. The native `CSightAction::execute_cover` free-idle head
pass now also supports a real ordinary neutral/friendly look at the current
managed guest. It uses the actual stock `CAI_Stalker::tfGetRelationType` with
verified fixed guest character/faction and neutral historic private-ID goodwill,
not a guessed NPC relation or an input from the guest. The nonhostile glance is
limited to the native free-idle action, the real weather/fov/occlusion geometry
and a conservative eight-metre cap. If the primary actor is already visible in
the NPC's actual visual memory, that ordinary stock sight priority remains.
This guard now runs before both the direct native factory and retail script
alias proof, for neutral/friendly and hostile head observations equally.
An already visible primary actor cannot lose its stock NPC look to an
artificial guest extension; even its temporary geometry ray is skipped.
The same stock head-only provider also declines a hidden, geometry-less
or animation-controlled NPC before either factory branch, preserving
original animation/visibility state.
The NPC's original cover/body action remains intact; only the stock native
head point is adjusted. The weapon path calls the separate hostile-only
policy, so a friendly glance cannot create an enemy, stock fire request,
interaction, persistent visual memory or quest event.

Each exact managed owner sight hint now retains the actual solver step/body
pose/pitch, not only the persistent actor identity. Every native sight/weapon
ray, creature pursuit/notice and actual melee marker reborrows the current
solved body in that same proven step. Before publishing the owner hint, the
verified private CCF_Skeleton's stock world-space shape cache is explicitly
refreshed after its real managed pose. The existing actual projectile owner
refresh shares that same per-body birth/solve/Device-frame refresh; the stock
smoothed bound is not updated twice for the same sample. No new native
collision object, spatial enrollment, actor substitution, memory callback or
permission is introduced. Later native frames still use their original stock
CForm cache updates; uncertain role/solve/geometry is unavailable.

Limitations: this is actual native head-only friendly attention and stricter
real geometry for the existing supported hostile actions. It does not enroll
the protected actor generically into the full stock AI enemy/squad system,
replace scripted or selected stock actions, or provide arbitrary NPC dialogue.
The changes were source-checked against the pinned engine; Windows compilation
and two-copy retail gameplay remain a manual acceptance gate.
