# 0.4.4 connection recovery

Development only; no automatic builds. Use Actions > selected workflow > Run workflow for explicit validation.

The native bridge caches valid session configuration for the current level. A transient failure clears the endpoint, replicas, pose sequence and send/log timers, then retries after 1, 2, 4, or at most 8 seconds. A successful admission (or host bind) resets backoff. Invalid configuration and explicit rejection are not retried. Leaving/reloading the level resets policy. No world, inventory or NPC synchronization is implied.

Manual checks after building: client starts before host; host disconnects and returns to the same level; client reconnects with a new session identity; old proxies disappear; new coordinates arrive from sequence 1; rejected mismatched profile does not loop. The standalone tests check retry timing and reconnect identity/pose transfer. The prior 0.4.3 compiled successfully, but actual visible remote rendering and these new changes remain unverified.
