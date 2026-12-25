# OMP Integration: independent shared recovery and cold host rejoin

## External design references (no imported game code)

- [X-Ray OMP engine, master at 0edc9b6c4ac08654aec9d59aabf75fc493a750ae](https://github.com/xray-omp/omp-engine/tree/0edc9b6c4ac08654aec9d59aabf75fc493a750ae): CoP multiplayer engine/script project. Public history for the selected stock single-player server and storage manager files begins at [73a70c78f2b6c77c305286ae16cad069f4f6a34d](https://github.com/xray-omp/omp-engine/commit/73a70c78f2b6c77c305286ae16cad069f4f6a34d). This is not evidence that cooperative checkpoint restoration is complete. Root repository metadata has no declared license; no engine code was copied.
- [OMP gamedata, master at 0311550ab173abed317e9d2db8c81708d9ba8708](https://github.com/xray-omp/omp-gamedata/tree/0311550ab173abed317e9d2db8c81708d9ba8708): commit descriptions distinguish the
  [server's single story actor](https://github.com/xray-omp/omp-gamedata/commit/e908342e3ba2a66fa267e34b67b7734400f16fdb),
  [player binder registry](https://github.com/xray-omp/omp-gamedata/commit/d667d1da1dbb15ffe782301b6360ea066db275ac)
  and [disconnect cleanup](https://github.com/xray-omp/omp-gamedata/commit/d255487d112441df308c6eb47138024fe2bc9ee3).
  These corroborate a distinction between the campaign owner and separate player lifetimes. No declared root license was found, and no scripts, configs, textures, meshes or levels were imported.
- [OpenXRay upstream experimental PR #1902](https://github.com/OpenXRay/xray-16/pull/1902) was closed; its author describes a Zaton-only prototype with synced players, not campaign-ready load/travel support.
- [Shadow of COOP fixes, pinned metadata 2e33d5be3d68e4168d5e5428a89a425d3114922b](https://github.com/cranebeaker/stalker-soc-coop-fixes/tree/2e33d5be3d68e4168d5e5428a89a425d3114922b):
  the author's [status report](https://github.com/cranebeaker/stalker-soc-coop-fixes/blob/2e33d5be3d68e4168d5e5428a89a425d3114922b/STATUS.md) describes the inventory-loss/orphaned-body problem when a fresh multiplayer character replaces the saved one, and limited in-game validation of its fix. The [release notes](https://github.com/cranebeaker/stalker-soc-coop-fixes/releases/tag/v1.4.4) describe chapter save kit issuance for new and later joining players. The repository's [license](https://github.com/cranebeaker/stalker-soc-coop-fixes/blob/2e33d5be3d68e4168d5e5428a89a425d3114922b/LICENSE) is explicitly MIT for build.py, tools/ and tests/ only, not modified game files under patches/ or optional/. The implementation here draws on behavior descriptions, not that code, from a different game/engine combination.

## Native OXRMP implementation

The independent private group is keyed by the exact earlier stock save
receipt, level and byte count. Returning guests must not get a fresh kit
because the host application restarted. The host can now load an existing
marked and already sealed group checkpoint at the title while its listener
has not yet started. The real stock reader and actual current loaded world
are the authority. A pointer-free cold-load receipt:

1. starts only for an untagged stock load in explicitly configured managed,
   shared-checkpoint host mode, before native transport readiness;
2. binds to the same actual native CLevel birth and the actual stock loaded
   graph, campaign mark, story actor ID and local private member binding;
3. verifies the selected save's own immutable private group, not the latest
   export, an independent mutable profile, previous CActor or starter kit;
4. waits for the real stock OnAlifeSimulatorLoaded callback and fresh
   living native host owner, no protected companion row, and open authority;
5. provides exactly one existing common native writer authorization, with
   an additional local nonce in the reserved slot to distinguish repeated
   process-local counters after an application restart.

A different native load, scene retirement/birth, manual writer, agreed route,
unsupported mode or failed exact group clears the cold intent. Existing
stronger cross-map, arrival and pinned rollback routes retain priority. The
ordinary selected user's save is never replaced. If a freshly verified death
after cold restart names exactly the earlier reserved recovery file, it may
reuse that immutable byte-identical, ordinary, single-link file. Any changed
bytes, symbolic or additional hard link remain a refusal; the tagged loader
still rechecks the fresh owner and durable group. Fresh snapshot publication
still requires the actual stock writer, its post-close proof and the complete
private group seal; no installed guest, Ready or generic gameplay grant is
produced by this receipt.

A cold host process restart does not establish a monotonic transport epoch
relative to an old running client; a fresh explicit guest Join can consume
the newly verified live offer. Existing automatic retry must not silently
treat an old or reset token as a new authorized session.

## Verification boundary

`cold_shared_rejoin_source` checks the actual writer/reader/lifetime seams
without compiling. `cold_shared_rejoin` provides a portable regression for
selected older group versus newest export, stale scene and owner, wrong
map/lineage/group, missing and modified group, one writer, and repeated
process-local counter collision. It must still be compiled and run on the
user's manual Windows build. The full retail CoP two-copy test after a cold
host launch is not covered by source checks alone.
