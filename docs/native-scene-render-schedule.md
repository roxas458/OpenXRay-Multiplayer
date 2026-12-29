# Canonical guest NPC renderer liveness and local resource catalog

The guest still renders only its exact current canonical host-visible NPC
birth/model/life rows, never independent stock NPC simulation. The same OV18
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

### Optional physical-prop roots

Detached physical-prop rendering uses the same bounded model allocation
schedule, but its local catalogue has optional roots. The actual mounted
`$game_meshes$` folder census, with stock `FS_ListFolders | FS_RootOnly`,
distinguishes truly absent optional roots from a failed enumeration of a
present root. The six existing approved model roots are unchanged. Only a
complete list of each present root within the existing combined 32,768-file
budget can publish the staged index; ambiguously hashed local names remain
unresolved. Partial/null listings, budget overflow and rescan withdraw the
index. A failed scan or a withdrawn local file can retry after two seconds;
an unknown model in a complete catalogue can trigger a fresh actual census
after ten seconds. Before any detached model allocation the current exact
hash and installed virtual file are rechecked. This is local visual recovery
only, not new world object, script, physics or interaction authority.

## Bounded online census expansion
OV18 carries a complete atomic life roster with 512 exact incarnation slots,
up from 256, including the last retired life in each occupied historical slot.
Four-byte records contain the entire 30-bit monotonically issued token and
two state bits. A full roster consumes 2048 bytes for rows (2147 with its fixed
header), versus 2304 bytes previously. The native managed scene remains within
its existing signed packet ceiling, and still picks a bounded presentation
subset nearest each actual admitted recipient; the nearby presentation limit increases from 40 to 48 per recipient, still
within the prepared renderer’s 64-living-object limit. All NPC authority, identity and lifecycle checks remain mandatory.
Above the new complete census cap, a partial scan is still incomplete, never an
invented complete roster. The legacy multi-page scene also keeps a bounded
longer assembly interval and per-page reliable queue gate for dense zones.
The packed format and expanded slot mapping require matching builds; old clients
cannot safely share roster generations. Windows and real campaign tests remain
required.

### Compact authenticated dense scene (OY4)

Each OY4 still carries one whole independently signed complete census and
its matching native positions, host animation and gadgets on the same
disposable ENet scene channel. Only the repeated life roster body uses the
alternate canonical representation: a positive gap from the previous
sorted incarnation and two exact life bits, using at most five bytes.
The ordinary OV18 decoder and 30-bit incarnation domain are unchanged.
If the compact census plus its one optional-field flag byte would not
strictly reduce the full packet, the sender retains the fixed-length
OY1/2/3 form. Every compact frame expands through the ordinary bounded
roster validator before it can enter the exact same-scene life fence.

For 512 consecutive incarnation tokens this saves 1,535 bytes per complete
signed OY image (1,536 roster bytes minus the one flag byte). The same
whole image therefore needs fewer ENet fragments at MTU 576/1400;
actual scene completeness, resubscription, life history and authentication
are not relaxed to achieve that. This is a byte-count source result,
not a measured wireless packet loss or FPS figure. OY4 requires the
matching new checkpoint protocol epoch.

Manual acceptance: Windows host + three independent guests, enter densely
populated original areas; inspect complete NPC names/poses and deaths at each
of their separated viewpoints. Repeat at MTU 576 and RTT 150–200 ms with
packet loss and delayed whole scene packets. After loss, the next whole
signed census must converge, including dead/retired incarnations, without
stale resurrection or replacing a missing generation with a fabricated
partial one. Record actual complete-scene arrival counters and bytes
before/after. The existing native motion codec fixture now includes the
dense, sparse fallback, maximum-token, mixed-life, malformed and lost
whole-scene cases; it has not been compiled or run for this change.

### Long-running ENet presentation sequence rollover

Pinned ENet automatically promotes disposable fragments to acknowledged
reliable data when a channel's 16-bit unreliable sequence is exhausted.
It does the same for an ordinary small sequenced packet. All six native
read-only snapshot families now reserve the actual peer-wide queued and
in-flight reliable payload before that exceptional fragmented send,
including the reserve for the ordered control channel. The cap for those
optional fallback sends is 8 KiB and 24 reliable commands including
already pending/in-flight payload; it is not an increase to any existing
control or action budget. A definitely single-datagram packet remains
unsequenced on rollover, and an unavailable wrap allowance defers only
that optional snapshot. After ENet's actual acknowledged wrap restores
ordinary sequencing, fragmented presentation resumes its normal
unreliable lane. Signing, ordinals, scene scopes and authoritative
native lifecycle checks are unchanged.

The registered loopback `probe_reliable_priority` fixture now forces
the actual pinned ENet counter boundary on three presentation channels,
fills the real control queue, verifies the aggregate queued/in-flight
allowance, holds acknowledgments for 200 ms, and checks delivery and
normal disposable resumption. It has not been compiled or run for
this change. Repeat with four Windows participants in a long campaign,
RTT 150–200 ms and intermittent loss; record actual queue/receipt latency
and check that save/role requests and complete NPC snapshots still
progress independently across the three guests.
