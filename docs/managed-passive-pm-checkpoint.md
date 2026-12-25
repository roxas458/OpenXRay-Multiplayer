# Managed passive PM: exact durable checkpoint compatibility

The existing personal profile codec and immutable common-group format already
record local row ID, kind, condition, count and loaded rounds. There is no
codec change, no new wire field and no automatic new weapon/loose ammunition
starter kit. A future admitted game item can only reach the native managed
group through the trusted actual stock custody provider or the exact prior
sealed group for those stock save bytes.

The managed checkpoint predicate now permits at most one passive PM row
(count one), within the existing personal condition/rounds bounds. The row
counts towards the same 64 native item units. The hand, outfit and detector
remain zero. One optional passive 9x18 ammo row represents a single actual
stock box holding 1..64 cartridges, pristine condition, zero loaded rounds. Its
physical unit cost is one, not the cartridge count. The native provider must
independently verify the real box capacity and exact cartridge state; this
checkpoint validator does not create or admit a stock object. Unknown money,
dead health, a second PM or box, invalid condition/rounds or excessive units still
reject a managed checkpoint. The default first managed starter remains the
same three ordinary supply rows; the first-enrollment receipt still requires
that exact starter.

The same durable predicate is used by Handoff capture, audited body retirement,
transport-only rebind, confirmed native party rollback, managed manual/cross-map
load, cold host startup and returning guest join. Thus an exact passive item
row (including different actual wear and loaded rounds in older/newer groups)
is not replaced with the latest export or a default. The separate legacy
diagnostic book has no native PM provider and refuses a managed-shaped
known-money unequipped PM/ammo group rather than silently presenting it as logical-only
gear. Its standard historical starter and one-medkit contract are unchanged.

The six ordinary supply selectors remain independent. This change does not
grant a guest permission to use, fire, equip, reload, trade, drop or mint either passive row.
It only admits the exact passive row into existing checkpoint continuity,
in conjunction with the actual native StockRuck condition/magazine proof.

Source-only verification checks the durable predicate, old codec, original
starter, exact group/restore paths and unchanged consumable selector. Portable
regressions exercise codec/store roundtrip, precise Handoff/rebind, managed
rollback and old-save/cold/cross-map selection with distinct passive PM row
values, normal supply debit preserving the passive row, and rejection of
unsupported or legacy-downgraded states. Native compilation and actual Windows
playthrough are required before claiming that stock inventory materialization
or persistence has worked in the retail game.
