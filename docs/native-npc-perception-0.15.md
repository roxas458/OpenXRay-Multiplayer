# Authoritative NPC selected-target observation (OV10)

The persistent guest optionally requests a compact perception frame using its exact OV1 owner, grant and current world. The stock host scans only after a complete authoritative census; the NPC must remain an exact current registered CSE/A-Life/game object with the same incarnation, section, story and visual. For stalkers this reads `memory().enemy().selected()` and `memory().visual().visible_right_now()`. For mutants it reads `EnemyMan.get_enemy()` and that stock visual-memory test. It never forces an enemy or executes an AI/combat callback.

The local owner-thread verified target set distinguishes the actual story actor, another current stock NPC, and only the currently admitted and acknowledged managed actor. The wire exposes only `none`, `host`, `another`, or `you` and the real selected-target visibility observation. Unknown, stale, dead, unregistered or unresolved targets are omitted, not described as idle. No native selected-target identity is serialized. The host checks a managed target's current acknowledged role again before publication.

Only up to 32 actual NPCs within the existing 160-m observer interest radius are sent, with monotonic incarnation fencing, explicit subscription, rate limits and source-age expiry. Older subscribers/hosts remain unchanged. The aimed HUD still requires an actual matching skeletal mesh plus stock static occlusion test; nameless mutants are not assigned invented names. There is no global radar or through-wall label.

Verification: strict portable codec/parser, actual loopback ENet scope/subscription, unadmitted managed target omission, current host/other target, source withdrawal while actor remains, and old recipient isolation. The capture APIs were checked against the pinned OpenXRay source. Full Windows compilation and the retail native AI/renderer path remain separate acceptance checks. A selected-target observation does not establish that the managed companion is being perceived by actual NPC AI; such perception, combat/damage and private-ruck world pickup remain gated by the real engine lifetimes.

## Retail psydog phantom source compatibility

The original CoP `psy_dog_phantom` section uses the `SM_DOG_F` script
factory, with native client `CPsyDogPhantom` and Lua server
`se_monster.se_monster` (derived from `CSE_ALifeMonsterBase`). This is
different from the direct stock OpenXRay `CLSID_AI_DOG_PSY_PHANTOM`
factory, whose server is `CSE_ALifePsyDogPhantom`. The two registrations
and the native client spawn implementation were compared against the
pinned source and owner-provided original archive; proprietary archive
contents are not shipped.

The canonical host census now distinguishes both cases. The retail alias
must match the actual installed section, exact registered constructor
pair, real native client class and actual native-derived monster server
object. The pre-existing owner, birth, graph, life, world and two-way
scene/registry proofs are unchanged. A valid retail phantom no longer
makes every ordinary NPC and mutant observation unavailable when it
spawns. The stricter direct gameplay providers, visibility and
retirement/death rules remain unchanged; this does not add a phantom
attack, independent AI or synthetic model. Windows runtime validation
still requires a user-initiated matched build and real game encounter.

## Keep canonical creatures online around actual native guests

The original A-Life online/offline decisions test distance only to the
host's canonical actor, even in a shared world. A guest who crosses to
another part of the same map could therefore encounter an empty area, or
see a living NPC disappear while still close to them.

The stock dynamic-object switch and current online/offline squad member
loops now keep their original native actor test first. If it does not
qualify, an additional native-cohort proximity test can satisfy the
original online radius or prevent a distance-only offline transition.
The original can-switch, scheduling, spawn, destroy, save and script
callbacks remain the only simulation authority. Individual actual stock
creatures and registered squad members use the original game distance
metric; the generic squad wrapper also recognizes a qualifying actual
member when it repeats the stock online test. Transient psydog phantoms,
generic items, actor objects and zones are not independently activated
by this NPC/squad hook.

A complete exact acknowledged native guest cohort (at most three)
provides the real solved foot positions. No input wish or peer position
is used. The existing MT A-Life scheduler takes one immutable snapshot
for its original switch pass. It never consults the multiplayer runtime
or dereferences guest/native scene objects from that worker. The snapshot
is limited to the exact simulator, canonical actor, current graph level
and stock load serial, expires after 250ms, and is invalidated on a
failed/missing owner frame or explicit world/role teardown. Unknown or
stale evidence makes the added predicate false; solo behavior and all
stock switch authorization remain unchanged. This is not a second AI
simulation or generic script actor substitution.

Source checks exercise all five pinned distance-gate replacements after
composition of the existing travel/checkpoint/arrival hooks. Actual
two-, three- and four-player Windows gameplay with members separated on
one map, online/offline transitions and reconnect are still required.
A sufficiently dense simultaneous area can still exceed the existing
canonical roster capacity; this change does not increase the wire
roster size or prove full original story handling away from actor zero.
