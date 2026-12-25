# Actual host WFX transition handling

The pinned native `CALifeSurgeManager` is legacy offline spawn bookkeeping, not
CoP story emission logic. The C++ game exposes original `SetWeatherFX`,
`StartWeatherFXFromTime` and `StopWFX` to the retail scripts. A WFX is an actual
host presentation observation, not proof of an emission's start, damaging
phase, all safe shelters, or story script effects. No guest emission HP/damage
is reconstructed from the story actor, weather name or task marker.

This change preserves the current wire format. Canonical native sky samples
keep their normal 400ms period; actual host descriptor/time-pair changes,
weather effect start/stop/retime, pause/rate changes and shelter-task transitions
may publish at the existing 200ms floor, with bounded 100ms source probing.
Ordinary clock/countdown progression does not consume extra reliable updates.
Both legacy and persistent guest projections refuse an actual WFX once its
observed remaining time has elapsed, while a separately fresh host objective
and game clock remain available. No fabricated replacement effect or local
weather script is started. An already expired native WFX waiting for stock
`StopWFX` is observed with zero remaining, not prolonged from a stale sample.

The native effect's leading/trailing transition descriptors are stock copies
of original cycle descriptors. Lookup accepts all installed ordinary cycles
for those transitions and the exact named active effect for core effect
frames, not stale placeholders from an unrelated local effect. Invalid
numeric descriptors or missing native render objects refuse the projection;
private renderer shadows and local selector restoration remain unchanged.
The ordinary single-player weather catalog and native emission scripts are
not edited. Asset/visual matching, not actual emission audio, safety or damage.

Read-only source regression: `python3 tests/check_wfx_edges_source.py
[path-to-pinned-openxray]`. Additional C++/native presentation fixture assertions
are intended for the user's manual Windows test; no build was started here.
