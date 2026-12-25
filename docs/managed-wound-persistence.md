# Exact private wound persistence (schema foundation only)

The shared world save remains the actual host's stock CoP save. Private
member state is independently stored in the existing immutable common group.
No peer request, wire field or profile number is permission to create a
wound, heal an actor, or change the stock condition.

## Backward-compatible local profile bytes

- **V1:** previous format with unknown money; no wound observation.
- **V2:** previous format with known currency; no wound observation.
- **V3:** known currency and an explicitly present wound snapshot, including
  a verified empty list if that is what the eventual actual native provider
  observes. The existing V1/V2 writer output remains unchanged for unknown
  wounds. Neither old format is upgraded to an implicitly healthy actor.

The V3 extension appears after the existing item rows, before the original
checksum: one row-count byte (0..64), one bleeding byte (0 or 1), then one
bone byte and twelve little-endian binary32 words per ordered wound. Each
bone is unique and below 64; each size word is a canonical, finite,
nonnegative value at most 10.0, with at least one positive entry per row.
The bit values preserve tiny wounds without stock save q8 rounding. The
observed bleeding flag is retained independently, and order is never sorted
or merged because stock floating-point accumulation uses original order.

The local parser checks the count, exact byte length, checksum, actual
binding and per-row semantics. V3 cannot be represented without known
currency. The outer immutable common-group format is unchanged and supports
mixed V1/V2/V3 members, with bounded expanded record size below its `u16`
length field. An ordinary individual revision update or checkpoint write may
not remove a known wound value from the current individual profile record.
Older immutable groups remain exactly readable, including their explicitly
unknown status. Native custody likewise
refuses losing a known wound observation in a later capture.

## Native integration remains a separate gate

The new codec does **not** make a legacy group wound-aware. The existing
first-start recipes remain unknown (unchanged); an exact historical group
is not silently re-armed with a fabricated clean condition. A legacy
logical-only resident book cannot restore a known wound group. The actual
native protected actor must separately prove the correct rig/bones, genuine
stock condition and wound objects, exact lifetime, readback, initialization,
clock progression, healing/death and capture/restore, with an explicit safe
policy for old unknown snapshots before enabling any new wound gameplay.

Added portable regression sources cover original bytes, known-empty versus
unknown, exact order and binary32 words, malformed semantic/checksum/length
cases, maximum rows, mixed immutable groups, and refusal to downgrade known
condition. Source-only checks cover the actual codec and custody seams;
Windows compilation and real two-copy gameplay remain required.
