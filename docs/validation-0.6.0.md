# 0.6.0 Unified Native Runtime audit

Scope: reconnect, actor representation, movement/animation state, native query body, observed world and inventory state, native spawn diagnostics, core protocol/transport and test harness. Wire v11 unchanged. No compilation or runtime test has been performed.

## Static source checks

All 14 exact edit anchors were checked against the pinned OpenXRay revision e973013044fd9afcfa4eb214a811988d14b71a0d, including the MSBuild import marker. Each occurred exactly once. Updated the Windows overlay marker to match the unified runtime include. Explicitly include the upstream inventory slot definitions. Rename the transport distance helper to avoid the legacy Windows `near` macro. These checks do not prove successful compilation.

## Changes and rationale

- The engine frame and teardown API is implemented once in Level.cpp. Level_network.cpp uses declarations only. Both native shutdown paths call the same cleanup. The local actor must be ready, not destroyed, have a camera, and changing its local ID tears down the old session. Presentation and world scans are gated on session admission. A caught native-frame C++ exception disables further native frames until teardown or a changed local actor, avoiding repeated reconnect/recreation.
- Explicit reject wins over welcome or transport closure in a poll batch; dead endpoints are not readied. Host data broadcasts go only to ready members; membership notifications still go to admitted members. Ready sends recent host/peer poses before snapshots. The handshake/ready timeout is bounded.
- Test ledger items owned by a departing peer return to ground at its last accepted valid reported pose, with a new revision. This applies only to explicitly registered logical items, not native campaign inventory. No reconnect account identity or native ownership is restored.
- Remote presentation rejects nonfinite heading and positions outside the loaded level bounds; the fallback model is normalized and checked in local meshes. This prevents unsafe model creation for invalid input but may hide out-of-bounds or unrecognized asset names. Inactive character controller remains opt-in, no CreateCharacter or physics response. The private collision form is replaced after construction.
- Native world binding retains host observation; client application requires a separate -ApplyWorldState flag in addition to -WorldCatalog. Use isolated disposable saves. Native item observation and optional host test spawn remain isolated; no automatic client spawning or inventory mutation.

## Remaining integration risks

Actual remote rendering was last compiled in 0.4.3 and has not been verified visible in game. Current RemoteActor is still a wrapper around a renderable and optional private query body, not a registered CActor. No active physics shell, shared native inventory authority, real client pickup/drop/give, reliable campaign/world save persistence, or NPC/quest synchronization. Door/box hooks and optional test spawn need isolated runtime validation. Transport is trusted LAN only; reported player poses/health are not authoritative anti-cheat evidence. Audit is static, not evidence that the full engine compiles. The combined upstream license review is still incomplete.

## Manual validation order

1. Run core-tests workflow manually; examine protocol, replica, retry, registry, bounds, world, inventory, loopback and separate-process results. New tests include pre-arrival sample, opposite-look normalization, ready admission, late join pose, logical item recovery.
2. Run native Linux and Windows x64 workflows manually; fix actual compiler/linker errors against the pinned engine before packaging.
3. Test default overlay in two disposable copies of CoP; prove visible remote models, motion, disconnect/reconnect, save/load, level transitions. Do not enable experimental features until default passes.
4. Isolated native query mode, then inactive controller, then inventory observation; test tagged spawn only on host with explicit non-story section and disposable save. Finally test selected world observation and separately opt-in application. Verify original campaign objects and local actor ownership remain unaffected.
