# OpenXRay Multiplayer (OXRMP)

**0.1.0-dev — Source Integration & Session Foundation**

Independent, non-commercial fan project led by roxas458. Not affiliated with GSC Game World or the OpenXRay team.

Goal: cooperative campaigns for the original S.T.A.L.K.E.R. trilogy and compatible X-Ray modifications. No playable cooperative engine build exists yet.

## Source layout
- `engines/`: upstream engine snapshots, separate Git submodules.
- `upstream/`: existing multiplayer implementations, research only pending audit.
- `third_party/`: candidate external libraries.
- `core/`: original transport-independent session validation code.
- `tests/`: standalone tests.

See [source catalog](THIRD_PARTY_NOTICES.md) and [architecture](docs/architecture.md). Upstream sources retain original authorship, history, and licenses. No upstream code is relicensed by this repository.

## Build standalone core (no game or dependencies needed)

```sh
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

The test target exercises in-memory session admission only. It is not a network server or game adapter.

## Optional source checkout
After reviewing the upstream license and code, fetch a selected reference:
```sh
git submodule update --init engines/openxray16
```
Nested dependencies are intentionally not fetched automatically. No assets, builds, or third-party code bundles are distributed here. Do not run external build scripts before reviewing them.
