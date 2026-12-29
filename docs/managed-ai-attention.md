# Managed companion: stock free-idle hostile sight reaction

This matched contact-development engine stage permits one narrowly scoped, real NPC head-sight effect without opening a general stock attack, target, script or memory API.

* A live owner frame obtains the exact independent protected companion, its current solved native body and acknowledged **motion-only** role. It verifies installed faction/profile/rank/reputation through the same actual native CharacterInfo source used by the typed stock quest path. The short owner-thread hint contains no guest or NPC pointer; an AI worker on another thread has no hint. Every actual sight call synchronously re-borrows the exact current role and checks it after the read.
* Only an actual host-registry live stalker whose native planner is currently the original `CStalkerALifePlanner` / `CStalkerActionNoALife` action, free mental state, no selected enemy, no script control, no wounds and no talk or trade can react. The actual `tfGetRelationType` with the admitted guest must be hostile, with a hostile installed community relation and no non-neutral historical personal/per-character goodwill for the private ID. This is not a relation to `g_actor` substituted for the guest.
* The current stock eye matrix and FOV/range (conservatively limited to 24m) screen the actual native guest model center. An exact native `CCF_Skeleton::_RayQuery` must intersect that guest, and the stock level object-space ray must find no static/dynamic/obstacle blocker before the intersection. No nearest-player, guessed sight, packet coordinate, or through-wall fallback.
* The stock `CSightAction::execute_cover` still performs its existing cover/body action first. Only the free head-only action can apply `SetPointLookAngles` to the verified surface point for this sight pass. No AI target or guest object is retained by sight, enemy memory, squad memory, global spatial list or Lua. On any denial, disconnect, world fence, new stock enemy or expiry, stock cover behavior remains unchanged on the next pass.

This is actual native hostile attention, **not** shooting, hit routing, damage, mutant attacks or full behavior. General stock FeelVision/enemy enrollment is deliberately not opened: enemy/visual managers can invoke arbitrary game script callbacks and retain an unregistered protected actor in squad/planner state; ordinary `net_Relcase` can also execute scriptBinder callbacks. Engine compilation and retail Windows play remain acceptance gates. The user runs Windows builds.

### Original online AI scheduler with a party

Coming online in A-Life does not decide how often an NPC thinks. In the
pinned engine, a non-sniper stalker or ordinary mutant inherits a schedule
interval based on distance to the host camera. When a guest explores a
different part of the current level, an NPC standing next to the guest
could therefore stay on the distant-camera tick interval.

The native host now also considers the nearest of up to three acknowledged
guest bodies for that distance term, but only for a living, online scene
creature matched to its actual stock CSE, world and spawn. The scheduler
still owns the min/max intervals, per-frame budget, queue and call to the
original AI; stock sniper scheduling remains unchanged. Worker threads,
solo play, stale or revoked observations, load/travel and unrelated objects
retain their original rate. This changes neither enemy selection nor
network packet frequency. Source checks cover patch composition and
fallbacks; cadence and CPU cost with four Windows clients are unmeasured.
