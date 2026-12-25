# Managed companion: stock NPC projectile intersection

This matched native contact fixture takes a narrow real host-side game path.
It does not add a scripted attack, new AI target, proxy damage or an ordinary
stock-ready second actor. It only considers an existing stock NPC weapon
projectile already created by `CBulletManager::AddBullet`.

* A primary-thread birth snapshot binds the actual living host stalker, its
  existing census incarnation, its actual held `CWeapon`, owning server CSE,
  native ALife/Level registration and scene/transport epoch. A monotonic stock
  `net_Destroy` counter conservatively invalidates every old candidate on any
  object destruction, including potential numeric/address reuse. Ordinary
  bullets continue even when evidence is unavailable.
* `CLevel` refreshes the exact currently acknowledged managed native body after
  actual solver update. The protected actor's own `CCF_Skeleton` refreshes its
  stock world-space bone collision cache on that same frame; nothing enters
  the ordinary spatial database. No raw target pointer is retained across the
  game loop. `CommitRenderSet` uses the ordinary synchronous stock bullet
  workload only while this verified native owner-frame is active. Without it,
  stock MT/ordinary SP behavior is unchanged.
* In the existing `trajectory_check_error` segment, the real CForm provides a
  bone intersection. The original unculled stock `CObjectSpace::RayQuery`
  independently refuses any nearer/equal static or dynamic blocker (even if
  ordinary probability would ignore it), with only the stock short-range
  initial sender exception. Unproven intersections follow the untouched stock
  trace. Readiness is independently verified by the managed HP owner.
* The exact target is reborrowed for the existing stock `test_callback`,
  trajectory-time `update_bullet`, and original `ObjectHit`. These run on a
  reversible stock bullet copy, preserving the actual native bone material,
  received power, pre-impact direction and armor-piercing value. Nothing is
  fabricated. The accepted receipt is numeric and consumed once per projectile;
  only then does the real stock projectile adopt the trial's resulting motion.
  No private target is stored in deferred `_event::R.O`, and no generic
  `GE_HIT`, Lua, singleton `Actor().Hit/Die`, or new damage RPC is used.
* The separate managed native HP owner rechecks source/target and stages the
  receipt for the next exact solver/life edge, before checkpoint publication.
  The projectile path requires that real receipt. A refused/ineligible event
  falls through to the original stock trace. An accepted receipt never retries.

Scope is deliberately limited to living stock NPCs with a known held weapon,
actual current admitted companion, ordinary fire-wound projectile, exact bone
and material and supported HP configuration. No grenades, knives, world zones,
custom damage callbacks, broad AI targeting or arbitrary inventory/armour.
Synchronous workload is scoped to an exact admitted frame, not a global config
mutation. The broad destruction fence is conservative and may reduce supported
hits during object streaming; it prevents falsely assigning recycled source IDs.
The ordinary MT path runs when no eligible companion exists. Runtime performance,
retail GOG/DirectX behavior, true companion collision/hit and rollback require
Windows compilation and real two-copy playtesting; source checks are not that.

Source regression: `python3 tests/check_managed_projectile_source.py [path-to-pinned-openxray]`.
It checks exact pinned contexts and generated native source without performing a
build or modifying the engine checkout.
