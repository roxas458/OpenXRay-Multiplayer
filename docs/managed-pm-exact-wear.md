# Exact private PM wear persistence (V4 foundation)

Original in-game stock wear can change by less than one displayed permille.
Quantized item metadata alone is not enough to restore an exact managed
weapon after disconnect, an ordinary common save or party rollback. The
private item format now optionally retains the exact native IEEE754 binary32
condition alongside the existing 0..1000 UI projection. A native provider
must prove the actual item, hold/ruck ownership, stock condition and CSE
mirror independently. The stored word is never an action permission.

## Local format

V1, V2 and V3 bytes are unchanged when no exact PM word is known. A missing
word stays unknown; legacy restoration materializes the original permille
float but does not silently certify the old value as exact. Both current
first-start recipes remain unchanged. V4 contains known currency and at least
one exact PM condition. Header byte 7 is a wound-presence flag (0 or 1) only
for V4. After the original item rows comes a count byte and strictly ordered
pairs of personal logical row ID (`u16`) and native condition word (`u32`),
followed by the existing wound section if present, then the original checksum.
The row IDs identify the existing local profile items, not stock network IDs.
The decoder rejects empty/unknown IDs, duplicate or out-of-order extension
rows, non-PM entries, nonfinite/negative (including negative zero) or >1.0
words, and a word inconsistent with the original float-times-1000 rounded
projection. Known exact zero is distinct from unknown.

The immutable common-group outer format stays the same and keeps a bounded
expanded per-member record length. Old immutable groups remain exactly
readable. A new individual revision, shared group or audited reconnect
cannot silently drop already-known precision for the same retained item.
Explicitly loading an older immutable group may restore its older condition,
including unknown precision, but never invents a second starting weapon.

## R/T/Y and recovery regression scope

Actual stock refill and idle hand/holster operations already independently
prove their owner and complete actual native inventory state. Their value
projections preserve exact condition and every unrelated row, maintain the
loaded+loose cartridge count, and never grant equipment. The regression
source covers exact wear surviving R/T/Y, transient disconnect/rejoin,
conflicting same-world save bytes, immutable old/new group selection and
returning in the previously chosen first-armed mode without starter replay.
Within the current closed same-live ownership window, custody also rejects
replacement/loss of an already-owned PM, a revived/replaced box, increased
loaded+loose cartridges or improved condition. A transient reconnect uses
the last audited state as its bound, not an earlier exported starter. An
actual common checkpoint load starts a new Handoff and can intentionally
restore the exact older group. Future native acquisition, repair, unloading
and transfer require a typed native ownership receipt to extend this policy.
V4 also coexists with known or unknown wounds. No native firing or wound
activation is added by this codec; real Windows compilation and two-copy
playtests are separate requirements.

The native reconciliation prerequisite now verifies one actual stock magazine
pop and exact wear, preserving the remaining native cartridges. It updates
only the actual CSE mirror and durable row on an already-proven stock result;
no client command calls this provider yet. The detached stock projectile
source has a bounded first-trajectory-segment readback for an exact live
canonical host NPC. It is not a world shot or target damage receipt. The
ordinary NPC `eHit` path requires a spawned attacker Lua object, while the
protected guest intentionally has no such global registration. Ordinary
stock killer IDs also persist to ALife. A dedicated target condition and death
receiver with stable guest identity is required before actual guest damage
and ammunition spending can be enabled; substituting the host actor would
misattribute campaign consequences.
