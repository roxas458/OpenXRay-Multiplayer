# Managed personal ruck (0.15 development only)
This is a host-owned native custody stage for the matched OpenXRay development
build, not a retail-ready inventory or permission to expose stock object events.
The ordinary starter/profile and observer action modes are unchanged.

With the existing managed-host preparation, body, campaign and paired local
drop-in modes enabled, set `OXRMP_HOST_OBSERVER_ITEMS=managed-first` only for
an explicitly new member. Use `managed-returning` on return. A new managed
kit has one medkit, two bandages, bread and a known zero balance. An existing
weapon-bearing or unknown-balance starter is **not converted or replaced**.
A missing checkpoint on return never grants a replacement kit.

The protected host-side actor holds separate stock CInventory items and CSE
children for six ordinary, pristine, single-use supplies. Each has a real
server ID and lifetime, exact local parent/ruck/backlink and server parent/owner,
and is excluded from stock peer export. Quest, scripted or unknown section
recipes and unrepresentable profiles are refused. There are no peer-selected
stock IDs/section names, inventory events, Lua callbacks, or actor0 mutations.
The stock frontend inventory UI is not populated by this code.

Before native teardown the owner captures the bag and mirrored currency; an exact
reconnect can restore its retained state, and only the verified common writer can
seal it to a new checkpoint. A terminal/unrepresentable state is not a new
checkpoint: old durable groups survive. No individual or solo file is overwritten.
While held, a frozen host route can read the exact same live bag without retiring it.
Neither these observations nor an enrolled starter are portable authorization
to give rewards, use items or transfer them between active players.

The native withdrawal primitive temporarily removes exactly one unit of an
existing stack from both stock inventory lists and its CSE parent link. Its
original pointers, server ID and independent lifetime stay guarded. During the
withdrawal no checkpoint or predicate can mistake the smaller bag for a final
state. Only the exact one-shot local receipt can restore the same unit into its
original position; retiring its actor cancels a pending transaction. Wrong
births, stale receipts and double restores fail. This is **not a visible world
drop or a pickup by another player**. It is not exposed as such in the menu.
The public boundary still requires a genuine ordinarily spawned local object
and ALife world CSE whose lifespan and saved ownership do not depend on the
managed actor; one must not send the private item or manufacture a ground proxy.

Regression targets: `pending_inventory_actions`, `native_guest_lifecycle_default`,
`native_guest_lifecycle_fixture` and the optional matched Linux cold target
`oxrmp_check_managed_stock_supplies`. Two GOG processes and a campaign
playthrough remain separate acceptance checks.

## Exact two-owner custody migration (native fixture only)

A dedicated native operation can move one existing ordinary supply between two
independently constructed protected `StockRuck` actors. The source and target
must have exact live native inventories, separate CSE/client roles in the same
owner-thread Gate, an unblocked current trusted action witness, ≤2m distance,
and room in the destination (unit count and stock weight). All destination
growth is allocated first. The same local CGameObject/CInventoryItem and CSE,
server ID and lifetime move together; the original server-map entry is not
recreated. The old Gate child ticket is invalidated as its parent changes under
the Gate lock; export exclusion never lapses. Logical stack IDs are separately
assigned to the recipient, not confused with native IDs.

An exact inverse may return that specific unit to its original position, not
another interchangeable object in the new owner's stack. The receipt contains
both bag births and the fresh child ticket, rejecting reuse and ABA. Native
preflight failures leave both owner lists intact. No stock ownership or script
callback is invoked.

The actual linked cold fixture exercises two CActor and CInventory owners and
one xrServer CSE registry. It verifies source debit/other-owner credit, proximity,
stale owner tickets, return of the original object and stack order, a move into
a different logical stack namespace, and a real immutable two-member group
written, read, and restored into two fresh native rucks. The earlier saved
group remains unchanged. This is native component evidence, not proof of two
active multiplayer participants or retail gameplay. The current live
`pending_inventory` provider still binds exactly one managed profile and no
player-facing transfer command is connected; a two-member live roster and
verified common group writer must precede activation.

## Why the native world promotion remains fenced

The six protected supplies are constructed without public Level resources.
They intentionally lack an ordinary CObjectList entry, stock model/physics,
and stock ALife registration; their guarded CSE's can-save flag is false.
Simply changing its parent to none is not an ordinary drop.

The pinned stock ALife switch `CALifeSwitchManager::add_online` erases its
server row, frees the ID, and calls `xrServer::Process_spawn`. The current
native lifecycle guard explicitly refuses those operations on a protected
child. Calling a new stock spawn would create another local GO and could
duplicate the protected original. Moreover `CALifeSimulatorBase::unregister_object`
calls `CSE_ALifeDynamicObject::on_unregister`, which consults global scripted
unregistration even for a section without a binder; it is not a generally
safe transactional rollback path. A completed visible managed drop needs
the actual ALife and ordinary Level row with an independent world birth,
durable world/member ownership, and an exact inverse through verified stock
lifecycles before the observer boundary is used. No empty/private/escrow
row is sent to OV5 as a public item.

## Managed guest inspection and narrow consuming-action custody

On the matched persistent frontend, after the actual paired native role and
solved-body ACK are current, press **I** to request a read-only count of the
guest's own medkits. The host checks the same private durable member, current
lease, actual native bag/CSE ownership and exact ACK twice; no peer-declared
inventory or host actor0 inventory is consulted. It returns 0 through 64 only
on a successful inspection; unknown remains unknown. The existing OA count
byte is unchanged; both copies must use the matching code to understand a
managed stack larger than one. The persistent UI displays only inspection,
not legacy drop/pick buttons. G/F and other old observer mutations remain
denied. This is a usable narrow read, not the full stock inventory UI.

For a future independently proven original consuming action, the private
custody provider can produce an exact debit plan from the real bag and
requested approved kind/count. The plan selects the earliest relevant
logical stack(s) and retains the actual local CPhysicsShellHolder, exact CSE,
native ID, Gate child receipt and live birth of each existing unit. Commit
requires the matched managed dialogue-contact/ACK owner and the host's
exclusive typed stock effect window. The entire native plan is rechecked
before any mutation. It consumes only those selected units, removes actual
stock parent/backlinks, server entry and child ticket, and releases their
native IDs/births. Unrelated pointers, logical stacks, balance and life
remain unchanged. A replay, reused native ID, stale Gate ticket or already
expired birth cannot debit again. A contradictory post-state fences the
private checkpoint; the previous immutable group remains available.

This is a consumption helper, **not an implementation of stock
transfer_item to an NPC, item use/condition effects or a world drop**. The
current original script classifier has no established equivalent pure
discard action. Do not substitute destruction for a transfer, eat/health
behavior, or another arbitrary stock script. The typed quest action remains
unavailable until its actual semantics are implemented. The portable
regression checks exact logical projections, native receipt lifetimes and
managed read-only OA counts; the cold native fixture now includes actual
debit/refusal and immutable-group assertions. Native and retail Windows
acceptance remains separate from portable/ENet and source checks.

## Matched managed medkit drop: stock A-Life handoff (experimental)

The typed drop command can now stage one actual ordinary medkit, in a grounded
current managed owner frame near the real host, on the matched contact/ACK
path. It selects no peer-supplied native entity or coordinates. Placement is
the actual solved guest foot and corresponding original level/game graph
vertex; the local host and installed stock medkit model must be known.

Before adoption, the carried local item is placed in private reversible
escrow. Its **existing** stock CSE, reserved server ID and birth are retained.
The exact protected server map row is extracted as a C++17 node (not freed).
For the exact script-free, child-free, non-story stock medkit type the host
uses the real `CALifeSimulatorBase::register_object` path to insert the SAME
CSE as an ordinary offline item. It verifies the real ALife object registry,
offline game-vertex map and current-level registry. Refusal before commitment
undoes only those exact native additions, restores the protected fields/map
node and returns the original private item; no global `on_unregister` Lua
callback is invoked. CSE memory is allocated with the stock allocator.

After all stock registries accept the same original CSE, its protected Gate
child ticket is retired, the private local carried representation removed,
and stock A-Life becomes the only CSE owner. The normal stock online-switch
path creates an ordinary live Level object from that CSE/ID. We do not call
a separate raw spawn or fabricate a world item/mesh. There is deliberately **no
success receipt** at offline adoption; while pending the same typed request
is held, not repeatedly executed.

The host confirms a successful visible drop only when the actual stock
CObjectList entry, stock server owner, ALife registry, ordinary supply
metadata, near-original physical position (within 3m), and installed visual
are all verified and the public world tracker admits the exact stock item.
Stock parent/destruction/ALife unregister transitions retire a still-pending
identity before a picked-up, reused or relocated item could be acknowledged.
A missing online observation, lost owner, wrong incarnation or timeout
requires old common-checkpoint recovery; it does not recreate a private
copy. Common saves, spatial travel and other typed mutating actions are
fenced until public verification or native world teardown/recovery.

This source integration is narrowly limited to the matched native medkit
drop, not arbitrary quest items, weapons, pickup or stock NPC handoff. The
new journal and cold refused-promotion tests are prepared for actual builds;
the pinned source audit verifies the normal registry path and commit order.
Actual Windows compilation, stock online spawn/render, and two-player
playtest still require the user's validation.

### Stock world medkit pickup (OV11 F, matched managed profile)

`F` is negotiated only with the bound managed native pickup provider. Aim at one intact, ordinary, generated stock medkit within two metres while on a current grounded solved body near the host. A real static/dynamic collision reach test and ordinary CObjectList, server owner, and A-Life graph/registry identity must all agree. Ambiguous aim, script/quest/story/spawn-bound items, partially used items, full/overweight bags, and unattested local state are refused. No peer sends a target ID or pose. This covers the previously promoted ordinary medkit and qualifying runtime-generated stock medkits, not arbitrary preplaced/scripted items.

The stock local-owner `CGameObject::DestroyObject` is called on the real unparented world item in verified direct-SP server mode, not on a protected guest. The synchronous stock server removes the actual CSE/A-Life object; the stock client destroy queue later removes the real world GO. The exact registry-removal and client `net_Destroy` lifecycle edges and empty stock registries are required before a new single private medkit unit receives a different native ID and the existing logical stack in the independent managed ruck. The reply acknowledges only after that actual CInventory and server child membership and personal state agree. Until then save/travel/quest/item writes are fenced; any parent race, missing destruction, reused object/ID, disconnect, or uncertain credit retains the last confirmed common checkpoint and requires recovery. No fabricated render token, original-script transfer, temporary copied world entity, or repair by recreating a lost source. The actual Windows retail path and end-to-end loop still need user playtest.

### Original stock NPC handoff provider (narrow, deferred)

For the separately reviewed original terminal `transfer_item(a:object("medkit"), b)` shape only, one unambiguous managed pristine medkit can leave the actual private ruck using its exact original debit plan. The native provider keeps the CSE, reserved ID and birth through ordinary stock A-Life adoption; it waits for the genuine public GO, then invokes the original stock NPC's `CAI_Stalker::generate_take_event` with that exact object. The receiver is re-resolved by actual stock local/server/ALife identity and story ID: alive, same level, in reach, known capacity, and no bound item-take/slot/belt/ruck Lua callbacks. No protected actor stock transfer call or fabricated consumption.

The stock synchronous server attaches the original CSE to the original NPC, but that is not success. The native client must perform the matching parent edge and actual CInventory take on the same actor; its exact item must be in the NPC ruck/all list exactly once, same CSE/ID, sole server parent/child, absent from public ALife ground graph, and unchanged private bag after debit. A deferred receipt is retained through the original canonical quest transaction. Save/travel/other actions remain fenced until canonical commit and final native receipt readback. Wrong parent, stock refusal, missing recipient, immediate AI use/drop, callback/identity mismatch, timeout or lost original contact requires previous common checkpoint recovery, never a cloned or consumed substitute. This is intentionally not general scripted or multi-item NPC trading and is not verified in retail Windows.

The same original terminal handoff provider also supports exactly one bandage when the canonical gate separately reviews the literal `transfer_item(a:object("bandage"), b)` shape. The pinned stock factory maps both medkit and bandage to `CMedkit` + `CSE_ALifeItem`, but their section/class/asset and actual carried recipe identities are never interchangeable: the native promotion, world observation, original NPC capacity check, and canonical receipt all retain the selected kind. Multiple matching units or other recipes remain refused. Legacy OV11 H/G/F continue to use medkits only; this extends original source-authorized NPC transfer, not generic inventory commands.

The later actual stock NPC client `OnEvent` is also guarded for that exact retained handoff ID. It rechecks original recipient/source native identities, server-attached A-Life custody, no local parent/inventory and the item callbacks immediately before stock parent/inventory mutation. A callback or capacity change can trigger stock rejection only for an exact server attachment; the one corresponding client rejection of a never-locally-attached item is proven against the actual detached server/graph and skips the otherwise asserting nonexistent `DropItem`. The failed receipt still fences the previous common checkpoint. Wrong/stale identities never run the take callback path or a guessed inverse, and all unrelated ordinary NPC stock events retain their original code path.

### Explicit bandage world interaction (OV11 B / N)

The separately negotiated supply capability adds **B** (drop a bandage) and **N** (pick up an aimed bandage). H/G/F remain medkit-only on old and new guests. No native item ID, dynamic section or amount is supplied by the peer. The exact current private and public recipe must agree, and the actual bandage asset must be installed before the new capability is offered. Both item counts are read from the same real custody and returned together only where the negotiated wire format supports the additional count. The one world-operation journal still fences overlapping item/quest actions, save and travel.

The optional OV11 operation-8 receipt adds the other four ordinary pristine
supplies (antirad, bread, sausage, canned food). **C** cycles the available
installed recipes, **Z** drops the selected carried unit, and **L** picks up
one uniquely aimed nearby ordinary unit. The selected recipe and count appear
in the native guest overlay; **U** refreshes the personal inventory readback.
Each fixed section has an explicit independent direction verb, with a live
per-owner provider mask and actual native before/after count in the receipt.
It uses the same stock ALife adoption / verified world removal journal, not
a copy of the object or a guessed HUD count. Older operation-2–7 peers retain
their old vocabulary. This does not activate radiation treatment, eating,
arbitrary containers, weapons, story items, or unreviewed NPC transfers.
These are source integrations pending the user's matched Windows validation.


This extends native same-CSE A-Life world promotion and genuine stock server/client removal followed by a single private stock receipt, the same source-checked lifecycle as medkits, to the separately identified bandage. A failed operation does not turn a medkit into a bandage or synthesize missing stock objects. No arbitrary trade/container/weapon support is claimed; Windows playtest is still required.

### Bounded native ordinary container extraction

The new container provider is distinct from world-ground pickup. It selects a
single exact aimed, nearby (2 m) dynamically generated stock `inventory_box`
with ordinary host-local CSE/ALife/CObjectList ownership, open/can-take native
flags, no story/spawn/script identity or bound use callback, and a complete
stock child roster containing only the reviewed pristine supplies. Quest,
scripted or preplaced/named containers, corpses, ambiguous aim, occupied host
loot UI, unknown contents and unsupported sections are deliberately refused.
Only one selected item is extracted per explicitly negotiated command (V/M
for medkit/bandage; Q for an eligible expanded supply); this is not general
stash access, trade, or a full inventory-box menu.

The host invokes the actual child `CGameObject::DestroyObject()` once. In
pinned direct-SP stock code the server first performs the real ALife detach,
packages native `GE_OWNERSHIP_REJECT` with the just-before-destroy flag and
`GE_DESTROY`, and releases the exact CSE. The one matching actual client
`CInventoryBox::m_items` erase, `H_SetParent(nullptr,true)` and native item
destruction are also required. Only after both domains prove absence can the
existing one-shot private ruck credit create one exact new native unit. A
public ground spawn is never created and the host's personal inventory is
not changed. The occupied box is locked against the host stock loot menu for
the pending transaction; unrelated stock containers are unchanged. Any
uncertainty blocks shared checkpoint writes until common recovery; no success
is claimed on request, server-only absence, stale ID, or projection alone.

The exact native container provider now also accepts one ordinary pristine
`CAntirad` (`antirad`) or single-use `CFoodItem` (`bread`, `kolbasa`, or
`conserva`) under the same installed factory, native CSE, recipe and full
ownership checks as the world-ground supplies. Every item in the selected
box must be from the six reviewed recipes; no arbitrary equipment, weapon,
quest item or other container kind is admitted. OV11 operation 11 separately
negotiates these four expanded box verbs. C selects the ordinary supply
and a fresh Q press requests one unit from an eligible nearby stock box.
The host advertises a current per-kind box provider mask, rechecks the
exact acknowledged owner and recipe on acceptance, and polls the original
stock custody transaction rather than starting it again. A successful
receipt carries a distinct box code and actual before/after count; it
cannot be mistaken for an earlier ground pickup. Existing V/M remain
medkit and bandage only, and Z/L remain ground-only. A missing, ambiguous,
ineligible or changed container is not a successful receipt. Older peers
without operation 11 do not receive Q availability. Story NPC handoff
remains separately restricted to medkit/bandage.

The non-target stock box roster is now frozen as a bounded exact native
identity set (actual remaining game object and CSE, native spawn birth and
recipe). After the real direct server deletion, before the stock local
parent detachment, and again before private credit, the host reborrows the
actual same box and rechecks every remaining native child against its CSE
children, ALife registry and scene parent/list membership. Only the single
removed target may be transiently present in the local container between
server removal and the ordinary stock reject. Any unexpected retained child
removal/reparent, new child entering the locked box, wrong native birth, or
unrelated roster discrepancy faults the existing shared recovery fence.
This prevents confusing a successful target withdrawal with an uncertain
modified container. No new stock events, fake inventory items or blanket
container permission are introduced.

These are source integration and portable regression assertions, not a
verified retail Windows playtest; dynamic stock boxes satisfying this narrow
contract must exist in the actual game to use the provider.

### Exact passive native PM custody

An explicitly prepared durable personal profile may contain exactly one
ordinary pristine-configuration stock `wpn_pm` with its actual condition and
loaded `ammo_9x18_fmj` magazine count, zero equipped hand and no other weapon,
upgrades or attachments. Its loaded magazine is distinct from any separately
audited loose ammunition row. The real private local
`CWeaponPM` and `CSE_ALifeItemWeaponMagazined` share the existing private child
Gate and real `CInventory::m_all`/`m_ruck`/server actor child lists. Its
profile snapshot samples actual native condition and magazine state; the
original profile is not used as a substitute for missing native state.
Ordinary medkit/bandage consumption, world pickup/drop and extraction still
retain all unrelated PM assets exactly. A PM cannot enter these supply
escrow/transfer/debit paths. Existing managed starter profiles are unchanged.

This is passive custody only: no active stock slot, held model, live firing,
reload, arbitrary weapon transfer or inventory screen is advertised merely
because a private PM exists. If the stock PM resource/recipe or exact native
state is unavailable, materialization fails rather than inventing a weapon.

### Exact passive native FMJ ammunition custody

The same private bag can restore one explicit durable `ammo9x18` logical row
as one real stock `CWeaponAmmo` / `CSE_ALifeItemAmmo` box of
`ammo_9x18_fmj`. The row's count is its actual remaining cartridges, not the
number of item objects; it uses one physical bag/child slot. The native stock
cartridge loader establishes the installed configuration; the actual box
capacity, pristine condition, native cartridge parameters, tracer flags,
base and partial weight/cost, server/local count and identity must agree.
Unsupported box size, a count beyond the installed box capacity, a nonstock
recipe or another ammo row is refused. No rounds are added to the PM or any
existing profile on restore. Ordinary supply commands preserve the entire
ammo box, PM magazine and all other assets. No ammo drop, trade, reload,
active weapon or inferred ammunition grant is enabled by passive custody.

### Exact private magazine refill prerequisite

The native bag has a bounded same-owner refill transaction for the existing
actual passive PM and real FMJ box. The host chooses only those two already
owned native units; the count is limited by the actual magazine capacity and
actual stocked cartridges. Stock `CWeaponAmmo::Get` produces each exact
native cartridge/decrements the same box. The exact native PM's pre-reserved
magazine is updated through stock `SetAmmoElapsed`, independently verified to
contain precisely the same FMJ recipe, and both CSE mirrors are updated. An
actual empty box is removed through the existing child-ticket native inverse;
partially used boxes retain the same native identity and count. The total
loaded + loose cartridge count, condition, money and unrelated supplies must
agree before an applied result. A refused operation must restore the exact
prior native state; uncertain postconditions require common recovery.

This owner-only prerequisite is not an advertised active weapon action or a
claim that the stock HUD, firing animation, shot, combat or retail co-op
playthrough is working.

The internal refill callback is bound only to the actual admitted private
owner-frame witness (current solved motion role and acknowledgment, complete
stock child census, exact local role lifetime). It independently re-samples
the entire bag and compares the real receipt with the conserved result.
A dedicated transaction fault remains in the existing shared inventory/save/
route fence until actual world replacement; no subsequent action or save may
silently erase a failed refill. No key, capability, or menu entry calls this
private provider yet.

### Exact native active-idle PM slot and bag layout

A proven private PM may now occupy only the actual protected `INV_SLOT_2`,
with the real `CInventory` active and next slot, actual stock idle PM/CSE
state, and no global HUD or normal stock item callbacks. The private weapon
object remains separately owned; its exact native model/rig is required by
the hand transition. `hand` is captured from the actual active slot's native
item and local logical row, never the serialized desired state. Restoring a
checkpoint first links the exact full child roster, then installs that real
slot or performs the exact full inverse on refusal. Teardown holsters the
actual same item before retiring the native child—even after actor death.

The native all-items vector and CSE children include that PM, while the stock
ruck vector excludes it. The shared ordered layout also excludes any exact
withdrawal escrow from both carried vectors. Every actual debit, pickup,
transfer, checkout/inverse and empty-ammo-box removal now uses the native
ruck offset rather than assuming it equals the all-items offset. Active-idle
refill preserves the actual hand and remaining native ammunition. Portable
regressions enumerate all possible held/escrow positions; source checks
attest the actual stock slot and parent/child inverse. This does not yet
establish native firing, damage, shot animation or a completed retail run.

The separately negotiated weapon receipt vocabulary now exposes the real
private managed equipment state and owner actions: R refills the actual PM
magazine; the explicitly labeled equip/holster controls select the same
actual carried PM and its exact native active-idle slot. Older OV11 supply
negotiation remains unchanged. Every known receipt reads actual managed
inventory (including the PM, hand, magazine and FMJ reserve); world-supply
receipts re-read this same bag rather than retaining stale weapon fields.
The host offers these optional capabilities only while the matching native
provider is bound to an exact owned PM. No accepted request contains a
native item ID, ammo amount, actor target or firing event. This is native
idle equipment and magazine refill, not a completed firing/combat system.

### Exact native weapon wear prerequisite

The pinned original PM discharge path changes native condition by the real
stock wear amount before popping its actual cartridge; this can be smaller
than one permille. A PM with a known precise condition now materializes its
exact durable binary32 value into both the actual local CWeaponPM and its
actual CSE and verifies bit-equivalent native readback. The UI permille is
only a projection. Reloading, equipping, holstering and every existing
supply operation retain that precise value. A legacy PM row without precise
wear remains unknown at the original materialized permille value; merely
restoring it does not invent an exact previous wear history.

The native holder can also expose a read-only witness of the one actual
held, loaded PM with its exact CSE, child ticket and live native birth; the
entire original custody and same slot are independently rechecked after
that inspection. This does not fire, pop a cartridge, alter condition,
create a projectile or authorize a hit. Any future real native discharge
must independently prove the actual stock pop and exact wear transition,
then mirror the observed native state exactly once rather than debit a
second cartridge or round away sub-permille wear.
