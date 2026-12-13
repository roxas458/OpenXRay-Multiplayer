# Experimental OpenXRay integration

1. Review upstream license and build instructions. Initialize engines/openxray16 and third_party/enet with git submodule update --init, then initialize reviewed nested engine dependencies if required by upstream.
2. Run python tools/patch_openxray.py on a clean pinned engine checkout.
3. Configure and compile OpenXRay through its CMake build system. Verify the patched xrGame workflow before runtime testing.
4. For local testing, use two independent game instances with legal game data and separate writable save/config paths. Set OXRMP_MODE=host for one, OXRMP_MODE=client for the other; OXRMP_GAME=cop and OXRMP_MANIFEST=test-local on both. Load the same level. Inspect logs and look for the experimental visual proxy.
5. For trusted private LAN testing, see remote-proxies.md. No authentication or encryption; do not expose the port to the Internet.
6. Restore upstream working tree after testing only if you have no other local edits: git -C engines/openxray16 restore src/xrGame/Level.cpp src/xrGame/Level_network.cpp src/xrGame/CMakeLists.txt

The default is loopback (127.0.0.1:29860). Manifest is an operator-entered label, not a content hash. Host is player ID 1. No full actor, NPC, quest, save or world replication exists. No engine binary or actual game test is supplied.
