# Which actor actually completed a party quest?

In Shared Campaign, an already-admitted guest can request a currently offered
answer in the host's supported native NPC conversation. The existing range,
LOS, same-level, unique NPC, phrase precondition and one-time host claim are
unchanged. The host can also click a supported answer directly. The original
stock action executes **once on the host's single CoP actor**. No guest grants
a task, evaluates its scripts, spends an item or awards a reward locally.

Immediately before and after the stock callback the host now reads the actual
ALife CGameTaskRegistry for owner 0 (the owner used by CGameTaskManager). Both
samples must refer to the same actor, registry, world GUID pair, transport
epoch, level, campaign journal generation, requester and approved phrase.
Only complete validated books are eligible. A newly active root or one
unambiguous active-to-completed/failed root can produce a notification. A
missing/replaced/ambiguous task, recursive window, stale or partial view
cannot. No one infers a successful turn-in just because a reply was spoken.
The complete post-action journal must be published/verified before the quest
card, without waiting for the normal PDA refresh. Journal reception remains
atomic: the guest replaces the old edition only after receiving the new one.

This is host-campaign progress shared by all players, not private actor
inventories or per-player rewards. Current CoP scripts consult the canonical
host actor; a guest-only quest item cannot satisfy a stock turn-in, and this
adapter doesn't relax the host/NPC interaction requirements. Script changes
that occur asynchronously after the dialogue still appear via the ordinary
host journal feed, without attributing them to a particular click.

Checks: `stock_quest_witness` (portable); `shared_quest_three_process`
(real ENet processes and native talk/claim path, fixture gameplay data);
`shared_quest_late_journal` (fourth same-world process starts its connection
only after turn-in and sees the completed task without executing a reward);
`oxrmp_check_stock_quest_witness` (Linux pinned xrGame task registry,
objectives and serialization, synthetic test task, no installed retail data).
