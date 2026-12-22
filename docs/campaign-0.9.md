# 0.9.0-dev: host campaign monitor

**What changes in the game:** `-CampaignSync` enables a small read-only HUD panel. The host samples its actual online stalkers/mutants and PDA; guests see the host's records in their own HUD. The panel is not a second set of creatures, does not teleport the guest's NPCs and does not advance the guest's quest scripts. Both installations still run independent single-player simulations. This is not a shared campaign save or combat release.

## Windows playtest (CoP 1.6.02)

1. Build **this revision** with `tools\build-playtest.ps1` from a fresh checkout. See the [VS2022 guide](windows-build.md) and [local package guide](playtest-packaging.md). Use two separate, disposable installations and saves. Do not mix 0.8.x and 0.9.x; both peers must use protocol 12 and the same game, level, manifest and builds. GitHub builds remain manual-only.
2. In two separate PowerShell windows run:

   ```powershell
   .\tools\start-playtest.ps1 -Mode host -GameRoot 'D:\CoP-Host' -CampaignSync
   .\tools\start-playtest.ps1 -Mode client -GameRoot 'D:\CoP-Guest' -CampaignSync
   ```

   In a local network specify the host's **private IPv4 address** with `-Address` on both launches. Enable `-CampaignSync` on the host to publish and on each guest who wants the panel. Without host publication the guest shows no host records. The separate `-ApplyWorldState` option for explicitly catalogued doors/containers is unchanged and **not required** here.
3. Load the same map, e.g. Zaton. Bring an NPC or mutant online on the host. Compare counts, hostile/alive/dead and HP with the guest's panel. “Hostile” means the NPC's attitude **towards the host**, not towards the observer. The closest three are ordered by distance from **this** viewer to the replicated host position. A label requires the local mesh-independent section catalog or one unambiguous story match at each end. Unknown objects still have a kind and a host-session number.
4. Observe a host quest change (e.g. accept a task, complete an objective) in a disposable save. Tasks are shown two per page, automatically rotating every six seconds. `o`=in progress, `+`=completed, `x`=failed in native objective order. The guest should see the HUD change without any new local quest, reward, info-portion or script callback. Task labels resolve from **local game task IDs**, never text from the network. Missing definitions use “Task #…”.
5. Leave and rejoin as a guest. Recheck a known quest and NPC. Go offline/online with an NPC and load a different level. Do not reuse stale identities after removal or carry HUD rows across sessions. A full two-copy retail run, including visual layout, still needs verification.

## Ownership, scope and limits

Only the game/owner thread samples `Level().Objects` and `GameTaskManager().GetGameTasks()`. The HUD render hook receives immutable lines; it does not dereference a gameplay pointer or touch ENet. Samples run at most four times a second. Authority is the host, scoped to a negotiated level+content profile. The content manifest is an operator-provided compatibility tag, not a byte-for-byte asset check.

* **Agents:** actual online `CAI_Stalker`/`CBaseMonster` types, section, optional story ID, centimetre position, body yaw, normalized observed health and relation to the host. A local `u16` is only an ephemeral lookup. A local destruction hook, complete-scan reconciliation and a new incarnation number on respawn avoid reusing a retired actor ID. Retirement means *no longer observed online*, not necessarily killed. One session admits up to 256 incarnations including tombstones. An oversized scan (>8192 objects) is skipped, never interpreted as an empty world. Offline A-Life, AI decisions, attacks, damage delivery, bodies, inventories and pathfinding are **not** mirrored into guest AI.
* **Quests:** root/child states read via the native root index 0 and children 1..n. Host occurrences are distinguished by case-sensitive task ID and receipt time; duplicate occurrences at the same timestamp are skipped. The guest may resolve the same local definition for two occurrences, but never applies a state by that ID. Dummy/uninitialized goals and tasks over 32 children are skipped rather than mistranslated/truncated. Up to 128 quest occurrences per session. On a first scan, active tasks are admitted before historical terminal tasks; an existing occurrence is never evicted. Terminal records remain available to late joiners. No local `GiveGameTaskToActor`, `SetTaskState`, inventory grants, arbitrary text, paths or script evaluation from packets.
* When a session limit is reached, new records of that type are not admitted; updates to admitted records continue. Level reload/reconnect rebuilds from the current host state. See [wire protocol and limits](campaign-wire-v12.md).

## Headless checks (no game assets)

Build and run the [transport suite](../README.md#build-from-source) with `OXRMP_ENET=ON`. The three-process `bridge_runtime_smoke` tests real bridge calls, local ENet, first join/rejoin and guest HUD projection. `campaign_process` covers a host and three clients with late join, revision/retirement and reconnect. Portable HUD tests check identity reuse, map filtering, hostility, health, ambiguous story IDs and ordered objectives.

With the [pinned source overlay](validation-0.8.0.md#what-can-be-tested-without-retail-files) applied, also run:

```sh
cmake --build build-engine --target xrGame oxrmp_check_campaign_capture oxrmp_check_actor_spatial --parallel 2
```

The native campaign test uses the real OpenXRay XML parser, task-state enum and a synthetic objective list (no campaign scripts). The engine module compiles the same capture against `CGameTask`. These checks do **not** prove two retail CoP instances have matching enemies or quest progression.
