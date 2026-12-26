# Managed native wound persistence prerequisite

The existing protected private actor receives only the explicitly supported immediate condition lanes. Stock mutant melee is different: its original `CBaseMonster::HitEntity` defaults to `eHitTypeWound`, and `CEntityCondition::ConditionHit` creates or grows a `CWound`. Replacing that with HP loss would omit blood loss, healing, and future checkpoint state. This stage does **not** admit mutant or additional firearm wound damage.

## Exact data

Pinned `CWound` stores twelve `ALife::EHitType` float sizes, each capped at 10. Its ordinary save uses a byte bone ID and q8 quantized size. In contrast, the managed local snapshot uses exact IEEE float words, one row per actual bone, original vector order and current bleeding flag. This preserves even tiny live wounds that a q8 round trip would erase. The closed durable schema limits rows to 64 and actual bone IDs to 0–63; the native provider additionally verifies the real installed rig count. Unknown older profile wound fields are not evidence of clear wounds. Invalid, duplicate, foreign bone, inactive/destroyed wound, active particle or blood-drop side effect is denied rather than normalized.

`managed_wound_native.inc` captures real stock `CWound::TypeSize` values from the actual private `CActorCondition`, and stages native `CWound` objects with each exact saved size using `CWound::AddHit`. It must not invoke stock `CEntityCondition::AddWound`, which applies a randomized hit-size multiplier. Complete staged rows are swapped only after validation; exact native capture readback must equal the input or the previously clear state is restored, and staged rows are released. No global entity registration or stock actor0 side effect is involved.

The native owner clock helper is gated by the actual private physics-body step and actual host `Level().GetGameTime()`, matching the stock SP condition time source. It fails on backwards/nonadvancing step or unknown/excessive clock gap, and never uses a client timestamp. Where a real wound is present it calls only the original `CEntityCondition::UpdateHealth` (bleeding, actual stock healing `ChangeBleeding`/`CWound::Incarnation`), `UpdateWounds`, and shared actual health/power commit/clamp; the full `UpdateCondition` would run unrelated callbacks and is intentionally not called. Body retirement clears the clock, restoration binds it to actual current host game time rather than wall time. This helper is **not live in the managed frame yet**.

Until the whole durable V3 personal/checkpoint/route/rejoin path and actual wound-clock owner are integrated, the real managed checkpoint preflight now requires a verified native **clear** wound observation. Capture failure, actual wound rows or live bleeding blocks a new write. This deliberately does not convert an old unknown durable field to a verified clear state: durable migration/enrollment and actual restore are a separate coordinated stage. Existing no-wound damage, bandage/medkit, rollback and stock actor0 paths are unchanged. No wound damage, generic private actor Hit/Die, or render blood effects are enabled. Pending integration and manual Windows gameplay acceptance; source verification only, no build/CI.

## Live V3 owner integration (next source-only pass)

The native private stock bag now binds an owner-thread wound value reader *after* actual body creation and condition load, restoring known V3 stock rows and comparing the complete actual personal state with the immutable source prior to control. Inventory-only pre-body comparison and first-recipe confirmation remain exact for the inventory/HP/money shape and do not pretend wounds have been restored. The only fresh known-empty migration uses the exact still-pending native first-enrollment receipt plus the newly allocated body's actual verified clear condition; first reservation bytes are unchanged, and the next verified grouped checkpoint may include V3. Returning V1/V2 unknown remains unknown even if currently clear, and fails closed if native wounds unexpectedly appear. Known V3 never silently becomes unknown. The callback also covers exact action/transfer/inventory comparisons and retirement while native body marks still exist. Failed/terminal/stale native capture abandons the in-memory handoff; previous durable checkpoint remains untouched.

Actual managed known-state clock runs on the real solver owner path before life/HP publication, with the original host game time and same-step idempotence for pre-writer plus ordinary frame. Current actual living native HP is projected into the private CSE before any later bag capture. Stock GodMode freezes this condition lane, and a clear known snapshot can safely rebase a large time gap without inventing or losing wounds; live wounds fail closed on a backwards/too-large clock gap. Retirement samples while its exact native body still exists and refuses to replace durable state with an uncertified terminal or partial snapshot. Common checkpoint and route writes now require that same verified known-state owner, or actual clear state for a legacy unknown/no-bag role. Snapshot exact bone values and ordering are preserved; changing installed actor models/assets between saves is outside the matched-stock scope and not yet a separately persisted rig fingerprint.

This owner/clock/restore linkage is **not** authority to create new wounds. Existing no-wound incoming bullet/contact behavior remains its previous narrow lane. Actual mutant wound impacts, full wound-aware medicine/armour and later player combat still require separate stock native source and runtime validation. Windows gameplay and build not performed.

## Actual ordinary stock FireWound onset

The sole new producer is the previously proven owner-thread stock `ObjectHit` from an ordinary NPC
projectile, at its actual private skeletal bone and exact source/weapon incarnation. Its local
immutable receipt additionally records whether the current exact personal owner has known wounds.
Admission and consumption recheck actual protected body, durable native bag, profile mark and native
wound clock; unknown legacy and movement-only profiles never add wounds. Existing immediate HP-only
path remains available for them. The real stock `CEntityCondition::ConditionHit` invokes its native
`AddWound`/`CWound::AddHit` once for a positive effective FireWound size with the actual immunity and
bone scale. Zero/nonrepresentable sizes do not create an empty durable row. Live readback checks
actual target bone, stock type, unchanged other rows/kinds/order and flag, prior negative/failed
readback prevents overwriting the old durable state. The terminal life path still rolls back to a
confirmed living image. A first enrollment that has not yet written a new confirmed known-wound
snapshot rolls back to its original unknown reservation after a terminal event; automatic legacy
promotion remains forbidden. Confirm a known-wound save before relying on ongoing wound activation
across rollback/rejoin.

The already supported no-wound zone/static/scripted-emission HP paths can preserve a known current
native wound owner without adding another wound. New medkit admission still requires a clear wound
state because actual wound-healing/bleeding boosters are not implemented; an already paid HP-only
restore may continue without mutating wound rows. No stock actor0 hit/death, Lua, particle, bleeding
booster, mutant attack or generic scripted damage activation is implied. Actual Windows native
compilation/playtest is still required; source checks are not retail proof.

## Actual paid medkit treatment for known wound owners

The existing H/self-use request selects one real protected stock medkit, preflights its installed
`SMedicineInfluenceValues` and actual HP/bleeding booster rows, and commits the exact physical item
debit once. Known current durable wound owner may use it even at full HP if actual wounds can heal.
The real stock `ChangeBleeding` calls native `CWound::Incarnation`; `UpdateWounds` removes expired
rows, and exact predicted per-bone/type stock values and the actual complete postdebit bag must agree.
The supported `eBoostHpRestore` and `eBoostBleedingRestore` values affect the actual owner wound tick
via stock `BoostHpRestore`/`BoostBleedingRestore` with independently expiring real local game-time/
stock-factor timers, before `UpdateHealth`. They survive transient ACK absence and changes to held
items, because a paid treatment is not another peer request. These paid local timers are not durable:
save/route is blocked while either is active; a partial/uncertain treatment or retirement with an
active timer cannot replace the previous confirmed durable image. Unknown legacy retains prior HP-only
admission; no implicit known-wound migration. No separate bandage-use command, unsupported timed
medicine influence, global actor0/Lua/UI callback, radiation/psy/armor medkit effects or generic item
use. Actual native Windows build and in-game treatment validation remain outstanding.

## Actual native stationary boar attack

A closed ordinary living host CAI_Boar can choose its original `ACT_ATTACK` / `stand_attack_` variant
for a currently visible hostile guest inside actual stock melee distance, if that guest has a
verified known durable native wound owner and exact current role. This is the original stock stationary
attack path, without entering the protected actor into stock enemy or squad memory. The actual global
stock blend playback and its unique `eAnimationHit` marker own a numeric, incarnation-bound intent;
transient gaps, a changed role, a replaced/restarted clip or an ordinary selected enemy cannot replay
or redirect an earlier managed clip. Marker distance and both stock FOH axes, actual visibility/
occlusion, native root bone and stock hit power/direction are verified before the independent queued
`eHitTypeWound` condition receipt. That receipt uses actual stock AddWound and the same exact
condition/durable life/checkpoint pipeline as FireWound, including terminal precedence and paid
treatment. No synthetic periodic hit, ordinary actor0 `HitEntity` Lua/UI, raw EnemyMan registration,
physical impulse, guest claws overlay, or generic mutant attack types are enabled. Flesh still uses
stock retreat. This is source-only; native retail Windows testing remains required.

## Additional exact original stationary mutant classes

The same actual stock attack marker now supports the exact `CAI_Dog` blind-dog factory class and
`CZombie` (unaltered base `HitEntity` wound semantics, not zombified stalkers or psy-dog subclasses).
Dog requires the current stock Home `at_mid_home` test and an actual original attack decision that
can be established without adding a private actor to global EF/squad memory: zero panic threshold
or more than two living squad members, where both stock danger outcomes select attack. Its special
custom rest clip or controlled state is excluded. Zombie's stock state always selects attack for an
enemy; fake-death and active triple animation or other seized controls are excluded. Both use their
original stationary `ACT_ATTACK` variants, exact marker and private target proofs; species itself is
part of playback identity. No special leap, encirclement prediction, controlled/psy attack or
fake-death logic is replicated. Actual ordinary physical contact now admits their concrete stock
AI bodies under the same restriction type and owner/birth proof, not a second render entity.

Point chase uses actual valid observed guest vertex and stock native run/walk actions (unhit zombie
walks). The original attack rebuild intervals (base 100+20*distance, dog 100+25*distance, zombie
100+50*distance) avoid dereferencing stock EnemyMan. Stock path's 1m attack tolerance replaces the
old generic 3m rest tolerance which could stop melee outside range; zombie retains its original
2.5m threshold. No gameplay speed/prediction fabrication or pointer retention. This is source-only;
retail installed factory assets, animation events, Windows native build and playthrough remain to verify.


Exact `CSnork`, ordinary `CAI_PseudoDog` (`CLSID_AI_DOG_BLACK`, not either psychic dog
class) and `CFracture` can now use that same **real stationary stock attack** marker when their
installed native panic threshold is zero (the original `dwfChooseAction` immediate eWeak return)
and the actual home, morale, controls and normal melee prerequisites permit it. Nonzero panic
decisions require original EF enemy context and are refused, not guessed. The variant is not
eligible while controlled, jumping, using an attack-on-move controller or a special animation;
the snork's pending threaten action is also excluded. The known wounded native target,
global animation event, actual source/birth, current exact geometry/range/facing, complete
health/wound and rollback checks are unchanged. The ordinary original base attack run uses the
actual accepted guest vertex and stock native run action, original rebuild interval and 1m
tolerance, with no private actor in group prediction.

Physical contact additionally admits these three exact ordinary living CSE/native classes and
verified stock AI bodies with the existing collision-only restriction and no generic damage
callbacks, while active jumps/seized/triple controllers are refused. This does not open special
jump attacks, psi attacks, different danger decisions, special corpse actions or the rest of the
original AI FSM; source checks do not prove installed retail configuration or Windows gameplay.
