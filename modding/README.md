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
- **-1**: unavailable. The native export rejects non-finite, fractional, negative
  and out-of-range numeric restrictor IDs before any narrowing. This includes solo, old/ordinary-overlay, guest-side,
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

## Authored single-shelter scripted emission pulse

An authored cooperative emission manager may explicitly invoke:

```lua
local status = level.oxrmp_emission_health_pulse(shelter_id, pulse_serial, normalized_health_loss)
```

This is a local **host-only** effect, not a network command. Call it for the
manager's actual direct health-loss pulse, before its own stock actor effect,
while the actual native WFX and the uniquely resolved in-progress stock surge
shelter objective are both present. The manager must know that this is the
entire relevant shelter condition. Do not use this hook if the original
script accepts other shelters or computes a different kind of effect. The
health loss is a finite normalized positive amount up to one; use a strictly
increasing positive integral serial within the actual stock scene/load history
(one ID per real pulse, never per retry). The hook neither chooses the pulse timing nor
changes actor0's health. It returns:

- **1**: the exact original local health-delta primitive was committed to the
  one verified unsheltered managed guest; actual HP and native custody were
  audited. The stock invulnerability/last-chance rules may suppress or limit
  the effect. A genuine terminal HP goes through the common native death
  recovery path, not a fabricated death notification.
- **0**: the exact managed guest was inside that verified stock shelter at
  the pulse; no effect was applied. This is a terminal protected receipt.
- **-1**: unavailable, including stale/other guest, no actual WFX/objective,
  overlapping native damage/personal transaction or invalid/reused ordinal.
  No effect was claimed; do not infer safety or success from this result.
- **-2**: a claimed effect could not be verified. Existing native recovery
  fences further campaign writes; use the previous verified checkpoint.

An identical last terminal pulse within the same active stock scene/load
and WFX is a read-only receipt, not another application. A transport fence,
ground-generation change or guest reconnect alone does not reset the serial.
Only an actual new CLevel birth or completed stock load/new game can start
a distinct history. Older IDs or changed parameters never replay. The actual engine's `ChangeHealth`, stock commit and clamp are
used on the managed CActor, with exact current role/solver checks and no
stock actor0 `Hit`, `Die` or generic script callback. Additional/pending
remote actors make the two-player condition unavailable.

This is an independently authored opt-in integration primitive; no retail
surge manager is patched or automatically activated. Radiation, psy-health,
scripted NPC/emission consequences, alternative shelter rules, and complete
retail emission-script integration remain separate work. The portable
`managed_scripted_emission` test and read-only `check_scripted_emission.py`
cover exact serial receipts, sheltered and terminal outcomes, native effect
ordering and recovery fences. Native runtime validation needs the manual
matched Windows build and an actual two-copy playtest.

### Local retail integration inputs

To adapt the installed original CoP 1.6.02 emission manager, start with only the
following files extracted from the user's own matching GOG game data:

- `gamedata/scripts/surge_manager.script`: actual phase, shelter check, actor
  effect, timing and aftermath logic. The public [CoP SDK modding guide](https://faberthecatgirl.github.io/docs/xray/engines/CoP/Guides/Level_Design/smart_terrain_creation/)
  identifies this script path.
- `gamedata/configs/misc/surge_manager.ltx`: the actual shelter list and
  manager configuration. The [DoctorX mod developer's shelter documentation](https://www.moddb.com/mods/doctorx-call-of-the-zone/forum/thread/irradiatedcontaminated-airzone)
  identifies this configuration path.

These are file-location references only, not copies of either game file.
Inspect the user's actual versions first; acquire only any additional script
or configuration specifically called by them. Do not fetch a third-party
retail-script dump, bundle the full game data or commit modified original game
files. A future adapter must preserve the genuine local shelter selection and
survival rules (especially multiple alternative shelters), actual scripted hit
or condition type, saved surge state and original NPC/quest aftermath before
calling a corresponding verified native provider. This hook does not assume
those original effects are direct health loss.
