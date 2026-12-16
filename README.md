<div align="center">

# OpenXRay-Multiplayer

### One Zone. Multiple Players. Endless Possibilities.

**OXRMP — a cooperative multiplayer framework for the original S.T.A.L.K.E.R. trilogy and X-Ray Engine modifications.**

[![Core tests](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/core-tests.yml/badge.svg)](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/core-tests.yml)
[![Windows x64](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/windows-native.yml/badge.svg)](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/windows-native.yml)
[![Linux native](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/native-build.yml/badge.svg)](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/native-build.yml)

![Development](https://img.shields.io/badge/version-0.8.0--dev-64748b)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)
![ENet](https://img.shields.io/badge/network-ENet-64748b)
[![MIT (OXRMP code)](https://img.shields.io/badge/OXRMP%20code-MIT-2ea44f)](LICENSE)

[Overview](#overview) · [Compatibility](#compatibility) · [Architecture](#architecture) · [Build](#build-from-source) · [Roadmap](#roadmap) · [Русский](docs/README.ru.md)

</div>

> [!IMPORTANT]
> **Experimental development — not a playable cooperative release.** The previous 0.4.1 modified Windows x64 solution and Linux xrGame compiled successfully. The 0.4.2 core CI passed; the 0.4.2 native builds also passed; in-game validation is a separate milestone. A real Call of Pripyat test confirmed client admission and host position reception, but the remote character was not visible. Version 0.4.3 addresses model creation and rendering diagnostics; its Windows and Linux builds passed, but the fix still requires in-game verification. Version 0.4.4 adds transient connection recovery and fresh session state on reconnect. Version 0.4.5 adds wire protocol v4 with independent body heading, locomotion and directional animation state. Version 0.5.0 adds protocol v5 appearance fingerprints and reliable short-action messages, plus per-player model replacement. Version 0.5.1 adds a session-owned remote actor wrapper, three read-only equipment slots, geometric overlap and native static ground queries. Version 0.5.2 introduces a private token registry, contact transitions, local outfit-to-model fallback, and an opt-in native CGameObject/CCF_Shape query body. Version 0.5.3 adds protocol v7 observational health, opt-in private CPHMovementControl allocation without a solver body, and a standalone revisioned door/container state model. Version 0.5.4 adds protocol v8 with host-owned catalog states, revision-checked interaction requests, late-join snapshots and a bridge API. Version 0.5.5 adds an opt-in native world catalog matching exact level/name/section/visual, host observation of animated door endpoints and inventory-box flags, client-side application through stock engine APIs, and local container-content diagnostics. Version 0.5.6 adds wire protocol v9, host-owned logical item transfers for explicitly registered synthetic items, and native container section-count snapshots with local comparison. Version 0.5.7 adds protocol v10 with opt-in native observation of successful actor ownership events, host inventory/ground item records, item condition and retirement on destruction. Clients receive read-only native snapshots and late-join recovery. Version 0.5.8 adds protocol v11 ground positions, unique native identity matching, terminal retirement records and an explicit host-only native test-item spawn path. Native client inventory mutation, remote item spawning, actual inter-player transfers, shared inventory UI and active physics response remain unimplemented. These hooks are uncompiled and untested. Version 0.6.0 consolidates the game-frame/teardown adapter, filters unready peers, sends recent pose snapshots on ready, fixes logical item recovery, tightens local mesh and level bounds checks, and makes native world application separately opt-in. Registered remote CActor and active physics remain pending. Version 0.6.2 adds read-only preflight checks, packet ownership and validation improvements, true ready-state gating and model/animation lifecycle fixes. Both peers must use the same build. Builds and tests are manual-only; the latest changes are not compiled or tested yet. No verified cooperative gameplay or full game release is available yet. An experimental single-DLL overlay is prepared by Windows CI; see the test instructions and latest artifacts. Workflow badges reflect the latest runs, not runtime compatibility.

## Overview

OpenXRay-Multiplayer is an independent fan project that aims to bring cooperative campaign play to the classic S.T.A.L.K.E.R. games through a shared multiplayer core and game-specific engine adapters. The long-term goal is to support compatible X-Ray-based modifications without merging incompatible engine trees or requiring a single universal game-data format.

The current development target is Call of Pripyat 1.6.02 using a pinned OpenXRay 1.6 revision. Shadow of Chernobyl, Clear Sky and mod-specific engines will receive separate validation and adapters.

### Current capabilities

| Subsystem | Development status |
| :--- | :--- |
| Session management, versioned protocol and server-issued player IDs | Implemented; automated core tests |
| ENet local/private LAN transport | Implemented; same-machine tests passed |
| Connection recovery | 0.4.4 source implementation; tests added, not run |
| Position, body heading, look and locomotion replication | Protocol v4 source implementation; tests added, not run |
| Interpolation, stale sample expiry and participant lifecycle | Implemented; regression tests |
| Remote model display through OpenXRay | Experimental visual proxy; not verified in-game |
| Idle/movement animation selection | Experimental, model-dependent |
| Native Windows x64 and Linux integration | Previous build verified; see Actions for latest |
| Full game actors, inventory, NPC/A-Life, quests and shared saves | Planned |
| Internet multiplayer and public matchmaking | Not implemented |

The current remote representation is a render-only proxy, not a fully interactive game actor. The session core supports up to eight participants, but real gameplay with that number has not been validated. LAN is intended for trusted local networks only; authentication and encryption are not implemented.

## Compatibility

| Game / engine family | Target |
| :--- | :--- |
| **Call of Pripyat — X-Ray 1.6** | Primary experimental target |
| **Clear Sky — X-Ray 1.5** | Planned dedicated adapter |
| **Shadow of Chernobyl — X-Ray 1.0 / OGSR** | Planned dedicated adapter |
| **Call of Chernobyl / Anomaly / GAMMA** | Future mod compatibility research |
| **Other X-Ray-based modifications** | Evaluated individually |

A listed game or modification is not a claim of working compatibility.

## Architecture

```mermaid
flowchart TD
    H["Host"] <-->|ENet| N["OXRMP session and replication core"]
    C["Client"] <-->|ENet| N
    N --> B["OpenXRay 1.6 native bridge"]
    B --> V["Remote visual proxies"]
    V --> R["OpenXRay renderer"]
    N -. future .-> A["X-Ray 1.0 / 1.5 adapters"]
    N -. future .-> M["Mod compatibility adapters"]
```

The core owns session admission and wire-format validation. ENet provides transport. The native bridge samples the local character and updates independent remote visual proxies; it does not yet replicate the campaign simulation.

### Repository layout

| Directory | Contents |
| :--- | :--- |
| [core/](core/) | Original C++ session, protocol and interpolation logic |
| [net/](net/) | ENet endpoint and connection management |
| [adapters/](adapters/) | Engine integration, including the OpenXRay native bridge |
| [engines/](engines/) | Eight pinned upstream engine references |
| [upstream/](upstream/) | Three multiplayer research references |
| [third_party/](third_party/) | Five external library references |
| [tests/](tests/) | Unit, loopback and two-process smoke tests |
| [tools/](tools/) | Source overlays, build and playtest scripts |
| [docs/](docs/) | Architecture, compatibility and validation documentation |
| [.github/workflows/](.github/workflows/) | Windows/Linux build and test automation |

### Why the repository looks smaller than the engine

The 16 external repositories are attached as **Git submodules**, not copied into the main commit history. GitHub displays pinned references instead of thousands of upstream files. This is intentional: it keeps upstream history, attribution and licenses intact. Some references are research candidates and are not linked into the active build. A normal ZIP of this repository does not include their source trees.

See [the full upstream catalog](THIRD_PARTY_NOTICES.md) for all projects and exact revisions.

## Build from source

Requirements for the standalone core: Git, CMake 3.16+, and a C++17 compiler. Python 3 enables the separate-process smoke test.

```sh
git clone https://github.com/roxas458/OpenXRay-Multiplayer.git
cd OpenXRay-Multiplayer
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

For the experimental network tests, initialize only the required reviewed ENet dependency:

```sh
git submodule update --init third_party/enet
cmake -S . -B build-net -DOXRMP_ENET=ON
cmake --build build-net --config Debug
ctest --test-dir build-net -C Debug --output-on-failure
```

For the native engine, review upstream terms and dependency notices before initializing the pinned OpenXRay tree or building its nested dependencies.

| Guide | Purpose |
| :--- | :--- |
| [Windows x64 build](docs/windows-build.md) | Visual Studio 2022 native build |
| [Local ZIP packaging](docs/playtest-packaging.md) | One-command Windows build and local test kit |
| [Experimental overlay](docs/overlay-playtest.md) | Minimal mod DLL and matching upstream build |
| [Native integration](docs/native-test.md) | Engine overlay and test configuration |
| [First Windows playtest](docs/playtest-0.4.2.md) | Local test kit and diagnostics |
| [Remote proxies and LAN](docs/remote-proxies.md) | Current limitations and test scope |
| [Actions](https://github.com/roxas458/OpenXRay-Multiplayer/actions) | Build and automated validation results |

A legal copy of the supported game is required for in-game testing. Game archives and proprietary game assets are not included. Do not expose the experimental server to the Internet.

## Roadmap

| Milestone | Focus | Status |
| :--- | :--- | :--- |
| 0.1.0 | Source references and session foundation | Implemented |
| 0.2.0 | Native integration and network core | Implemented |
| 0.3.0 | Player state replication | Implemented in core |
| 0.4.0–0.4.2 | Visual proxies and native build validation | In development |
| 0.4.3 | First in-game connection and remote rendering fix | In development; visual retest pending |
| 0.5.0 | NPC and A-Life synchronization | Planned |
| 0.6.0 | Unified native runtime and integration audit | Source integration |
| 0.6.2 | Pre-build validation and stability | Source integration; manual build pending |
| 0.7.0 | Quest, dialogue and campaign state | Planned |
| 0.8.0 | Trilogy and mod-specific adapters | Planned |
| 0.9.0 | Launcher and stability | Planned |
| 1.0.0 Alpha | First experimental cooperative release | Goal |

Milestones are development goals, not release dates or guarantees. See [CHANGELOG.md](CHANGELOG.md) for the recorded changes.

## Development & credits

**Project founder and maintainer:** [roxas458](https://github.com/roxas458).

OXRMP builds on the work of GSC Game World, the OpenXRay community, ENet and other upstream projects. Their work remains separately attributed. Reference projects such as RayLink and the other engine forks are not presented as original OXRMP code or as fully integrated dependencies.

For a reproducible issue report, include the OXRMP commit, game version, operating system, relevant log excerpts and steps to reproduce. Do not attach private information or proprietary game archives. Use [GitHub Issues](https://github.com/roxas458/OpenXRay-Multiplayer/issues).

## License

The **original OXRMP code** is offered under the [MIT License](LICENSE), only to the extent that the project has rights to license it. This does not relicense upstream X-Ray/OpenXRay code, submodules, third-party SDKs, game resources or any incorporated third-party material. Each remains subject to its own terms. See [license scope](LICENSE_SCOPE.md) and [third-party notices](THIRD_PARTY_NOTICES.md).

The combined engine is an independent non-commercial fan project. Review the applicable upstream licenses and GSC Game World [EULA](https://www.gsc-game.com/eula/) and [fan content guidelines](https://www.gsc-game.com/guidelines/) before distributing any combined build.

---

<div align="center">

**OpenXRay-Multiplayer · OXRMP**

Independent fan project. Not affiliated with GSC Game World or the OpenXRay team.

</div>

0.7.0-dev adds transport continuity during transient actor unavailability, trusted visual fallback recovery, and a two-process bridge regression. Native gameplay validation remains pending.

0.8.0-dev adds experimental isolated native spatial registration and query bodies, actor lifetime reconciliation and animation retry. It does not create remote CActor instances or enable dynamic collisions. See [native actor foundation](docs/validation-0.8.0.md).
