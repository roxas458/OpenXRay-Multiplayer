# Player replication 0.3.0-dev

Upstream pinned OpenXRay CI run 45090650370 passed Windows Debug/Release x64 and Ubuntu amd64; only NetBSD jobs failed. This proves upstream jobs, not our patched engine. OXRMP 0.2.0 CI run 49136506238 passed both Windows and Linux.

Protocol wire version 3 adds server-assigned host ID 1, seven remote slots, position (centimeters), normalized look direction (thousandths), sequence and movement hint. Server rejects spoofed IDs and relays only ready peers' fresh updates; local publishing is capped at roughly 13 Hz in the engine bridge. Current reliable channel is intentionally a temporary choice for local testing. No authentication or LAN access.

Replicas track join, ready, pose and leave, interpolate over 100 ms and stop returning stale samples after 2 seconds. They are data records, not game actors. Movement hint is not animation state. OpenXRay overlay samples CurrentEntity if it is CActor, and cam_Active()->Direction() after inherited OnFrame; level name is part of admission. It logs remote samples but does not spawn or move world entities. No quest, NPC, combat or persistence integration.

Real actor spawning remains blocked on single-player server entity ownership, asynchronous spawn completion, visual/animation binding and safe teardown. Do not call g_cl_Spawn with an arbitrary actor section: original actor ownership is tied to the local campaign. Next step: verify patched xrGame build, then a dedicated remote proxy entity with explicit ownership and destruction.

Local test: two independent instances with same legal game data, same level and manifest label, different writable saves; host and client environment as in docs/native-test.md. Inspect OXRMP logs; no visible remote actor expected yet.
