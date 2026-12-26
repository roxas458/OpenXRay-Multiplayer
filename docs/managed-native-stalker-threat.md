# Managed guest: native stalker threat and stock shot path

This matched full-engine development fixture extends the existing real relation and head-sight observation, not the general stock enemy-manager registry. A private managed CActor is still never added to enemy memory, squad memory, normal spatial/NET lookup or Lua's story actor. The guest profile/community/rank/reputation must match the verified actual native seed (`managed_relation::source/matches`). The ordinary host NPC must be in the actual native `CStalkerActionNoALife` idle action, free mental state, no selected ordinary enemy, no script control, trade, talk or wounded state. Both local CSE and stock object ownership are verified, and the current original CForm/eye/FOV and ordinary world obstruction determine real sight.

The supported first subset is an exact actual host-owned stock native `CWeaponPM`, `CWeaponFORT` or `CWeaponHPSA` with its corresponding pinned factory class and `CSE_ALifeItemWeaponMagazined` child. The stock native inventory's best weapon, CSE owner, ordinary object's current map row, parent ID, section and current living NPC incarnation must agree. The handler is not given a private enemy pointer: the actual original `CObjectHandler::set_goal` requests `eObjectActionAimReady1` (raise/preparation) or `eObjectActionFire1` (one stock shot only, when the actual current stock fire ray intersects the guest's real skeleton and no closer ordinary obstruction). Stock `CObjectActionFire` retains its existing member-safety check; its two genuine `CMD_START` call sites require a fresh exact proof for the marked idle action. The existing per-NPC MT object handler stays unchanged for ordinary NPCs; only a marked native threat action schedules its real stock handler on the owner thread. A queued worker without a role hint is denied, without accessing the private Registry.

The native `CWeaponMagazined::state_Fire` shot loop is the final authority: an actual weapon-local nonserialized permit stores the managed guest birth/epoch, current ordinary source incarnation, NPC/weapon IDs and issue time. Immediately **before** its stock shot counter, `OnShot`, sound, ammunition and `FireTrace`, reborrow the actual guest with current body proof and recheck the *same* original ray used by stock `FireTrace` below (current ray or original stored initial direction). Stale/disconnected/occluded/changed native targets or ownership cancel the real pending shot and transition the weapon through stock idle. An ordinary unmarked shot follows stock code. Actual accepted shots still use the original stock animation/ammo/projectile path and existing managed-projectile native collision/condition receipt; this module neither produces a synthetic projectile nor applies damage itself. Native fire mode, dispersion, hit probability and stock obstruction can still cause misses.

The marker is retired after real idle, ownership attachment, native destruction or a rejected pending shot; a marker is not a network token. Ordinary stock enemy planning resumes unchanged when its idle action exits. This is a closed early native combat subset, not arbitrary NPC weapons, mutants' selected-enemy attacks, grenades, scripted AI, navigation pursuit, generalized enemy memory or proven retail gameplay. It requires the user's matched manual Windows build and in-game acceptance. Source verification only; no build/CI launched.

## Additional exact native magazine-owner classes

The original narrow NPC stock action now also accepts the exact direct
native `CWeaponWalther`, `CWeaponUSP45`, `CWeaponLR300`, `CWeaponVal` and
`CWeaponVintorez` classes when their actual native factory IDs and the
exact original `CSE_ALifeItemWeaponMagazined` child agree. The pinned
implementations all inherit the already checked stock magazine fire loop;
no extra weapon simulation, generic class admission, or registered
private enemy is introduced. Launcher-capable and other special weapon
classes, script-factory aliases and unproven add-on modes remain outside
this lane.

Before physical stock trigger admission, the owner CSE must retain the
same single actual child, the active native inventory slot must match
the weapon's actual place and inventory, and its real nonempty loaded
magazine must agree with the elapsed stock count and current installed
cartridge section/material. Only the ordinary supported single-projectile
native cartridge path is admitted; unsupported stock projectile flags
are denied. All earlier exact guest body, stock perception/ray, real
squad-member safety and CSE/current owner checks still apply.

Each real stock managed trigger is now spent immediately before the
original stock misfire/shot-loop mutation. A duplicate CMD_START cannot
replace or refresh the outstanding marker; the same already-spent
trigger cannot authorize another magazine-loop round. This preserves
the existing one-stock-trigger scope even for the additional ordinary
native magazine classes. The stock misfire still decides whether the
one authorized trigger actually fires. Scope retirement follows the
real idle/ownership/destruction path. Native ordinary unmarked NPC
actions and the existing actual guest projectile/condition receipt
remain unchanged.

The read-only pinned source regression
`tests/check_managed_native_npc_magazine.py` checks the real inherited
factory/classes, active slot/CSE custody and stock loop ordering. For
manual matched Windows/GOG acceptance, test actual ordinary direct
native NPC weapons during the existing hostile idle observation,
both unobstructed and blocked, while changing owner/active item or
disconnecting the managed guest. Verify original ammo/shot animation
and actual private-body effects only when the exact original native
collision receiver confirms them. No claim is made for all original
stock AI, all equipped weapons, arbitrary consecutive automatic action,
or retail campaign validation.

## Original stalker factory-alias head-only reaction

The actual pinned spawner also recognizes the common original stalker
factory alias `AI_STL_S`. Its native server object can be a
script-derived `CSE_ALifeHumanStalker`, so the direct mutation/weapon
class check deliberately cannot admit it. The original
`CSightAction::execute_cover` head-only stock pass now admits this alias
only when the real client C++ object is exactly `CAI_Stalker`, its native
current CSE and global ALife object registry match, and its actual
current scene birth agrees with the complete canonical census. It must
be visible, alive, ordinary free-idle with no animation movement
controller, scripted control, conversation or selected ordinary enemy.
The primary story actor already visible in its actual stock visual
memory has priority. The same canonical source is reborrowed after
visiting the live private guest before supplying the stock head-look
point.

The actual independent guest's existing native relation, stock eye/FOV
and world obstruction checks still provide that point. Nothing invokes
a script callback, registers a protected NPC enemy/squad link, changes
the stock body/torso or weapon goal, or authorizes alias projectile or
damage mutation. The direct exact stock factory gate remains unchanged
for weapon, combat and other native ownership providers. Original
AI_STL_S support here is specifically the real stock head-only sight
reaction, not full NPC combat or original script side-effect support.
The new pinned source check `tests/check_managed_stalker_alias_sight.py`
verifies this narrow admission and reborrow; native runtime/manual
two-copy Windows acceptance is still required.
