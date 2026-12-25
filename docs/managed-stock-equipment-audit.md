# Managed stock equipment: native lifecycle audit

The existing personal profile format already represents a PM, its actual
magazine rounds, separate loose ammunition and an active hand logical ID.
Those rows are **not a live stock inventory or slot**. The protected managed
ruck currently admits only the six audited one-use supply classes, with every
native `CInventory`, private CSE child, lifetime and count checked exactly.
Existing supplies-only profiles remain unchanged.

The pinned stock path for an actual PM is `CWeaponPM -> CWeaponPistol ->
CWeaponMagazined -> CWeapon -> CHudItemObject`. The complete stock `Load`
chain initializes the native model, local inventory fields, HUD animation
slot, addon configuration, actual ammo classes and other game resources.
`CWeapon::net_Spawn` additionally invokes the normal object spawn chain,
materializes the stock magazine from its CSE, and initializes addon/light
state. Normal `CInventory::Slot` does more than link a pointer: it invokes
stock owner and item callbacks and enables stock object processing. Normal
activation then invokes HUD/weapon state transitions. Those aren't valid
operations on the currently protected, non-Ready private `CActor`.

A safe equipped PM needs an independently owned private native weapon and
ammo CSE/local object with exact actual local asset/config and magazine
load, a callback-free private stock slot link and its exact inverse, and a
complete combined inventory/slot/ruck/child audit at all managed debit,
pickup, drop, capture, recovery and route boundaries. It also needs distinct
explicit first enrollment of an armed profile, never conversion or a grant
of extra ammunition to earlier supply profiles. The current stock held-model
proof deliberately insists on an actual Ready registered weapon; a separate
private weapon needs its own real native ownership/lifetime proof, not a
relaxation to accept a section ID or a painted pistol mesh.

The flashlight has a similar unresolved native lifecycle. Its actual stock
`CTorch::net_Spawn` binds the real model's torch-definition user data, creates
its normal collision/spawn resources and initializes lights/attachment. Its
stock night-vision and attachment callbacks can touch the singleton actor
context. A new torch is not represented in the existing managed personal
profile. Do not copy the host's torch flag into the guest or create a free
unaccounted item/model to claim native equipment.

No armed starter, arbitrary equipment, fake prop or generic stock weapon
spawn is enabled by this source audit. A verified Windows native build and
actual protected-slot/asset/inventory teardown test is required before
expanding the admitted equipment lifecycle. The independent stock anomaly
condition lane is a concrete supported game-native effect, not a substitute
claim of completed weapon/detector/flashlight mechanics.

## Independent native stamina correction

The existing protected controller already consumes its own actual stock
`ConditionJump` power. Without the ordinary scheduled actor update it never
entered `ConditionWalk`/`ConditionStand`, so continued jumps could exhaust
its native power indefinitely. The new narrow owner phase uses the actual
solved movement flags, carried weight and elapsed stock Level game time of
consecutive verified/acknowledged body steps to invoke only those stock
local power operations. Real local `SetPower` clamps the result; stock
GodMode, time gaps, duplicate steps, missing ownership and pre-admission
intervals do not mint power. No generic `UpdateCondition` or global actor
mutation is introduced. This is native movement-condition progress, not
complete satiety/max-power/radiation, durable stamina or a synchronized
stamina HUD. The actual configured stock Stand/Walk coefficients determine
recovery/consumption, with no invented regeneration constant.
