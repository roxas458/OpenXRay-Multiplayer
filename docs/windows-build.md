# Experimental Windows x64 validation

0.4.0 patched Linux xrGame compiled in run 49137967079; Windows and Linux core tests passed run 49137966810. That is not a two-player game test.

Windows uses the pinned upstream Visual Studio 2022 solution rather than assuming upstream CMake supports Windows. The separate workflow builds the OXRMP/ENet Release static libraries, applies the source overlay and links those libraries into xrGame.vcxproj, restores NuGet dependencies and compiles the original x64 Release solution. This workflow is experimental until green. It does not publish binaries, pending third-party license/redistribution review. Run it from Actions; inspect logs for the native DLL and executable outputs.

For a local build, follow the workflow steps with VS2022 Desktop C++, CMake, Python and NuGet. Use only a legally installed game. The test checklist in native-test.md applies. The renderer proxy still uses the local model; optional animation cycle overrides are model-dependent. No true remote actor, inventory, AI, quest sync or save sync.

For local packaging revision 0.4.2.1, see [the one-command build and ZIP guide](playtest-packaging.md). It does not publish binaries or alter installed game files.
