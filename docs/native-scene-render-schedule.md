# Canonical guest NPC renderer liveness and local resource catalog

The guest still renders only its exact current canonical host-visible NPC
birth/model/life rows, never independent stock NPC simulation. The same OV12
complete membership and one-way birth/death fence applies before creating or
updating any of these detached models.

Previously the model catalog marked itself built before the local VFS scans
finished. OpenXRay's actual `CLocatorAPI::file_list_open` may return null for an
unavailable directory. An oversized or temporarily incomplete scan could
therefore permanently retain an empty/partial index despite otherwise valid
bounded per-model retries. The catalog is now transactional: enumerate the
actually mounted local `actors` and `monsters` roots, bound each listing,
normalize only real OGF entries, reject ambiguous local fingerprints, and
publish only after both scans finish. Exceptions, null/oversized listings and
VFS withdrawal do not expose a prefix. A shared bounded retry handles initial
unavailability, and a slower retry on an unknown model handles later local
resource availability without rescanning every NPC each frame. A known VFS
rescan invalidates the old index even within the same native owner scope.
There is no network asset pathname, model alias or substitute body.

All seven independent renderer model lanes (host, companions, settled corpse,
death animation, dropped supplies, world props, and living NPCs) now rotate the
first opportunity once per actual `Device.dwFrame`. Every lane still updates
and retires its exact current rows every owner update, and the same shared two
model-creation budget remains. Repeated update or withdrawal within one frame
cannot refund that budget. This prevents a continuously changing item/prop
scene from permanently starving an otherwise current canonical NPC, while
also keeping player/corpse/item visuals from starving under a dense living
roster. Creation order carries no authority: the existing actual scene owner
bind, lifecycle fence and final registered-row inventory remain unchanged.

Living NPCs also accept the actual current canonical pose while waiting for a
local asset or allocation opportunity. Once ready, the render model follows
that existing bounded interpolation track instead of restarting it. An
interpolated sample outside the current map bounds or relevance radius is
hidden, not a second local simulated position.

Portable scheduler/catalog/lifetime fixtures were added for repeated-frame
budget, fair first opportunities under sustained demand, incomplete/oversized
local listings, retries and later asset availability. Pinned source checks
verify the stock VFS API, native owner-frame allocation and existing exact
lifetime fences. No compiler, game or CI was run. Actual renderer allocation
and retail CoP visual verification remain the user's manual Windows test.
