# Original loose weapons: independent visual observation

The host's physical scene stream can now observe actual visible loose stock
`CWeapon` instances. The native inventory and weapon cross-casts must refer
to the same unparented object; the matching online CSE and canonical A-Life
row, actual loaded model, original local configuration and genuine renderer
palette must agree. Parent transitions and destruction retire that placement
identity, even if a stock ID is reused without an intervening render scan.

This is the existing OV13 physical visual channel. It does not allocate a
remote native inventory item, simulate a projectile, or add pickup/transfer
capability. Unsupported altered models or unavailable render palettes are
withheld. Actual visual behavior, accessories and object motion in the
original game remain to be verified on Windows after the user's build.

The original CoP script-class jacket and Echo detector are also observed as
separate read-only kinds. Their exact mounted registration pair and actual
stock CSE base, model, inventory object and current world visibility must
agree. The existing direct-class public pickup/promotion confirmation still
rejects these visual-only alias kinds; a mesh cannot authorize a transfer.
