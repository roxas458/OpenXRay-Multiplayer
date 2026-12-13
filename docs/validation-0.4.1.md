# Validation checklist

- Previous run 49137967079: Linux patched xrGame compile succeeded.
- Previous run 49137966810: core Windows and Linux succeeded.
- New continuous interpolation starts from the rendered sample; adaptive 60–150 ms smoothing, snap after stale gap or over 25 m. Regression tests cover continuity, stale recovery, teleport and removal.
- Model updates retain heading on near-vertical look; movement hysteresis filters small position jitter; proxy creation/removal logged.
- LAN transport test accepts OXRMP_TEST_ADDRESS to run server and clients against an assigned private IPv4 on the same host; this is not physical multi-PC testing.
- First game smoke test: matching game data, map, manifest and builds; distinct writable configs/saves; confirm both logs show admission and visual proxy created; move/turn and disconnect, then change level. Observe missing model, animation, crashes, stale objects and timing. Record log files. No game runtime test conducted here.
