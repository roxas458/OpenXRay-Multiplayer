# Windows playtest packaging 0.4.2.1

This is a packaging revision of the 0.4.2-dev engine, not a new game-runtime release. Prior 0.4.2 Windows, Linux and core workflows passed. The new packaging step still requires validation.

The CI workflow creates and checks a temporary local ZIP on the runner. It does not upload the full kit. The experimental overlay workflow stages only the modified xrGame.dll with source references, license notices and test scripts; the matching upstream base is obtained directly from its author. See [overlay test instructions](overlay-playtest.md). A local build creates the same type of ZIP on your own computer, without accessing installed game files.

Requirements: Windows x64, Visual Studio 2022 Desktop development with C++, Git, CMake, Python 3 and NuGet CLI on PATH. Use a fresh clone.

Run from PowerShell:

~~~powershell
git clone https://github.com/roxas458/OpenXRay-Multiplayer.git
cd OpenXRay-Multiplayer
.\tools\build-playtest.ps1
~~~

If PowerShell policy blocks the script, inspect it and follow your machine's approved script execution policy; do not disable security controls. If any build step fails, keep the error and do not install incomplete outputs.

The resulting directory and ZIP are under playtest-local/. This is a local test kit, not a public release. Keep all notices and use a legally installed game. Follow [first playtest instructions](playtest-0.4.2.md) for installing into separate game copies and launching the host and client. No installed game files are modified by the build script.
