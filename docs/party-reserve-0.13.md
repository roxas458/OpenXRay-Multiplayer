# Shared Campaign: host supply reserve

The host can right-click an eligible **ordinary bandage, medkit or antirad in the backpack** and mark one physical item for the squad. A grouped cell marks only the visible representative, not its children. If exactly one active quest is tracked in the host journal, a second menu action marks the item for that quest. Right-click again to remove the mark. When the game cannot verify an ordinary, owned, native consumable (including a quest, script-bound, named or upgraded instance) it offers neither action.

Host and guests can press **Left Alt + U** in the game view or the native PDA to see counts by item type for squad and task reservations. There are at most 32 marked instances. A later guest gets the current host totals, not a local copy. The count is items, not remaining uses. A native drop, sale, consumption, ownership loss, condition change or changed remaining uses invalidates the mark. Reacquiring a dropped item does not restore its previous mark.

Marks are annotations in an optional chunk of the same host save, bound to the complete shared campaign manifest. After load, only entries matching eligible objects actually in the restored host backpack are retained. The feature never grants, removes, moves, consumes or creates items; only the real game's quest scripts determine whether an item is actually available. Free Play does not publish this view. This is not a two-inventory trading system.

## Two-window Windows check

1. Join the same Shared Campaign from two separate retail CoP 1.6.02 copies. Open the host's backpack; right-click an ordinary medkit, choose the squad reserve. Press Left Alt + U in each game window and compare counts.
2. Save on the host. Drop the marked item, then pick it up. Both windows should lose the count, and neither player should gain a duplicate. Reload the save: the returned physical medkit can carry its original mark.
3. Try a scripted/quest item and try the same controls in Free Play: there must be no campaign reservation action. Have a guest rejoin and compare the latest counts.

Automated coverage: `party_reserve_tests` exercises the ledger, wire and save boundaries; `reserve_process` uses four separate ENet processes incl. late join; `oxrmp_check_party_reserve` uses pinned xrCore buffers and its actual compression functions. A synthetic inventory lookup in that last test is not a retail playthrough.
