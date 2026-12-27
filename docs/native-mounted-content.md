# Remote CoP installed-content witness

Existing Shared Campaign lineage and `party16:` manifests are unchanged.
The remote checkpoint preflight can independently verify the mounted
`all.spawn` GUID and embedded graph GUID from the cold client before it
connects. A successful GUID comparison alone is **not** a game content
compatibility proof. After selecting a real host level, the host and guest
capture a distinct typed SHA-256 content witness from their respective
actual local engine VFS registries.

## Exact measured resource scope

- Whole registered `all.spawn`, including its embedded game graph, not
  merely the two GUID fields.
- Every effective registered file recursively in `$game_config$`,
  `$game_scripts$`, and `$game_ai$`.
- Original `gamemtl.xr` material table used by native physics/materials.
- Every effective registered file in the exact locally enumerated target
  level folder, including mandatory level header, LTX, geometry, collision
  and AI graph. This check is target-level scoped; repeat it for another
  target before permitting that route.

Names use a fixed local alias and lower-case ASCII slash-separated relative
path; entries are sorted. Each canonical name, exact unpacked length and
SHA-256 of exact unpacked bytes contributes to one versioned digest. This
is independent of local install directory names, physical disk IDs,
archive layout/order/compression and timestamps. Raw resources, names,
filesystem paths and any private player files are not network payloads.
Separate authenticated transport binds the offered digest to the selected
checkpoint; the digest itself is not authentication.

The native owner enumerates the current effective registered VFS, pins
independent local read-only handles, and refuses duplicate names,
unavailable roots, unresolved mount/cache state, oversized or malformed
entries. A worker reads only pinned handles and uses the existing bounded
exact archive decoder. Registered archive CRCs are rechecked over actual
unpacked bytes. The engine's loaded spawn/graph identity and original
`all` spawn name must agree on the actual live host; the cold client
independently parses the same stock header format. The owner re-enumerates
and proves unchanged source identity before each observation is usable.
This does not mount archives, execute Lua, load a level, or publish a
checkpoint. Retained proof must be rechecked at transaction boundaries,
not per rendering frame.

`mounted_content::world_job()` returns only the initial local `WorldMatch`
(identity, not a transferable full content witness). `guest_job()` and
`host_job()` produce independently retained `Match` proofs for the
selected target. Their `poll` returns no result while pending; a completed
result without a proof means failure. `.cancel()` invalidates the old job
and drops its owner pin without waiting on the bounded worker; no cancelled
result may be used. `Match::current` must be checked
against the exact native cold/loaded context before approval. Legacy
local save manifests are not modified.

This is a deliberately strict compatibility check over the specified
scope, not a certification of all original retail assets, loaded Lua
bytecode, mods, language variants, binary versions, or remote gameplay
readiness. Installation changes after loading the game are unsupported;
restart the game and repeat preflight. It does not hash every unrelated
texture/sound/mesh pack. Distinct resource contents in the selected scope
are refused rather than silently permitting divergent scripts or collision.
No protected retail resources are packaged or fetched.

Manual Windows validation still needed: two separate ordinary installs
with identical game files under different local paths should compare
successfully; changing one local LTX/script or target level collision file
must refuse compatibility even when spawn/graph GUIDs are unchanged.
Check a different archive packing of identical content, missing map/AI
file, changed mounted VFS during the worker, and mismatched host loaded
world. No compiler, game, network runtime or CI was run for this change.
