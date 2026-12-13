# OpenXRay-Multiplayer (OXRMP)

**0.4.1-dev — Native Runtime Validation & Remote Player Stability**

Independent, non-commercial fan project led by roxas458. Not affiliated with GSC Game World or OpenXRay.

Goal: cooperative campaigns for the original S.T.A.L.K.E.R. trilogy and compatible mods. No playable cooperative engine build exists yet.

## Implemented source
- C++17 session admission and versioned binary control protocol.
- Optional ENet private LAN listener/client, server-issued session IDs, admission, presence/readiness and position/look replication.
- Experimental OpenXRay 1.6 source overlay; previous 0.4.0 Linux xrGame build passed, new version pending validation.
- Original source references retained as pinned Git submodules.

## Standalone build
```sh
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```
For transport tests, initialize only the reviewed ENet dependency and configure a separate build:
```sh
git submodule update --init third_party/enet
cmake -S . -B build-net -DOXRMP_ENET=ON
cmake --build build-net --config Debug
ctest --test-dir build-net -C Debug --output-on-failure
```

See [native test guide](docs/native-test.md), [RayLink review](docs/raylink-audit.md), [adapter status](adapters/README.md), and [third-party attribution](THIRD_PARTY_NOTICES.md).

See [player replication status](docs/player-replication.md). Experimental visual proxies are implemented in the native overlay, not full actors. See [proxy and LAN test guide](docs/remote-proxies.md). No third-party history rewritten. No game assets or combined binaries distributed. Public Internet, actual actor/world replication and automatic mod hashing are not implemented.
