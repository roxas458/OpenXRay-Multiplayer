# OXRMP 0.11: private item offers, not physical transfers

The game can negotiate a **specific** nearby backpack item and remember the
agreement inside a participant's save if that endpoint observed the final
consent and subsequently saved. It does **not** remove,
spawn or move that item. “Both players agreed” does not mean “delivered.”

**Two-copy Windows playtest** (CoP 1.6.02, matching builds): in each PowerShell
set `$env:OXRMP_TRANSFER_PREVIEW="1"` before launching that copy. Stand within
3 metres of one another. Right-click a single ordinary bandage, medkit or
antirad in your backpack, then select **Offer to P… (consent only)**; there is
one labeled row per fresh nearby player. Russian labels are supported.
At the prompt the recipient opens inventory and presses **left Ctrl+Y** to
agree or **left Ctrl+N** to decline, within 12 seconds. The sender rechecks the
same item in their own live backpack (exact condition bits and remaining uses).
Going out of range, an item being used/dropped, no consent or a disconnect
must leave both inventories unchanged. An uninterested third player receives
no offer or reply.

The opt-in native writer saves up to 16 local consent receipts in an optional
bounded root chunk inside the normal compressed ALife save stream, together
with the ordinary inventory state. It is not a standalone external “grant
file”. Vanilla readers continue to address their named chunks. Loading resets
in-flight offers, never grants or consumes an item. Receipts from older,
truncated, unknown or mismatched checkpoints cannot authorize replay.
A checkpoint fingerprint identifies content, not a player or entitlement.

**What is still missing:** a host-issued persistent physical instance identity
shared across both retail inventories, proof that external game scripts do not
own/refer to the item, a recoverable authoritative escrow and debit/credit
markers committed with both native inventories. A player can restore an older
save on only one computer. Consent (even saved consent) proves neither debit
nor delivery. The recovery classifier *quarantines*, rather than compensating,
a receiver-only insertion, a sender-only debit or a save rollback. No physical
mutation path is present in this build. Scripted, quest, story, equipped,
stacked, specially named, unknown or upgraded candidates are not offered. The
local check requires the pinned ALife runtime-generated section/instance name;
a matching name is still not proof against an external script reference.
