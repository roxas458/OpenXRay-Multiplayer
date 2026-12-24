# Which actor does a CoP quest condition use?

**Not a gameplay switch.** This is a local, read-only host diagnostic for a future participant-owned turn-in. It neither consumes a medkit nor advances a task or awards a reward. It does not change the existing Shared Campaign path that runs the validated conversation on the host story actor.

At OpenXRay `e9730130`:

| Stock entry point | Authority |
|---|---|
| `CScriptGameObject::GetObjectByName` (`script_game_object3.cpp`) | The supplied object's inventory owner. `CInventory::GetItemFromInventory` returns the **first** matching section; this alone proves neither uniqueness nor who owns the item on the server. |
| `CDialogScriptHelper::CheckInfo/TransferInfo` (`PhraseScript.cpp`) | Uses global `Actor()` for info reads/writes, **not** the inventory owner passed as argument. |
| Dialogue Lua preconditions, actions and dynamic text (`PhraseScript.cpp`, `PhraseDialog.cpp`) | The engine passes speaker objects, but callbacks may access globals, execute additional callbacks, or change story state. A read-only probe must not run them. |
| `CScriptGameObject::GiveTaskToActor/SetGameTaskState` (`script_game_object_inventory_owner.cpp`) | Routes through the level's single task manager. Calling the receiver method on a companion does not create a participant-specific quest owner. |

The apparent C++-only alternative is not participant-owned either: `CActor::AddGameTask` in `actor_communication.cpp` grants every task in a `CInfoPortion` through `Level().GameTaskManager()` without passing its actor or inventory. `GametaskManager.cpp` initializes that registry with actor ID `0`. Even objectives using only info portions read/write global `Actor()` in `GameTask.cpp`; the task-state callback goes to that global actor as well. This entry point does not spend a participant item, and is not a safe independent turn-in for a guest.

On the host game thread, `quest_actor_condition::inspect` inspects the actual local dialogue graph and specified node, including both dynamic-text mechanisms, without evaluating conditions or displaying text. It reuses the native participant/peer/profile/actor/NPC contact and ordinary-medkit inventory validation. It additionally rejects even a single child ID repeated within or across the host story and participant's server-side ownership lists. Unknown, missing, one and multiple eligible items remain distinct outcomes; unknown graph nodes are not treated as safe. These observations cannot be used as permission to execute a stock task. No peer supplies a Lua expression, item count, item ID, or substitute actor. No host item is moved.

The native Linux fixture exercises stock dialogue helpers, loads a `<script_text>` phrase through the stock XML loader, checks graph membership, and inspects two detached server actor objects and a real server-side medkit, including overlapping child ID rejection. This is **not** a spawned client actor, retail quest, network join or payout. A live admitted participant, native actor ownership, and an isolated idempotent native debit/reward transaction remain necessary for new participant-backed gameplay.

## Direct Lua actor dependencies actually checked

The pinned engine ships an overridden [`xr_logic.script`](https://github.com/OpenXRay/xray-16/blob/e973013044fd9afcfa4eb214a811988d14b71a0d/res/gamedata/scripts/xr_logic.script). The following are observations about that exact file, not a catalog of every original GOG quest:

- `xr_logic.see_actor(npc)` asks whether the NPC sees `db.actor`. `try_switch_to_another_section` uses that helper for visible-distance conditions, even when it receives another actor. Its nonvisible-distance branch measures the supplied actor.
- `xr_logic.initialize_obj` uses `db.actor` as the target when the logic config supplies an initial relation.
- `xr_logic.pick_section_from_condlist` explicitly rejects an absent `db.actor` before applying an info/effect entry. A positive control shows that its `give_info_portion` call can still target the passed actor. It also resolves condition/effect names dynamically. This is not a read-only item predicate.
- The pinned Zaton `zat_b14_stalker_1.ltx` references `actor_has_item(af_quest_b14_twisted)`, but the corresponding retail `xr_conditions.script` body does **not** ship with this checkout. We neither guessed its receiver nor reimplemented it as a medkit predicate. The original Jupiter payment callback bodies also are not present.

`oxrmp_check_stock_lua_actor_context` runs the pinned file under the engine's own xrLuaJIT with two distinct test references and no Lua OS, package or filesystem functions. No production script/database actor is replaced.

For a **new host-authored C++ rule only**, `dispatch_native(Query, ...)` supports `at_giver` and `one_personal_medkit`. It validates the current native member and giver anew, and rejects an unknown query/intent before probing. Ownership must be disjoint; missing or duplicate eligible medkits fail the exactly-one predicate. No valid contact, lease, or coherent inventory returns **unavailable**, not permission to run a fallback. No Lua/XML spelling maps to these operations, neither executes a reward, and neither opens admission. These are native conditions, not substitute actions for existing campaign scripts.
