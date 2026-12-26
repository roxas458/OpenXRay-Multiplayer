# Managed guest: native monster relation and point-only threat response

The host's protected CActor intentionally never enters stock `CEntityAlive::Load` or `CEntity::net_Spawn`. The pinned monster community constructor leaves `index=-1`, and the ordinary story entity's team/squad/group are normally assigned during `net_Spawn`. The original `CMonsterEnemyManager::is_enemy` reads those native team fields and `CEntityAlive::tfGetRelationType` indexes the monster species relation table. Simply inserting the protected actor into mutant AI memory would therefore be wrong and potentially crash.

On the exact native protected host actor's successful private attachment, initialize its own local monster species from the actual registered CSE's installed section `species` and an already loaded unambiguous species index. Copy that CSE's own team/squad/group scalars, matching stock entity initialization, without calling `ChangeTeam`, registering a stock seniority member, invoking script or replacing actor0. Unknown/missing/conflicting species fails closed for this reaction, not for movement.

The first independent behavior uses two ordinary online host-registered creature classes only, whose existing native physics bodies already participate in the scoped contact path: actual `CAI_Boar` and `CAI_Flesh` with matching closed factory CLSID and CSE. A live current managed role, verified species/team seed, actual stock `EnemyMan.is_enemy` *query*, CForm intersection through actual eyes/FOV, clear ordinary world ray, current exact solved role and an accessible native level vertex are required. No private actor pointer is saved in stock memory; only the real point and graph vertex are consumed synchronously.

At the real `CBaseMonster::update_fsm` point, keep the stock `StateMan->update()` and recheck the managed target afterwards, only in narrow ordinary rest states without ordinary enemy, hit, other heard event, control or script priority. The boar physically approaches the observed node through the original native `set_target_point`/path builder and real run action, then stops at actual configured melee start distance, turns through the native direction controller and uses original aggressive sound. The flesh uses the original stock panic-run controls (`set_retreat_from_point`, acceleration, movement and panic sound) to move away from the verified hostile point. This is the first limited targetless cooperative threat policy, not a claim that the full original enemy FSM selects a protected guest. When the witness disappears, retire the previous point-only state and allow the ordinary state manager to restore its own path; do not overwrite new script/controlled state. Reinitialization/destruction clears local ownership.

No mutant wound receipt is emitted. The stock `CControlAnimationBase::check_hit` synchronously chooses `EnemyMan.get_enemy()` and uses `SAAParam`; `CBaseMonster::HitEntity` produces a stock `eHitTypeWound`, whose wound/bleeding/persistence and actor-specific callbacks are not yet supported for the private guest. No artificial damage or target insertion is substituted. Mutant combat to completion and practical Windows gameplay are unverified. Only source composition was checked; no build/CI run.

## Generic conservative native hostile observation

The host's existing stalker and supported mutant reactions now use the
actual `CCustomMonster::update_range_fov` / `CAI_Stalker` optic adjustment,
the currently enabled native visual-memory min/max ranges, and the stock
linear angular range falloff. Fog and far-plane changes therefore affect
this real direct observation. All reactions first match the most recently
complete host NPC census against the actual native object/CSE spawn birth;
reused native numbers or incomplete spawn/death/despawn transitions cannot
sustain another incarnation's action. The private actor is intersected with
its actual current owned visible-bone skeleton CForm and the ordinary world
must have no closer obstruction. No ordinary target is registered and no
stock Lua visibility evaluator or memory/lighting/velocity history is called
with the private actor. This direct bounded observation remains stricter
than a complete implementation of the original perception memory.

Other exact ordinary online host-registered stock CBaseMonster types, and
supported types whose current attack decision cannot be admitted, can now
notice a hostile guest without any synthetic attack. After the original
`StateMan->update()`, only an already selected stationary `ACT_STAND_IDLE`
rest/look action (not walking, special animation, controller or ordinary
selected enemy) may use the validated guest point for the original
`CControlDirectionBase::face_target` direction controller. This is the same
point command used by stock `CStateMonsterLookToPoint`; it alters native
heading, not a remote visual marker or network pose. The rest action,
ordinary path, sound, state, squad and enemy memories remain unchanged.
The provider runs only on the exact active acknowledged host role and direct
stock factory mutation proof; script-factory census aliases still do not
become mutation authorities. Out-of-view, obstructed, unavailable or changed
roles cease supplying a point immediately. This fallback does not authorize
new chase, mutant special abilities, damage, death or general stock
EnemyMan selection; those remain limited to the independently verified
native attack lanes above. Source-level regression only; Windows build and
retail gameplay remain manual acceptance.
