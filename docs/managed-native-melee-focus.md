# Additional ordinary stock mutant reactions and exact attack focus

The existing host-only, point-based protected enemy reaction now admits the
original factory `CTushkano` / `CLSID_AI_TUSHKANO` and `CAI_Flesh` /
`CLSID_AI_FLESH` when their exact current real native controller can use the
ordinary stationary `eAnimAttack` / `stand_attack_` variant. Both pinned stock
classes register `CStateMonsterAttack` and inherit its ordinary hit behavior;
their state managers choose ordinary attack for eWeak. The protected actor
cannot be passed to the stock global EF/squad evaluator, so these new actions
require the same independently verifiable stock zero panic-threshold weak
branch, actual ordinary home/morale guards, no active special controller,
and the already verified live canonical host NPC and guest geometry. For
Flesh, the previous conservative point-only retreat remains when attack is
not proven; it is not represented as a proven native danger evaluation.
No leap, run-attack, special rear animation, controller/psy/stomp or scripted
strike is added.

The original stock `CStateMonsterAttack::initialize` resets CMeleeChecker's
adaptive distance and hit stack when a new enemy attack begins. The protected
point-only path never enters that stock enemy-pointer state. This change uses
its actual loaded native min/max before the first selection, then calls the
real stock `MeleeChecker.init_attack()` once when a new exact private body
birth/epoch attack focus is installed. It keeps the actual native adaptive
values while that same focus approaches/attacks, clearing old authorization
and path focus when the source changes, ordinary stock behavior takes over,
or the body is withdrawn.

For the same active exact managed melee key (including role, native guest
identity, target incarnation, and species), the original adaptive maximum
now permits continued stationary attack animation until the real threshold is
exceeded. A new key always has to be strictly inside the actual initialized
minimum. Both values are finite and bounded for this narrow lane. The original
verified native global animation marker, exact current guest reborrow, stock
marker-specific range and field of hit, and actual wound/damage owner are
still independently required. Holding a valid attack animation never turns
its maximum approach threshold into a damage radius, never adds a stock
enemy pointer, and never invokes an old marker on a replacement guest.

The source checks use the pinned original OpenXRay classes, factory IDs,
state manager decisions, actual native CMeleeChecker initial/continuation
semantics and the existing actual stock marker path. No compiler, game or CI
was run. The installed CoP data, actual zero-threshold eligibility, small
mutant path behavior, and runtime Windows multiplayer still need manual
verification; this is not support for every original mutant ability.
