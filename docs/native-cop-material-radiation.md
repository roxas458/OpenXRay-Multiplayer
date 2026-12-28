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

Both unarmored guests and currently supported equipped guests can receive
the exact same original material source. With armor, the actual installed
outfit and native body are revalidated before every individual stock
dose. Each dose invokes real stock HitThroughArmor/ConditionHit and settles
a distinct material-radiation wear receipt using the original before/after
condition and complete personal bag. The native actor condition clock
advances only after the final dose; the exact owner/step is consumed before
the first one, and any uncertain partial effect fences recovery rather
than retrying it. Only radiation and the outfit's actual wear may change.
The supported belt Medusa is verified neutral to this particular native hit
and preserves its own periodic radiation clock.

This scope requires durable metabolism/wounds and the existing exact
private condition owner; worn guests also need durable psyche and the
committed supported stock outfit. No helmet, active medicine, alternate
belt protection, PDA monster aura, or unverified script callback is
admitted. For Windows acceptance use actual irradiated terrain with
distinct guests in different supported outfits, including a worn Medusa.
Compare the original host and guest dose and wear, leave and reenter
contact, save/reload between repeated doses, and verify that no dose
duplicates on checkpoint preflight or role replacement.
Only source checks and pinned overlay context have been run, not native
compilation, network runtime or gameplay.
