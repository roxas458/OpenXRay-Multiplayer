# Original radioactive terrain contact

This change connects the actual stock actor-condition material component
of `AffectDamage_InjuriousMaterialAndMonstersInfluence` to the independently
managed guest. It reads no new retail assets or peer-supplied rate. The
pinned native `CPHSimpleCharacter` selects its actual injurious material
in the collision phase; `CPHMovementControl::injurious_material_idx` and
the installed `GMLib` supply the original material's `fInjuriousSpeed`.
The protected body must be the current exact role/owner/native solver
body. A sleeping body can retain the real stock last material; an enabled
body without a current solve cannot authorize a damage dose.

Each admitted guest uses its own original actor-condition
`m_f_time_affected` scalar. The genuine owner solve follows the normal
queued-hit and new static-contact ordering, before the next body/health
publication or save capture. The actual original 0.1-second interval,
three-interval cap and **scaled** dose greater than stock EPS are used;
this clock also advances during no-damage contacts. A first admitted body,
changed role, or ACK gap starts from the actual current engine time, never
backfills an old unattested contact. The same solve is never consumed twice.

The native effect is the original zero-impulse, `BI_NONE`, unit-up material
radiation hit. Each accepted small dose uses the stock `ConditionHit`
receiver and exact current immunity, with sequential binary32 radiation
commit/clamp and unchanged health, power, psyche and wounds readback.
The existing private condition tick subsequently applies the ordinary
actual radiation consequences/decay, and the complete durable private
inventory captures that actual radiation word. No stock event, global
actor substitution, guessed map/material, independent wall timer or
client HP write is used.

This scope requires known durable metabolism/wounds and the existing exact
private condition/item custody. Active outfit/helmet/belt, unsupported
boost or active medicine protection and NPC/PDA influence are not newly
implemented; no skipped unsupported dose is replayed later. There is no
new raw resource distribution. The ordinary host stock operation remains
unchanged.

Suggested manual Windows acceptance: 1–3 guests independently step onto
and away from actual radioactive terrain (including a passable injurious
material and a stationary/sleeping body), compare native radiation change
with the host, confirm no dose on harmless materials, no double-dose on a
checkpoint preflight, exact save/reload and reset on role replacement.
Only source checks and pinned overlay context have been run, not native
compilation, network runtime or gameplay.
