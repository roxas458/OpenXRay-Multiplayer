# Upstream attribution and review status

The root [MIT license](LICENSE) covers original OXRMP contributions only. See [LICENSE_SCOPE.md](LICENSE_SCOPE.md) for the distinction between original code and upstream material. This catalog is not a declaration that all references are integrated or cleared for redistribution.

Each source remains a separate Git repository. The URLs and revision pins below are reference links, not a declaration of license compatibility or permission to redistribute a combined build. Original notices and history must be retained. X-Ray code is generally subject to GSC Game World non-commercial terms; verify the exact license and any separately licensed files at every pinned revision. Review transitive dependencies as well. If a license cannot be established, do not copy, modify or distribute that component. No upstream source has been merged into the OXRMP core.

| Path | Original project | Pinned revision | Status |
|---|---|---|---|
| engines/openxray16 | [OpenXRay/xray-16](https://github.com/OpenXRay/xray-16) | [e973013044fd](https://github.com/OpenXRay/xray-16/commit/e973013044fd9afcfa4eb214a811988d14b71a0d) | Active native source overlay; complete license review pending |
| engines/openxray10 | [OpenXRay/xray](https://github.com/OpenXRay/xray) | [d7b23596a703](https://github.com/OpenXRay/xray/commit/d7b23596a70374d8a7ffda0e98852f93ce985182) | Pending complete license and build review |
| engines/ogsr | [OGSR/OGSR-Engine](https://github.com/OGSR/OGSR-Engine) | [68fbac8a952c](https://github.com/OGSR/OGSR-Engine/commit/68fbac8a952c27623831785abfca7e3dcbc13730) | Pending complete license and build review |
| engines/ixray16 | [ixray-team/ixray-1.6-stcop](https://github.com/ixray-team/ixray-1.6-stcop) | [f190aaf9a72c](https://github.com/ixray-team/ixray-1.6-stcop/commit/f190aaf9a72cde0a093433d03c0930ba0431f7ce) | Pending complete license and build review |
| engines/ixray15 | [ixray-team/ixray-1.5-stcs](https://github.com/ixray-team/ixray-1.5-stcs) | [c5c50b1d8ac4](https://github.com/ixray-team/ixray-1.5-stcs/commit/c5c50b1d8ac4af54abd0457763f1481f7319a1e0) | Pending complete license and build review |
| engines/monolith | [themrdemonized/xray-monolith](https://github.com/themrdemonized/xray-monolith) | [6082a14506f6](https://github.com/themrdemonized/xray-monolith/commit/6082a14506f6f5459081165dd5744d2e3b3a75c3) | Pending complete license and build review |
| engines/coc | [revolucas/CoC-Xray](https://github.com/revolucas/CoC-Xray) | [551dfba68192](https://github.com/revolucas/CoC-Xray/commit/551dfba681928b7a1292949cb2156c24174d96d6) | Pending complete license and build review |
| engines/gunsxray | [gunslingermod/GunsXRay](https://github.com/gunslingermod/GunsXRay) | [4fd762f6f95c](https://github.com/gunslingermod/GunsXRay/commit/4fd762f6f95c75aba1e4dbb84282e0112fcc819c) | Pending complete license and build review |
| upstream/raylink | [stormie-labs/RayLink-Engine](https://github.com/stormie-labs/RayLink-Engine) | [d93cb50cddea](https://github.com/stormie-labs/RayLink-Engine/commit/d93cb50cddead4ecfb1858665d47d0975586f3c3) | Pending complete license and build review |
| upstream/xrayforge | [PipoPudinPG1/xrayforge](https://github.com/PipoPudinPG1/xrayforge) | [a6e73bca452a](https://github.com/PipoPudinPG1/xrayforge/commit/a6e73bca452ad31e43a3d6b4c4d9a4638a1aea61) | Pending complete license and build review |
| upstream/zone | [AnarchadiaMC/Zone](https://github.com/AnarchadiaMC/Zone) | [1eb99802b41e](https://github.com/AnarchadiaMC/Zone/commit/1eb99802b41e525f3896d710dee881f67c7e8fa9) | Pending complete license and build review |
| third_party/gns | [ValveSoftware/GameNetworkingSockets](https://github.com/ValveSoftware/GameNetworkingSockets) | [27706bd740db](https://github.com/ValveSoftware/GameNetworkingSockets/commit/27706bd740db333167f4c6b7f7bf7723479f8aaa) | Pending complete license and build review |
| third_party/enet | [lsalzman/enet](https://github.com/lsalzman/enet) | [5a9c537fd464](https://github.com/lsalzman/enet/commit/5a9c537fd464b3c6d3c55e1d3bd47588faf71b42) | Active transport dependency; complete license review pending |
| third_party/luajit | [LuaJIT/LuaJIT](https://github.com/LuaJIT/LuaJIT) | [b82d612fe6d4](https://github.com/LuaJIT/LuaJIT/commit/b82d612fe6d4d9901e63cb9fb9d7ddd201b03180) | Pending complete license and build review |
| third_party/flatbuffers | [google/flatbuffers](https://github.com/google/flatbuffers) | [89d2520b01ba](https://github.com/google/flatbuffers/commit/89d2520b01ba87053b4bf37a76bcc8b4f4c132a9) | Pending complete license and build review |
| third_party/imgui | [ocornut/imgui](https://github.com/ocornut/imgui) | [f81df82ba56d](https://github.com/ocornut/imgui/commit/f81df82ba56d69b58adf881525f1f0ca980c3677) | Pending complete license and build review |

RayLink also has a separate script/config layer; review it independently before integrating it. xrMPE is not included because no public full source was established. No proprietary game data is provided. All third-party trademarks and copyrights belong to their respective owners.

The OMP/x64/gamedata and Shadow of COOP research-only references, exact license boundaries, and independently authored adaptations are tracked in [OMP integration reference audit](docs/omp-integration-reference-ru.md). No source or game assets from those references are imported by this stage.
