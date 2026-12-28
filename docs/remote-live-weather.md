# Remote native environment presentation

The authenticated remote CoP prepared guest now has a closed `OZ` read-only environment stream, separate from the checkpoint transfer, movement, NPC scene and gameplay action lanes. It is not a stock `Ready` message or a transport for arbitrary packets.

The host sends only a new actual native `EnvironmentState` accepted by its existing owner-thread observer: currently installed weather cycle, descriptor identities and times, sky/game display clock, time factors, actual active WFX name/countdown and original shelter objective. This includes the original `fx_surge_day_3` weather phase when the actual host engine activates it. Each subscribed remote member must have the exact completed checkpoint request and currently acknowledged native role; packets are authenticated in the appropriate direction. A guest cannot send environment state. A duplicate, wrong level/role or expired host sample cannot extend the presentation lease. No bundled game files are needed.

The remote guest borrows two locally installed descriptor copies for the same native renderer scope used by the local prepared Viewer, only after its real solved-body acknowledgement. The original host's current weather and time appear in the rendered sky and status line; when proof or descriptor lookup is no longer current, the status explicitly reports unavailable/local sky. The renderer does not execute Lua, change the game's local A-Life clock, restart an emission or run an independent storyline. The existing final/periodic host-owned health effects are separate. Arbitrary anomaly particles and all other original scripted phase consequences are not provided by the weather stream itself.

The `OZ` v2 extension additionally carries the exact post-update vanilla `CSurgeManager` flags (warning objective, rumble, shock, earthquake, final) and the original observed phase value, not a phase synthesized from countdown or local time. The host adapts only the exact mounted original script, observing the already executed update callback; the host's script, original clock and conditions are not changed. The previous weather-only v1 encoding is retained for old v1 subscribers. Each current recipient can receive only their own recent confirmed covered/applied receipt from a **fully settled actual original group effect**, bound to the exact native member/birth/client/actor and bounded solved-step history. An unresolved or terminal rollback is not reported as survival. The receipt is explicitly a *last pulse result*, never a present shelter safety claim. The remote status additionally shows the actual installed acknowledged body HP and available original private psyche condition. Radiation is not inferred from these samples. The label describes the host's actual flags, not automatically successful guest effect playback.

## Original local emission audiovisual resources

With current exact native role and fresh signed original phase, the guest presentation now uses the installed original `surge_shock.ppe` through the stock `CPostprocessAnimator` and the stock shock factor (`observed phase / 90`, speed `0.1`). A bounded v1/v2 file structure preflight is required before invoking the native loader, and level-local overrides are refused. This is a private renderer-only postprocess scope: the stock single-effector composition is applied once for the frame and reset after its render drain, never installed on the host actor or a guest gameplay camera. Actual resource suitability is conditional on the installed local asset; no retail animation is packaged.

The original verified loop configuration also plays the existing installed `ambient/earthquake` 3D effect at the actual guest's confirmed solved position when the host manager's earthquake flag is active. The original loop definition and manager script are pinned; missing config/media, a stale signed stage, lost role, scene teardown or unavailable installed renderer withdraw these effects. No dialogue, new music, audio data, AI sound owner, local emission scheduler or camera movement is synthesized. The `OZ` v3 extension now sends whether the original rumble loop was already active before the genuine stock update. This distinguishes the actual first stock volume assignment (`0.25`) from the later stock `phase / 180` assignment; the locally installed `ambient/blowout_rumble` follows that exact observed scalar and is not played for legacy/unknown gain. Earlier v1/v2 subscribers still receive their existing weather/stage format. The installed original `camera_effects/earthquake.anm` is also sampled with the native cyclic `CAnimatorCamEffector` on the observed original earthquake flag. The local object-motion file is bounded before native loading (ordinary uncompressed stock motion versions 3–5 only), level overrides are refused, the transformed eye is independently checked against the actual map/static geometry, and the renderer camera matrices are restored after its drain. The effect never changes the actual actor, input, aim or gameplay camera basis. Missing/incompatible/obstructed animation remains unavailable rather than replacing it with a synthetic shake. A missing stage ends the private presentation immediately rather than guessing a local fade-out or continuing a stale sound.

Manual Windows validation (not automated): connect two–four actual copies to the same host/map; observe ordinary day/night/weather changes, a real natural emission's weather effect start/end and the original shelter objective. Compare current clock and sky across instances, then delay/drop the presentation traffic and verify the host-availability label expires instead of holding a stale effect. Verify that local solo weather and remote movement/role remain independent. Actual retail Windows runtime has not been tested by the source-only audit.

## Local original environmental sound channels

The native campaign Viewer runs the engine's sky update without the
normal single-player CGamePersistent weather-ambient callback. This left
its local wind, wildlife, and underground sound channels silent. After
a current authenticated host sky is successfully projected, the Viewer
now uses the resulting actual mixed native CEnvAmbient to schedule the
stock per-index sound-channel interval, original installed source,
distance, random direction, and duration. It clones the source into a
private sound handle with no gameplay/AI sound owner. The 139 closed
sound-effect identifiers were derived from the supplied original CoP
environment configuration and legacy weather sound-channel references.
Missing local media, unlisted effects, level overrides, and invalid
channels are refused. No original media is supplied, no music is added,
and no independent scene or game clock is changed. Stock ambient
selection and individual sound timings are intentionally local, not
fabricated global random events sent in gameplay packets.

The private playback is stopped whenever the current native role or
host sky is unavailable, the sound scene changes, the game pauses,
or the Viewer retires. Verify Windows gameplay on two–four computers:
compare original environmental ambience with the same host weather,
cross a weather boundary without repeated sound restarts, then
disconnect and ensure no audio from the old scene remains.

## Original final survival fade

The original stock CoP survivor branch (after an uncovered, actually
survived final emission) adds the non-cyclic `surge_fade.ppe` with
postprocess ID 4. A guest receives that same installed renderer effect
once, only after the actual current authenticated role's settled
`exposed_final` result and a living body are observed. Covered,
unresolved, terminal, stale, and replayed results do not start it. The
native one-shot is bounded and may finish after the weather stage ends,
but never after the native role/host presentation is lost or paused.
When the still-active original shock overlaps it, the renderer uses the
same reverse insertion order and overlapping composition as the stock
camera manager and restores postprocess state after that render. No
original script camera, forced UI/input, weapon, health, or story
callback is invoked.

No original animation file is packaged. The mounted exact resource must
pass the existing bounded PPE structure check, reject level-local
substitutions, and have a finite supported native length. Windows
acceptance remains: one uncovered marked survivor and one sheltered
guest, a fully settled final effect, one short fade for that survivor
only, no fade on terminal common rollback, and no new fade on rapid
reconnect or repeated packet. The original host visual remains unchanged.

### Clock changes with unchanged weather

The host samples the actual stock sky and campaign day clocks separately.
A scripted skip or an accepted sleep can move a clock without changing the
weather cycle or descriptor pair. On a large discontinuity the host publishes
the observed pair at the next eligible probe (200 ms publication floor)
rather than waiting for its regular 400 ms update. Normal midnight, paused
or independently scaled clocks do not on their own increase traffic. This
changes presentation timing only: it neither executes a sleep nor edits
any guest save or game clock. A Windows host/guest sleep test is still needed.
