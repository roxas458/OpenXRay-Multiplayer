<div align="center">

# OpenXRay-Multiplayer

### One Zone. Multiple Players. Endless Possibilities.

**OXRMP — a cooperative multiplayer framework for the original S.T.A.L.K.E.R. trilogy and X-Ray Engine modifications.**

[![Core tests](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/core-tests.yml/badge.svg)](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/core-tests.yml)
[![Windows x64](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/windows-native.yml/badge.svg)](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/windows-native.yml)
[![Linux native](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/native-build.yml/badge.svg)](https://github.com/roxas458/OpenXRay-Multiplayer/actions/workflows/native-build.yml)

![Development](https://img.shields.io/badge/version-0.15.0--dev-64748b)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)
![ENet](https://img.shields.io/badge/network-ENet-64748b)
[![MIT (OXRMP code)](https://img.shields.io/badge/OXRMP%20code-MIT-2ea44f)](LICENSE)

[Overview](#overview) · [Compatibility](#compatibility) · [Architecture](#architecture) · [Build](#build-from-source) · [Roadmap](#roadmap) · [Русский](docs/README.ru.md)

</div>

> [!IMPORTANT]
> **Experimental CoP 1.6.02 build.** A user confirmed that a remote character was visible in a two-copy Windows test. Later playtesting exposed stale clothing and incorrect or absent prop visuals. The new changes need a Windows test with the same v18 build on both machines.

**Development branch: 0.15.0-dev — Authoritative Shared World & Drop-in Campaign (wire v18).** The intended campaign is for up to four people (one host and three guests), with one canonical host world, one current location for the party, and separate personal inventories. `main` now tracks development checkpoints, not a proven retail stable release. The standard overlay remains a limited experimental mod. The distinct, explicitly opted-in, matched 12-option native developer kit now contains source integrations for a physically solved managed guest, canonical NPC/world presentation, shared dialogue and journal, restricted actual supply actions (healing, ordinary ground/box pickup, stock consumables and reviewed original medkit/bandage hand-in), passive novice outfit pickup, confirmed multi-stage and repeatable original quest progress, supported stock anomaly/projectile condition effects, coordinated checkpoints and rejoin. These are **source implementations, not a confirmed retail campaign**. Earlier Windows native compilation succeeded on a previous revision; current sources require the user's manual Windows build and two-window acceptance test. Native guest weapons/equipment, complete AI/combat interactions, arbitrary original script effects, full emission mechanics and campaign completion are still unverified or incomplete. Do not mix the two build modes or infer stock Ready from a network acknowledgment.

**Four-player source integration:** the native role path stages each additional body only after exact party, custody, solver/ACK and physical resource checks. Exact owner-specific medicine and food/antirad effects plus inventory refresh now have a separate multi-guest lane; shared world item, equipment and combat mutations remain fenced in a multi-guest session. No matching four-player Windows build or campaign playthrough has been verified; see [manual acceptance](docs/campaign-acceptance-ru.md).

**Connection scope:** the standard overlay's trusted private LAN Host/Join menu is a different, legacy path. Managed gameplay still uses the verified same-PC package and loopback transport. The Windows persistent-guest frontend now has a separate remote campaign path: choose Host + Shared Campaign in the menu, start/load the original game and make a stock save, then open the preflight on an explicit private LAN address. The actual native host endpoint owns a separate authenticated private-LAN checkpoint listener, retired with the precise local owner, world or save generation. The host can issue distinct invitations for up to three guests and reuse durable member IDs; the guest can explicitly reconnect with one matching saved member or paste its own invitation. Independent installed-resource comparison, authenticated checkpoint transfer into a private guest cache, and a one-use restricted native scene route are implemented. The latter acquires local map geometry with the original renderer under a separate authenticated, bounded loading reservation and requires a fresh post-load challenge before requesting native handoff; old liveness receipts cannot revive after a slow load. The native host now also checks authenticated guest requests against its actual private custody group (or a truly pristine namespace) and prepares an immutable per-member startup source without minting an actor or inventory. A marked launcherless host can make a new exact common checkpoint after a verified stock location transition if no guest custody group would be lost. **It does not load an untrusted remote stock save, create a playable remote actor, activate multiplayer Ready, or provide encrypted Internet transport.** The authenticated guest must also verify the actual canonical live host snapshot, including the native NPC census and journal, before the existing host-side pending stock Body can be placed and armed on that precise Link. The separate signed movement/solved-feedback lane requires genuine native role and installed body receipts. Reusing the existing managed character for full remote gameplay still requires the actual role admission and guest frontend integration; no two-PC Windows runtime acceptance has been performed.

**CoP 1.6.02 original-source compatibility:** [timed vanilla surge](docs/vanilla-cop-surge-local-ru.md), [personal survival persistence](docs/original-cop-guest-pstor.md), [private stock consumables](docs/cop-private-supplies-ru.md), and [private weapon/ammo registration evidence](docs/retail-cop-factory-identity.md), and [private outfit/Echo class identity](docs/cop-private-equipment-ru.md). The latest source checkpoint also fixes the live native session's former menu deadline, preserves stock NPC sight during firing, and expands original dialogue support. The original game files are not included.

[OMP Integration & Native Cooperative Runtime — source and license audit](docs/omp-integration-reference-ru.md) · [Current managed feature and acceptance matrix (Russian)](docs/native-guest-feature-matrix-ru.md) · [Manual Windows native kit and two-window test](docs/windows-managed-contact-local-ru.md). GitHub Actions are manual-only; commits do not trigger builds. Linux is deferred while Windows CoP is the primary target.

**Feature branch: 0.14.0-dev — Shared World & Cooperative Continuity (wire v17).** Builds on the 0.13 campaign and party rollback. Two-way dropped-supply world meshes, longer guest dialogue lists, recycled host A-Life observation slots, host shelter objectives on guest maps, and reliable final NPC pose repair. [Two-window acceptance guide (Russian)](docs/coop-0.14-ru.md). These are incremental native features, not a fully host-authoritative campaign or an in-game-validated release.

**0.13.0-dev · Shared Campaign and Party Checkpoints.** [Campaign and rollback verification status](docs/shared-campaign-0.13.md).

**0.12.0-dev · Party presentation and player feedback (wire v15).** Equip and remove a suit, toggle an attachment on a pistol, draw a detector or turn on the head torch: the remote presentation now follows the observed item state rather than a pooled mesh's defaults. Players can use a nickname in the Cooperative menu; aiming at a teammate shows the party card. Dialogue, environment presentation and high-latency motion have separate tests. [Two-PC test procedure and exact limits](docs/coop-0.12.md).

In the legacy overlay, the host NPC name/position display, **Left Alt + J** party quest journal, separate verified saves and route agreement remain available; that mode does not make guest A-Life or independent inventories host-authoritative. [Previous party controls](docs/coop-0.11.md) · [Menu](docs/cooperative-menu.md). Use matching v18 builds on this branch; v17 and older peers cannot join.

## Overview

OpenXRay-Multiplayer is an independent fan project that aims to bring cooperative campaign play to the classic S.T.A.L.K.E.R. games through a shared multiplayer core and game-specific engine adapters. The long-term goal is to support compatible X-Ray-based modifications without merging incompatible engine trees or requiring a single universal game-data format.

The current development target is Call of Pripyat 1.6.02 using a pinned OpenXRay 1.6 revision. Shadow of Chernobyl, Clear Sky and mod-specific engines will receive separate validation and adapters.

### Legacy overlay and transport baseline

For the newer opt-in managed developer kit, use the [current feature matrix](docs/native-guest-feature-matrix-ru.md) above. This table describes the previously tested ordinary overlay/core path, not the current managed native source integrations.

| Subsystem | Development status |
| :--- | :--- |
| Session management, versioned protocol and server-issued player IDs | Implemented; automated core tests |
| ENet local/private LAN transport | Implemented; same-machine tests passed |
| Connection recovery | Verified in host/two-client transport tests (not a campaign playtest) |
| Position, body heading, look and locomotion replication | Protocol v18; adaptive buffering, dedicated motion channels, late entry and reliable final snapshot repair |
| Interpolation, stale sample expiry and participant lifecycle | Implemented; regression tests |
| Remote model display through OpenXRay | Visible in a user two-copy test; updated outfit, held item, detector and torch need retail validation |
| Idle/movement animation selection | Experimental, model-dependent |
| Native Windows x64 and Linux integration | Windows build for this revision still requires VS2022 validation; [native checks](docs/validation-0.8.0.md) |
| Host online stalkers, mutants and PDA task/objective HUD | Translated host names, HP/corpse markers and [recycled observation slots](docs/alife-incarnations.md); guest AI remains independent |
| Radar/PDA markers and item hand-off | Live teammate markers and host shelter objective; no actual transfer between solo inventories. [Details](docs/coop-map-handoff.md) |
| Ground items | [Two-way world meshes for six stock supplies](docs/ground-loot-playtest-ru.md); owner pickup retracts view, cross-inventory pickup not implemented |
| Shared Campaign | [Paged host dialogues](docs/shared-dialogue-pages-ru.md), verified party checkpoints and rollback; independent guest saves remain |
| Player contact and held third-person prop | Local movement blocker and installed weapon mesh; model-dependent |
| Full remote actors, shared AI/combat and interchangeable solo saves | Not implemented |
| Internet multiplayer and public matchmaking | Not implemented |

In the legacy overlay the remote representation is a presentation proxy with local player-contact response, not a campaign CActor or shared physics body. The separate developer kit is progressively integrating a managed real host-side actor; see the acceptance matrix above. The session core supports up to eight participants, but real gameplay with that number has not been validated. LAN is intended for trusted local networks only; authentication and encryption are not implemented.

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
| 0.8.0 | Remote actor visibility and native query bodies on OpenXRay 1.6 | Source and manual Windows build; two-copy Windows visibility reported |
| 0.9.0-dev | World and campaign monitor | Opt-in online NPC/mutant and PDA state mirror; not guest-side AI or quest execution |
| 0.10.0-dev | Co-op interactions | Native held props, player movement blocker and host-authorized shared dialogue |
| 0.11.0-dev | Host world presentation and campaign coordination | v14 movement, matched names, party journal, checked checkpoints and native route consent |
| 0.12.0-dev | Party presentation, environment and player feedback | Native build; retail validation pending |
| 0.13.0-dev | Shared Campaign & Party Checkpoints | Windows build passed; retail quest/rollback test pending |
| 0.14.0-dev | Shared World & Cooperative Continuity | Development candidate; retail validation pending |
| 0.15.0-dev | Authoritative world and drop-in foundation | Development; native drop-in not enabled |
| Future | True unified AI, inventory, combat and world simulation; additional adapters | Planned |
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
