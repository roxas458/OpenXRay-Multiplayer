# Host weather & emission visuals (CoP 0.12, wire v15)
On a fresh, ready connection to the same map, the host supplies the visible
weather and the time displayed on a guest's minimap, PDA and inventory. No
feature toggle or console command is required. Install matching playtest builds
and the same game weather data on both copies.

* The host samples the active native cycle and, if running, native WeatherFX
  and remaining weather-time, both real keyframes (including mixed transition
  frames), the sky clock, displayed game time and independent clock rates.
  An ordered snapshot is published at most every 400 ms and is replayed to a
  newly ready peer only while fresh. The guest interpolates across midnight.
* The guest resolves keys solely against loaded local weather resources. A
  temporary pair of private descriptors feeds OpenXRay's ordinary renderer,
  fog, rain and ambient selection. Local level weather modifiers still apply to
  your camera position. Stock local clock, current selectors and WFX state are
  restored before the scheduler runs. Names are never opened as file paths and
  are never evaluated by the script engine.
* An active host WeatherFX posts its local configuration name and an approximate
  time remaining at the host's current speed; a second notice marks its end.
  This applies to emission **weather phases**, not every scripted emission
  event. A pre-warning, shelter check, siren, death, task, AI behaviour, camera
  shake and reward run in each campaign's own script and are not replicated.
  Individual lightning bolts, rain particles and stochastic ambient sounds do
  not share random seeds. HUD clock is a display; no ALife save is fast-forwarded.
* A missing local cycle/effect/keyframe will leave the guest's original visuals
  untouched, not substitute a guessed texture. After loss of snapshots, the
  lease expires within 2.5 seconds and local sky/time resume. Level/connection
  transitions invalidate the mirror. Solo play takes the original code path.

## Two-copy Windows check
1. Run the same builds/data on host and guest; use a different local save time
   on each if convenient. Connect to the same outdoor map, stand side by side,
   and point both cameras in the same direction. After handshake compare the
   minimap time, cloud pattern, fog and rain, not individual drops.
2. On the host use an ordinary safe in-game wait/sleep, or wait for a normal
   change in weather. Compare the new time, light and weather on both copies.
   Host pause is not a request to pause or fast-forward guest quests.
3. When a host emission visibly changes the sky via WeatherFX, join a third
   client mid-effect. Compare sky, phase, notice and return to normal weather.
   Do not rely on the shared sky as a safety signal for a guest's character;
   local shelter and damage logic is still independent.
4. Disconnect the guest. Its previous local campaign clock and local weather
   should reappear. Rejoin; the host's current scene, not an earlier effect,
   should return. Confirm local saves keep their own clocks.
