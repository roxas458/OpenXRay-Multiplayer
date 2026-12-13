# Experimental local OpenXRay integration

1. Review upstream license and build instructions. Initialize only the required submodules:
   git submodule update --init engines/openxray16 third_party/enet
2. Initialize reviewed nested engine dependencies if required by upstream.
3. Run python tools/patch_openxray.py on a clean pinned engine checkout.
4. Configure and compile OpenXRay through its CMake build system. This overlay has not yet been compiled in an engine build.
5. On one machine start two separate game instances with separate writable game-data/save paths and legal game data. Set OXRMP_MODE=host for one, OXRMP_MODE=client for the other; set OXRMP_GAME=cop and the same OXRMP_MANIFEST=test-local on both. Start/load levels; inspect engine logs for transport startup and admission. No actors or world replication exist.
6. Restore upstream working tree after testing only if you have no other local edits: git -C engines/openxray16 restore src/xrGame/Level.cpp src/xrGame/CMakeLists.txt

The listener is strictly loopback (127.0.0.1:29860). Manifest is an operator-entered label, not a content hash. No authentication, encryption, dedicated game server, internet play, player persistence, or NPC synchronization. The host instance is a listener only, not a registered player. Do not forward ports. If two game instances cannot run, use the standalone loopback test instead.
