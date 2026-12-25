# Managed medkit self-use (development)

The matched native contact fixture can accept a typed OV11 medkit request from
its actual, acknowledged managed participant. A peer supplies neither an item
identifier nor a health value. The host resolves its real private CActor,
stock CInventory and exact native CMedkit/CSE child from the managed ruck. A
request is staged on the current solved/acknowledged owner-frame and consumed
on the following actual solver advance, **after terminal damage processing**
and before native body/health publication.

The provider uses the actual installed medkit values loaded by
`SMedicineInfluenceValues` and `SBooster`, matching the positive health delta
and game-time/factor units used by stock condition processing. It supports
immediate health restoration and bounded, positive timed health restoration.
The real stock local condition receives `ChangeHealth`, the factored stock
health/power commit and clamp. It consumes one existing item/CSE through the
exact checked ruck debit; it cannot change the story actor's inventory or HP.
No `UseBy`, global actor condition update, sound/UI/Lua, generic `Hit`/`Die`,
stock Ready, fabricated weapon or client-side healing is used.

The current private actor is wound-free and has no ordinary active slot. Stock
bleeding restoration with no wounds is a no-op. Unknown/modified nonzero
medicine effects (radiation, power, satiety, alcohol, non-health boosters,
etc.) are refused before a debit. The pinned actor's unfinished
`apply_time_sec` pending medicine path is not emulated. A medkit with positive
immediate or health-booster values is eligible only when the actual native
actor is alive, injured and otherwise condition-safe. Full-health and dead
actors cannot consume one. A consumed effect cannot replay on reconnect; if
the role closes, its remaining unrepresented timed effect is canceled and
only the actual consumed stock count and HP are captured. A new shared save
or transition must wait for an active local restoration timer, while an
already-confirmed death rollback takes priority. This is not generalized
wound, radiation, inventory/equipment or combat support.

Portable checks cover bounds and stock clock math; a source oracle compares
actual pinned stock methods and the owner/debit/condition ordering. The
existing cold native body fixture also includes HP-restoration and terminal
no-revival assertions for a future user-started Windows native build. No
retail CoP medkit configuration, Windows build or campaign playtest has been
verified by this source-only stage.
