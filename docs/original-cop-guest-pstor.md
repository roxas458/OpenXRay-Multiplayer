# Original CoP: guest survival counter persistence

On a genuinely new managed enrollment, the matching installed CoP original
scripts enable an independent Lua persistent counter for that guest. The
private per-role Lua state uses the original installed `xr_logic` type, store
and retrieve functions, a private `db.storage` table keyed by the actual
protected actor's native ID, and no global story actor, libraries or other game
callbacks. Reads of the initially absent key return the stock default zero.
Positive values and known zero in a verified V8 save must restore through the
same stock store/retrieve functions and match full host inventory custody
before the guest is admitted. Raw retail source is not shipped.

The host does not import its own achievement. Returning V1–V7 characters and
older V8 characters without Lua counter knowledge do not gain it by joining.
An unknown script set can still use the existing info-only lane for a new
character; it cannot downgrade a known counter during restore.
The marked achievement flag remains durable. The `anabiotic_in_process`
flag is a transient original two-stage callback; the first callback may
advance shared time and the second clears the flag. V8 still decodes such
historic rows losslessly, but managed admission, checkpoint and travel reject
them until there is an actual per-owner continuation. No saved row is erased
or made into indefinite immunity. This change alone does not consume
anabiotic, increase the counter, award an achievement, give immunity, or
establish that a final emission/campaign works.

## Acceptance by the developer on Windows

1. With the matching original scripts mounted, enroll a new guest. Save the
   group, reconnect, then load the checkpoint. Verify the V8 guest survival
   counter remains known zero and the story actor's own counter is unchanged.
2. Repeat a return with an older flag-only V8 group: its counter must stay
   unknown. A known counter from a validated group must not be silently erased
   if installed scripts no longer match. Use copies for these tests.
3. No host/client builds, CTest or game launches are performed by source checks.
