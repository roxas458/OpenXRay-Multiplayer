# OXRMP native modding API

The matched managed developer engine exposes an original read-only Lua function
in the real stock `level` module:

```lua
local status = level.oxrmp_party_restrictor_status(restrictor_id)
```

- **1**: the active story actor on the host and the independently admitted
  managed guest are both inside the same actual ordinary stock
  `CSpaceRestrictor`.
- **0**: both actors and the restrictor were verified, but at least one is
  outside.
- **-1**: unavailable. This includes solo, old/ordinary-overlay, guest-side,
  absent/stale role, any second remote connection (including a pending or
  legacy observer), invalid restrictor, pause, recovery and level transition.

The function checks host-owned native CSE/ALife/shape parity, verifies the
managed guest's exact current native body and acknowledged role, requires
exactly one prepared remote row and no other ENet socket (even before hello),
and invokes stock point containment for each actual actor. It does not expose protected
actor pointers, mutate a quest, set info portions, apply damage or grant shelter
immunity. It is an opt-in condition for an authored co-op quest or area trigger.
The original CoP scripts are not replaced. This initial condition is for
exactly two participants; larger parties return unavailable rather than
passing a condition after verifying only a subset.

`oxrmp_party_conditions.script` is an independently authored optional helper;
a mod author can install it as their own local gamedata script and use
`oxrmp_party_conditions.all_players_inside(restrictor_id)`. It returns true
only for the verified native 1 state and never falls back to solo success.
The native query can be used directly even without the helper. No script is
installed or activated automatically.

`tests/check_party_lua_api.py` checks the pinned source integration.
`tests/party_conditions.lua` checks the helper's closed result handling with
a stub level module and can be run with an installed Lua interpreter; it was
not run in this source-only pass. The native in-game API requires a manual
matched Windows build and a real host+guest test.
