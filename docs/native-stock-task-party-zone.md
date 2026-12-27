# Original dynamic CoP task reach predicates

The original `CGeneralTask:check_task` in `task_objects.script` drives native
`CGameTask` roots indirectly through the ordinary `task_manager.task_complete`
/ `task_manager.task_fail` callbacks. Stock reach conditions inspect the
story actor only. This lane preserves the original manager, task definition,
condition order, completion/failure callbacks, map location, PDA and journal.

Two exact original `condlist_0` entries from the owner-mounted CoP configs are
supported: `zat_a2_reach_base` in Zaton and `zat_b207_depot_reward_task` in
Jupiter. In both, the actual parsed positive `actor_in_zone` condition is the
entire condition list for that row; neither task has direct item/money rewards.
The depot task's stock `on_complete` still runs normally. An ordinary host
success is unchanged. If that exact native stock test yielded no result, a
current admitted guest standing inside the same original native restrictor can
satisfy that positive condition. The original task manager then completes the
real canonical task itself, once. There is no separate guest quest or fake
info portion. The canonical journal already distributes the real stock state.

The compatibility adapter verifies the exact privately supplied
`task_objects.script` (12,607 bytes, SHA-1
`a58d9b40de8c0d6dbcd71a359557671df1554b3b`), original manager, condition parser,
condition/utility scripts and complete referenced task configuration files
using mounted VFS identity, byte length, hash and independent fingerprint. It
inserts only the project's narrow fallback into the effective in-memory
source after original line 224. No retail file or source body is distributed.
Runtime checks require the actual parsed condition and empty reward lists, the
native original task manager's synchronous root update scope, exact original
Lua call sites, the real actor-zero ALife task row and original stock callback
names. The actual zone from the original registry is separately matched to the
current native `CSpaceRestrictor`, stock CSE, correct name and full shape.

Only the complete live verified controlled-party cohort can provide a positive
answer, by the exact original `inside(position)` sphere test against each
member's current solved native position. Unknown/partial/stale sources, nested
callbacks, standalone or frontend task managers, other tasks and arbitrary
script calls cannot satisfy the fallback. No task or inventory operation is
exposed to the peer. Neither the host actor nor `db.actor` is replaced.

This is source-only development. Windows native compilation and retail
cooperative runtime tests are still required. Other dynamic predicates,
quest items, generic `CGeneralTask:give_reward` attribution, commerce, and the
full original campaign are not established by this lane. In particular,
original asynchronous task rewards that still refer to the global story actor
need separate exact per-member settlement rather than unrestricted Lua
substitution.
