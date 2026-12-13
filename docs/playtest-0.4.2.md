# First Windows playtest — OXRMP 0.4.2-dev

## Verified prior version
0.4.1 Windows Release x64 full solution compiled (run 49148024139); linker included oxrmp_net.lib, oxrmp_core.lib, enet.lib; xrEngine.exe and xrGame.dll produced; 0 errors, 53 warnings. Linux patched xrGame passed run 49148024157. Five core tests plus a private IPv4 same-machine test passed run 49148055332. No actual game launch was verified.

## Local build and test kit
Review upstream license and third-party requirements. The Windows workflow builds the executable and DLLs but does not publish combined binaries. Follow docs/windows-build.md or the commands in .github/workflows/windows-native.yml locally with VS2022, Python, CMake and NuGet. After success, run tools/prepare-playtest.ps1 from PowerShell (7z on PATH). It stages only local build outputs and the upstream compatibility patch and notices; it does not copy installed game data. Local output is gitignored. Review dependencies and license notices before any distribution; this kit is not a public release.

Prepare two separate writable copies of a legally installed unmodified Call of Pripyat 1.6.02, keeping the original untouched. Install the staged bin, patches and fsgame.ltx in each copy following upstream OpenXRay instructions. Do not mix existing incompatible engine DLLs; retain backup copies of original files. Keep _appdata_ isolated per copy. Do not use valuable saves. Run tools/start-playtest.ps1 from separate PowerShell sessions with -Mode host/client and -GameRoot pointing to the appropriate copy. Default address is loopback. For a trusted private LAN use the same host's private IPv4 on both, no Internet exposure. Same manifest label and same game build/data required. No authentication or encryption.

Load the same level with the host first, then client. Record whether each side sees a remote model, then move, turn, stop, disconnect and reload. Record missing models, frozen animation and crashes separately. A log marker alone is not proof of visible rendering. Save data, AI and quests are independent.

## Diagnostics
Find each OpenXRay log under its own _appdata_/logs. Run tools/collect-playtest.ps1 with -HostLog, -ClientLog, -Output. Review summary before sharing. Also record Windows version, GPU, game version, commit SHA, and observations (do not include personal data or full save archives). If startup crashes before OXRMP markers, review original log locally and share only relevant error excerpts.

## Automated checks
process_smoke runs two distinct programs using synthetic position values, not the game. Existing unit/loopback tests remain. Windows workflow validates the produced native binaries but cannot perform an interactive gameplay test without game data and a graphics environment.
