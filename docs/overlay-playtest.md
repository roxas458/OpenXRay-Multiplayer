# OXRMP 0.10.0-dev — experimental Windows overlay

Unofficial, non-commercial fan modification for the original Call of Pripyat 1.6.02. Not affiliated with GSC Game World or OpenXRay. No original retail game assets, executable, unrelated SDK DLLs or full engine package are included in this overlay. The single modified binary is xrGame.dll, built from the pinned OpenXRay source and original OXRMP/ENet changes. It is not a standalone game.

## Required base

Obtain the original OpenXRay Release x64 package from the upstream project, **not** an unrelated nightly:

- Source: https://github.com/OpenXRay/xray-16/commit/e973013044fd9afcfa4eb214a811988d14b71a0d
- Upstream build: https://github.com/OpenXRay/xray-16/actions/runs/45090650370
- Artifact: **OpenXRay.Release x64 (github-6848).7z**, https://github.com/OpenXRay/xray-16/actions/runs/45090650370/artifacts/14780814377

GitHub sign-in is required for Actions artifact downloads. Artifacts expire; do not substitute a different build if unavailable. Use the local build script from the source repository instead.

## Test

1. Close the game. Keep the original legal retail installation untouched. Prepare separate writable test copies.
2. Extract the upstream ZIP, then the inner 7z archive. Install its bin, patches and fsgame.ltx into a test copy using upstream instructions. Check ordinary OpenXRay startup before applying OXRMP.
3. Save a backup of the upstream xrGame.dll, then copy this overlay's bin/xrGame.dll into the test copy's bin directory. Use identical builds in both copies. Do not mix other engine versions or replace unrelated DLLs.
4. Start the host and client using the included start-playtest.ps1 in PowerShell, with -Mode host/client and -GameRoot set to the respective copy. Default address is 127.0.0.1. Use separate _appdata_ directories and test saves. Load the same level. Do not expose the server to the Internet.
5. Check appearance, movement, animation and disconnect behavior. Save both logs with collect-playtest.ps1. If startup fails, restore the backed-up upstream DLL and report the error; the previous 0.4.2.1 DLL started and connected on the user's retail game, but visible rendering remains unverified. Retest the 0.6.2 DLL in both copies after a manual build. Transient transport failures retry with bounded backoff; explicit rejection requires level reload. Protocol v11 requires identical OXRMP builds on both peers. Optional -ModelCatalog takes a semicolon-separated list of trusted, locally installed actor mesh names; unknown remote IDs keep the local fallback. The new source is not yet validated.

## Notices

Original OXRMP contributions: MIT (OXRMP-LICENSE.txt). Upstream OpenXRay and ENet notices are included. Original game rights and applicable third-party terms remain unchanged. The modification is intended only for non-commercial use with a legally installed original game, consistent with https://www.gsc-game.com/guidelines/ and https://www.gsc-game.com/eula/. Full combined-engine redistribution is not being attempted and a complete dependency licensing review remains outstanding. Do not redistribute unrelated SDKs or game assets.

Source: https://github.com/roxas458/OpenXRay-Multiplayer . See BUILD-INFO.txt and SHA256SUMS.txt.

Optional experimental `-NativeObjects` enables a private CGameObject/CCF_Shape query body. Do not enable until normal rendering and core/native validation pass. No physical response or global object registration is implemented.

Optional `-NativeMovement` implies `-NativeObjects` and allocates an inactive native character controller. Do not enable until the default and native query modes are validated. No solver body or physical response is enabled.

Protocol v11 now has an optional explicit native catalog. See validation-0.5.5.md in source for discovery, identity format and limitations. Default launch does not bind or modify doors/containers. The network regression harness still uses synthetic entries.

Protocol v11 also mirrors selected container section counts for diagnostics. These snapshots never add, remove or move retail items; logical item transfers are only available for explicitly registered synthetic entries in the network API. See validation-0.5.6.md.

Optional -NativeInventory observes real host inventory and pickup/drop events. Clients receive read-only item records; no network-driven retail transfers. See validation-0.5.7.md.

Optional host-only -SpawnTestSection with -NativeInventory requests one tagged native test item using an explicitly selected non-quest local inventory section. Use only a disposable save, after a manual build and normal runtime validation. No client item creation or ownership replay. See validation-0.5.8.md.

0.6.0: -WorldCatalog alone observes/compares states. Native client world mutation additionally requires -ApplyWorldState (client only, disposable save). See validation-0.6.0.md. All builds remain manual-only.

For a read-only preflight after initializing the pinned submodules: `python tools/patch_openxray.py --check` and `python tools/patch_windows.py --check`. These do not build or modify files. The Windows build remains manual-only.

0.7.0: the existing transport is serviced for short local actor outages without publishing invented poses. The default port is 29860. Verify the default launch with two windowed instances before enabling experimental options. Build/gameplay validation pending.

0.8.0: after the standard visual test passes, optional `-NativeSpatial` enables the private spatial database and query-only native body. It does not insert objects into the campaign object list. Test separately from `-NativeMovement`. See the repository's docs/validation-0.8.0.md. Windows build remains manual.

For the read-only host campaign HUD, launch both roles with `-CampaignSync`; see `campaign-0.9.md` in the kit. Do not use this DLL with a 0.8.x peer.

For the 0.10 held prop, player contact, and host-authorized quest conversation acceptance checklist, see **cooperative-menu.md**, **coop-0.10.md** and **native-shared-dialogue-0.10.md** in this overlay.
