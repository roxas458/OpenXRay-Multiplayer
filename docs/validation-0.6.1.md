# 0.6.1 pre-build audit

Wire v11 payload layout retained. Canonical private IPv4 input rejects leading-zero components; welcome/reject identities are checked. The decoder bounds each multi-byte read and checks exact consumption. Incoming packet ownership is exception-safe via RAII. Session readiness now requires the endpoint's sent_ready flag. New tests cover all message types, maximum hello and container packets, truncation, appended bytes, control identities, and address normalization. Tests are added but not executed.

Remote model changes preserve consumed action sequence without replaying the same short action on the new model. Failed model creation is rate-limited per remote actor, and local mesh lookups are cached per session (bounded 128 entries). The cache is reset with the scene/session; changes to installed assets require reloading. A failed model is not treated as a confirmed visible actor. The private collision form and inactive controller are unchanged. No full actor, active physics or native shared ownership has been added.

Manual preflight after initializing pinned submodules:
- python tools/patch_openxray.py --check
- python tools/patch_windows.py --check

Both validate without writing or compiling. The first requires a clean pinned engine checkout and ENet sources, checks exact patch contexts and required adapter headers. The second checks the pinned project XML and import marker, without requiring built static libraries. Normal MSBuild patch application validates the final XML and still requires the source overlay and three static libraries. The existing Windows workflow and local build script run preflight before compiling, only when manually invoked. Source review is not a successful link or engine runtime test.

Next validate manually: core tests, Windows x64 native build, then two-copy CoP test with experimental flags disabled. Verify remote visual submissions and actual visible movement; after that separately validate private query/physics and world/inventory observation. No automatic builds or runtime tests performed.
