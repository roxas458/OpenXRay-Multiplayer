# Changelog

## 0.15.0-dev — native managed campaign (development checkpoint)

- Fix a guest still waiting on the black screen after the host had found a spot: the host kept rereading the shared save from disk several times in every frame (about 60% of its frame time in the reported log), and then discarded the guest's confirmation of its position if it arrived more than 0.75 seconds after it was asked for. One passed disk check now serves its whole frame, the position is sent at once instead of on the next frame, and the waiting guest has 2.5 seconds to confirm. The join log now shows how many confirmations arrived and how late. Not yet confirmed in game.
- Fix a guest staying on the black "waiting for host handoff" screen: the host found no spot for the guest next to its character, because the spot had to be almost flat, and then never looked again for that connection. It now falls back to any ground a character can stand on (grass and bushes no longer count as obstacles), retries once a second, and a passer-by on the chosen spot only delays the guest instead of stranding it. Checked on test geometry; not yet confirmed in game.
- Guest admission diagnostics: a guest could stay on "waiting for host handoff" with nothing in either log. Both sides now write `OXRMP join: <reason>` (once per ten seconds per reason) where admission waits or is refused, and a closed guest startup logs the source line that closed it. No behaviour change; the cause of the reported hang is not yet identified.
- Fix a fresh installation without `_appdata_\savedgames`: a guest that had never saved failed every join with "Could not stage checkpoint safely", and the host's first co-op saves were refused at `lineage/stock saves path`. The missing saves folder is now created before those checks. A refused guest import also logs which step failed.
- Actual two-copy Windows playtest stabilization: native join now accepts exact 127.0.0.1; an OS-assigned owner-only loopback control socket is separate from the user-selected authenticated service (29860 by default), with exact socket readback and no legacy ordinary guest admission. The host logs both ports; the guest logs the cold title connection, content proof, map transfer and actual actor/role handoff stages. No game data or credentials are logged.
- The original-style cooperative menu uses a compact cached layout, shows the exact live room address and confirmed guest count (not unused invitations), and reports real idle/check/retry/verification states. Early active-renderer capability checks use the matched loaded renderer, not a graphics-mode guess or forced setting change.
- Idle host frame work no longer rereads the protected source and filesystem proofs every frame while the exact transport has no peers; actual new admission and mutations retain exact proofs. Added bounded aggregate proof timings. Separate guest processes now serialize their protected checkpoint imports with finite cancellable lock waits and fresh identity/ACL checks.
- Two-copy live background focus no longer pauses the worker pool or ties the network simulation to unrestricted background rendering. Source checks and exact native overlay validation are not proof of actual Windows frame rates or successful guest admission. Retest the matching full kit on both copies before treating the bugs as resolved.

- OCPZ native campaign integration: the default IP-only entry checks the exact protected local campaign roster. It restores a single known member through mutual proof, explicitly offers a choice for multiple identities, and starts new approval only after a verified empty roster. An unavailable or changed roster never becomes a new slot.
- Original A-Life streaming and native NPC scheduling can retain independently verified current guests during another guest's admission/rejoin. The partial positive-only snapshot cannot authorize combat, quest, artifact/surge geometry or any other complete-cohort operation.
- All four original host detector tiers and the actual stock actor0 weapon-mount frame are represented through existing bounded native presentation lanes. Private managed guest detector support remains limited to verified Echo; no new projectile system is claimed.
- Guest inventory uses exact existing native verbs to drop pristine passive original novice jacket, Sunrise suit and Echo into real public stock custody with distinct physical source retirement. Supported jacket pickup is now variant-aware; active, used/unsupported and protected quest gear remains fenced. No duplicate public take during escrow.
- Two original Beard twisted-artifact hand-in branches now use the same verified shared stock custody lane for real artifacts, original dialogue flags, exact active task and existing original paid-task entitlement. Reciprocal Cardan exchange remains a separate unimplemented guest path.
- Original stock departures now verify the actual native actor0 STATE_Write packet boundary, including the three-byte original S_ACTOR Lua marker tail. The holder is read from the true native serializer rather than the wrapper tail, so the retail arrival gate no longer falsely interprets the marker as a seated actor. Mounted original scripts, exact same packet, canonical actor and graph/pose checks remain required.
- The protected Windows archive and matched-kit manifest now identify the native protocol and source revision derived from the exact code; local diagnostics also distinguish old manifests or mixed installs. Previous OCPX build #8 completed native Windows x64 compilation with zero errors and its encrypted package was verified/uploaded. OCPZ does not yet have a Windows compile or in-game acceptance result.

- OCPY native stabilization wave: the host now renders authenticated guests from the actual current native solved skeleton/role, separately from the legacy opt-in proxy; exact supported held items, Echo detector and hover identity follow the same frame and disappear when the owner proof expires. No duplicated spatial actor or new network authority.
- Stock A-Life proximity retains 27 additional exact installed CoP item factory pairs and 30 direct portable equipment classes near confirmed guests on the same map, using the original virtual online/offline and graph gates. No synthetic spawns or extra item ownership.
- Six original ordinary supply kinds can be discarded while the guest's independently verified outfit and other carried equipment stay in place. The exact newly born public CSE remains unavailable to stock take/ownership until its distinct private source retires and the full bag/gear/party readback succeeds.
- Five original protected quest-item presentation branches now use the actual shared canonical custody: Cardan's Product 62 introductory dialogue, Beard/Hawaiian twisted artifact inquiries and their original Oasis artifact reports. The corresponding original pure flags and close behavior remain authoritative; subsequent physical turn-ins and paid rewards require their own stock transactions.
- Title-menu drop-in now retries an interrupted already-authorized transfer up to three times within the original time limit, with a fresh connection, the identical immutable save/content and existing member key; no duplicate enrollment, reused link token or stale transferred bytes.
- Verified native named menu-host saves are staged and read back before atomic replacement, restoring the prior stock Continue target on failure; a new campaign cannot leave the initial map before a real common checkpoint is available. Single-player and immutable private recovery save semantics are preserved. Playtest diagnostics now attest the installed mount configuration (`fsgame.ltx`) together with engine and patch files.
- Development source changes only. OCPY requires the same matched native kit on every computer. The prior OCPX manual game build #8 was started from 120bf29; the new OCPY code has not been compiled or run with the game.

- OCPX playtest correction: Russian native menu/status source literals now declare the correct UTF-8 encoding for MSVC and convert to the original CP1251 byte-font alphabet. The original host/join modal reflows at 4:3 and widescreen resolutions with per-widget clipping and visible button actions.
- Actual original CoP `S_ACTOR` (registered `CActor/se_actor.se_actor/script_actor`) is recognized by exact native factory/wrapper and canonical registry ownership in the common save, host epoch and route checks. Read-only body configuration independently accepts the exact registered stock pair; the private prepared CActor remains separately owned. Low-volume step diagnostics identify future writer refusals. The observed playtest had live Zaton host, zero guests, and two rejected shared-save feedback messages; not a successful runtime save proof.
- Optional IP admission uses a bounded exact verified trusted LAN/VPN request (OE2), ephemeral CNG ECDH, comparison-only fingerprint in manual mode and encrypted unique never-exported member credential. Host confirmation is enabled by default; explicitly enabling the per-listener automatic mode allows trusted peers without manual comparison. Existing invitation and credential-based returning member routes remain. Full existing signed checkpoint/content/native admission must still succeed. Automatic mode is for known private network members, not hostile networks or public Internet.
- Game build #7 at be91c69 completed native Windows x64 compilation (0 errors) and uploaded encrypted artifact; OCPX fixes the first actual menu/save feedback and adds optional admission. 517/517 managed source checks and pinned original overlay audit passed; the new build and actual playtest remain to be verified.

- OCPX integration: original automatic introductions for six authored NPC families now run their uniquely eligible pure info effects only on authenticated live Begin with the original contact and source. Full three-recruit Zulus departure follows the exact original NPC autosave and final player branch, verifies the common stock writer before original UI/timer/cutscene effects, and preserves the same-location party rules.
- Original mechanic repair supports exact currently held/worn closed native gear without unequipping it or changing other personal state; exact same physical item, condition, wallet and rollback are proved. Stock corpse cleanup protects bodies near any admitted participant and preserves original quest/story, age, distance and population rules.
- Signed party name and actual initialized CharacterInfo faction are shown in original localized hover labels; legacy OV15 nickname-only behavior is unchanged, new signed OG payload remains within cap. A native map already authenticated and reserved before reconnect search expiry can finish within its own original loading/role windows, without extending the expired probe budget or permitting a new dial.
- 513/513 source checks and pinned original API/context audits pass; this remains a development candidate until new Windows compilation and actual gameplay tests. Previous successful OCPT protected package remains the known compilable baseline.

- OCPX integration: native NPC names and canonical current faction are captured from actual initialized stock CharacterInfo and carried in authenticated checkpoint-only OV3/OD1 detail; legacy plain OV3 remains unchanged. Hover resolves installed original localization rather than guessing from model/section or displaying a debug enemy target.
- Original scripted squad spawn positions preserve the authored vertex for nearby admitted guests, without generating or teleporting extra NPCs. Six ordinary supply types and existing supported native carriers/ammo may be acquired while verified armor stays equipped, with exact source detachment/retained owner and profile proof. ENet long-session counter wrap is bounded across all six presentation streams and preserves the reliable control reserve.
- Previously disconnected original Kovalsky mission/Gauss/report/evacuation gates now reach their exact original native start and registry witness. Host physical use of the original X8 elevator buttons in both directions is gated on an actual new shared stock checkpoint; only the real stock script controls the subsequent flags, UI, timer and level changer. Remote guest button dispatch remains outside this scope.
- The complete previous OCPT game archive on 83387d9 is verified compiled and uploaded; OCPU plus OCPX source-level changes are prepared for a fresh manually started Windows build. No claim of complete campaign, four-PC gameplay, or 200ms runtime validation.

- OCPX NPC integration wave: original smart-terrain job/recheck/respawn rules now consider the closest admitted native guest using immutable same-world positions, preserving the original stock creation logic and population limits. Original NPC greeting selection supports nine exact pure multi-reply families and the Duty leader's real relation-gated greeting without replaying mutable callbacks.
- Native ordinary mutant retaliation can recover from the original long hidden-hit retreat state after the exact paid guest's hit-memory revision, only while the same shooter is visibly hostile and original higher-priority controls allow it. Native living NPC animation observation preserves the genuine selected accruing blend during a stock transition; detached rendering accepts a bounded exact callback-free crossfade, with death ownership unchanged.
- The complete authenticated 512-record NPC life census can use canonical compact OY4 encoding without losing an incarnation or age; 1535 bytes saved for a dense sequential roster, ordinary encoding remains for inputs that do not compress. New source-checked C++ regressions are not runtime results. Dead NPC loot uses the original available inventory list and proves complete physical removal before a single guest credit, including supported passive slots without weakening protected-item checks.
- These source changes remain separate from the current `main` game build. Direct native API/header dependency checks and pinned original script oracles do not replace Windows compilation and the full four-player original campaign acceptance.

- OCPX feature wave: verified native guest custody for Cardan's Product 62 documentation and both original ordered story flags; all six original directed guide routes represented, with authored fare prerequisites, actual personal charges and same-member shared checkpoint continuation. Does not replace the original X8 scripted button or the full Zulus cutscene.
- Native guest-to-guest ordinary inventory transfers can preserve other equipped supported stock items, Echo, belt and condition; selected active items remain protected. Each admitted guest's original Zaton plateau surge cover is evaluated separately, and the stock shared shelter task can reflect the complete admitted party.
- The original read-only PDA map displays signed same-level party and active quest markers, supports local navigation and displays the authoritative game clock. Per-member fair scheduling preserves journal, marker and dialogue-watcher delivery under reliable-window contention; new real ENet regression registered for later manual execution.
- Game build #3 on a26b863 compiled native Windows x64 and created encrypted output; an expected wrong-password probe left a nonzero PowerShell exit code, preventing artifact upload. The complete checked feature wave through OCPS plus the explicit successful packaging return is on main `8192bb8`. OCPX remains isolated until manual validation; no claim of full runtime campaign coverage.

- Next isolated native campaign wave (OCPX): original Zaton raid choices are gated by the actual registered NPC, canonical A-Life squad and story flags; original Pilot connections Zaton ↔ Jupiter use the same-member shared checkpoint and the passenger's exact stock fare. Yar and the Pripyat signaller support the earned original repair waiver with distinct OV29 signed quotes. No new retail resources are packaged.
- Original world controllers for the Pripyat shop, former Monolith group and Noah's barge now account for the admitted party before ending an encounter; original scripts still own the effects. The signed personal HUD presents supported ammo reserve, mode, hunger and radiation using original installed UI resources.
- Rejoin no longer repeats full mounted content enumeration every frame while a saved credential is unavailable. Each verified census still checks every descriptor/range and revalidates the open archive identity at completion. Local playtest collection can check installed binary hashes against the exact kit manifest without copying game data or launching the game.
- These are source-level changes, not a four-PC playthrough or a new Windows gameplay build. The first owner-only package is tested independently on the main hotfix revision; OCPX remains in the feature branch until manual validation.

- The first protected gameplay build on `ca166455` failed at C2039 because the independent OI action outcome was incorrectly assumed to have a wallet field. Narrow compile correction `2eb4863655b16714bbeed227629f140423c9fd79` preserves the authenticated OH/OI action proof and was used for manual game build #2. The protected archive workflow is owner-only and not a public release.
- Original Skat-1 blackbox hand-in to Azot now matches both actual stock NPC response alternatives and performs the exact original physical item transfer, then lets the original three-hour game-time decryption task/timer own later completion.
- Original Zulus stock save is NPC-first, not actor0-first: fixed authored host orientation and added the original 1–2 recruited-story-NPC guest confirmation branch after exact common save, authenticated same-member rejoin and real guide contact. The separate full three-recruited-NPC `disable_ui` remote branch remains fenced. Network target remains host + up to three guests.
- Original native first role ACK requires actual verified local persistent actor/game/solve and exact guest key persisted and reread in the local protected vault; the native endpoint independently refuses missing/changed durable identity. A role admitted just before forced world retirement may reconnect without requiring an OR movement frame first. New pre-OR Windows fixture added, not run.
- Exact other-member OG7 remote paid stock reload torso phase follows the actual host's current finite native CBlend with exact member, clip, gear and monotonic phase. It does not restart the original animation on repeated packets or invent a new game action.
- Both original Pripyat electric anomaly entry/disable cycles now consider verified guests only through the actual authored stock trigger, original source object and original 15-second disable timer.
- Original Cardan repair now permits one exact supported passive guest item with an actual original stock mechanic contact and source-reviewed discount/price. The signed displayed quote is bound to the exact personal row, wear and wallet; the original native SetCondition and guest-only debit/CSE readback commit together or require recovery. No host wallet or synthetic NPC credit. Other mechanics, trading and upgrades remain separate.
- Original Gluhar disappearance-story group rendezvous now permits verified guest entry only for the actual original offline single-member group and exact native destination; original stock teleport_squad, flags and subsequent radio sequence execute unchanged. Online reset-animation is not widened.
- Original local quick-use bindings and current exact stock `slot_0..3` configuration route supported personal supply actions through the signed OI lane. Retain physical key edges across modal focus; the dialogue watcher is read-only. Original installed 4-slot HUD renders only fresh own counts and original local item icons, not actor0 inventory.

- Windows validation run 12 on `97a5ee67582d922eed0f869131f28982b189e5b4` completed both matched native Windows x64 compilation/link (0 errors) and all 363 core CTests (including the repaired Windows UDP reorder test). This is a confirmed validation revision, not a distributable ZIP or retail gameplay result. The subsequent source tranches still require their own manual Windows/game acceptance.
- Original Azot required campaign exchange: exact four-node authored dialogue and stock three-document hand-in as one verified canonical NPC custody transaction. Effects commit only after the actual group receipt; the original second member choice is retained; the original task manager owns the final task closure.
- Original paid guide Garik Jupiter→Pripyat: real pre-fee common scenario-save, exact old member retirement and subsequent verified same-member role/contact, original terminal dialogue and conserved 5000 personal guest-to-NPC payment. Actor0 wallet is not charged; uncertain settlement fences the common save for recovery. Other paid routes remain separate.
- Stock safe-base DANGER state now considers a current verified guest's actual active item and native position within the original no-weapon zone on Skadovsk, Yanov, the scientists' bunker and the laundromat. Original stock actor0 ID/ALARM/door behavior remains authoritative.
- Signed native solved gait distinguishes actual idle/moving/sprint, not the local button or passive drift. First-person guest presentation restores the supported stock sprint and airborne idle/moving cycles; legacy unknown state remains conservative.
- The original detached bag now offers existing real personal use/drop/equip/reload actions when the actually painted OH row and fresh independent OI availability agree; the exact bag basis and action ordinal are checked by the endpoint, which reuses the original native transaction protocol. Preserve the stock P/PDA binding; choose an unbound fallback for explicit world weapon pickup.
- Original ordinary container/corpse loot now supports the 19 closed stock game carrier sections and six whole reserve box types, with signed OV27 actual section/count, exact current parent roster, physical source removal and one original private native credit. Separate existing-player money and bystander custody, no scripted/quest/stash promotion or unrestricted NPC trading.
- Exact pending first-role interest can survive a bounded retransmission beyond 750ms only with a fresh current matching native actor descriptor and earlier actually issued proof. All gameplay/solver/action TTLs stay strict. Added two real localhost signed-packet relay fixtures at 180/200ms RTT for the next manual test run; they have not been executed.

- Two original native shared quest hand-ins now execute the exact original actor0/NPC Lua action and require actual canonical item custody at the selected stock NPC before the original terminal conditions advance. Beard disappearance evidence uses the original delayed task-manager reward; the anomalous grove plant uses the original scientist completion path. No fabricated item/reward or guest cash mutation.

- Native shared departure: exact original free assistant guide Pripyat→Jupiter is now exposed to the verified guest through the original choice sequence; one old-role escrow, actual original common scenario-save receipt, actual native handoff retirement and stock terminal helper. Paid guest guide and Zulus departure variants remain separate.
- Cancelled pre-writer native group travel now retains the exact detached capture, allowing only the same verified old reader/immutable package and enrolled members to restore their personal bags. Actual pending stock change-level and any attempted destination writer reject this recovery.
- Live original CAI_Stalker `xr_motivator` walker conditions consider verified party presence for 101 authored pure routes (165 merged source/destination sections), including Zaton, Jupiter, Pripyat and the underpass companions. No new stock script side effects or actor0 substitution.
- Native guest-to-host passive stock game carriers preserve exact supported loaded count/type and wear through actual native original stock factory, actor0 Take into private-independent public ruck, native owner readback and paired escrow. Source-defined initial mode only; mutable addons/secondary/jam/unsupported variants remain fenced. Passive Echo and supported suits no longer require an occupied host equipment slot; forced ruck placement is restricted to that actual newly minted credit.
- Exact signed applied native item-action receipts now present the original finite first-person action animations and return to stock idle/movement; original aim offsets/animations for verified local nonfixed optics and stock fixed scope presentation. No new game combat authority claimed.
- Original detached inventory frame and 7×14 stock cells with exact installed atlas, physical own equipment slots and current bag image; original currency and carried weight regions. Context transfers require the actually painted logical item/recipient and signed edition/serial. Unsupported stock appearance falls back to the existing list. No retail resources copied.

- Windows validation run 11 on `beeb0ecf` successfully compiled and linked the exact matched native Windows x64 development source (0 errors); 362/363 real core regression tests passed. The one failure was `journal_reorder_bound` on Windows UDP receive (`WinError 10054`). This is not a retail gameplay or distributable-kit acceptance. Seven subprocess relay sites now reuse the bounded Windows UDP reset handler; synthetic reset/other-error/other-socket assertions are retained. The next manual run must confirm the fix.
- Original Pripyat evacuation zone conditions now use the verified native party: approach may be satisfied by a participant, boarding requires the whole confirmed party and an incomplete cohort defers the original branch. Original endings and timer scripts remain authoritative.
- Eleven original guide/Zulus route choices on the host now require a matching successful stock scenario-save receipt before the original dialogue can advance. Guest initiated travel and actual end-to-end route acceptance remain separate.
- Exact same-reader host listener recovery preserves validated enrolled personal custody across a transient connection outage without a new stock save.
- Authentic detached PDA background/layout and original active-jobs key, current tracked task marker from the matching signed journal and minimap projection; original novice/Sunrise guest HUD hands based on fresh own bag and wear proof.
- Original artifact lifecycle and hidden patrol scheduling consider acknowledged guest proximity, preserving original detector/reveal logic and stock scene rules.
- Exact passive Echo, novice and Sunrise outfit guest-to-host gifting now uses the original stock creation/registration and actor0 Take with physical custody checks, exact wear and occupied recipient slot safeguards. No broad economy or unrestricted gear claim.

- Actual X8 guest document lane: six original unmarked quest documents are accepted only through native actor0 pickup, the exact active original task and matching document/counter restrictors; wait for matching genuine stock item and sequential state before accepting another mutation, including a later consistent prefix while another player acts. No scripted flag injection.
- Native original ordinary NPC inquiry graphs: four authored graphs (317 nodes), 57 source-qualified question families and exact native/shared original disable-cache and reply choices; unsupported action branches stay fenced. Seven additional item-dependent story inquiries require actual shared custody and original NPC/phrase predicates.
- Guest-to-host original reserve boxes: signed whole-item selection, original stock ammo factory/actor0 Take, exact full host and party custody readbacks, unchanged independent money/bags, no generic public weapon conversion. Six supported box types, including legacy starter 9x18.
- Original five CoP anomaly Lua server wrappers now have exact native recognition; the existing stock scheduler considers current verified guests near zones without modifying phase, dt, geometry or effects.
- Preserve the exact unfinished group vote across an authenticated role ACK gap; neither stale answers nor execution gain authority. Retain the exact already-confirmed native connection briefly after a long-session transport timeout with the original 750ms action/display freshness intact.
- Detached original minimap for a current admitted guest on supported mounted level maps, with original stock layout/compass/clock, current authenticated party marks and fallback radar where sector-specific map identity is unverified. No local stock MapManager/story simulation invocation.
- Windows validation run 10 on `1358f41` stopped native compilation at C1083, incorrect relative adapter include in a stock server script export TU. This source tranche repairs the include routing; core result handled separately. Native runtime still requires a matched manual build.

- Native shared campaign alpha tranche: original smart-terrain anomaly dialogue, registered group/recruitment reports, multi-effect original task-grant groups and exact native task attribution; no synthetic task grants or rewards. Existing policy retains stock host authority and original script decisions.
- Native guest-to-guest transfer preserves the exact supported physical stock item/CSE, condition and box remainder, independent participant bags, and paired durable custody commit. Host-side private A-Life distance now considers canonical parentless stock world carriers around all acknowledged guests without bypassing stock online/offline rules or granting item access.
- Explicit live late invitation extends the same native owner roster transactionally; a slow immutable checkpoint read can wait for fresh signed body confirmation without consuming the only native body construction opportunity. Native application epoch OCPX requires matching kits.
- The admitted remote guest can render original installed CoP health/stamina and magazine UI children from actual current own receipts, with fail-closed missing/stale state and reset/teardown guards. Not a complete native Game UI replacement.
- Windows validation run 9 on the earlier `5c3259c` revision completed all 363 core CTests. The matched native compilation failed at the `xr_FS` ownership API; corrected in `c4ae238`. Neither this later tranche nor full actual four-player playthrough is validated by that earlier run. Manual compilation and gameplay acceptance still required.

- Cooperative dialogue HUD: compact independent fading conversation cards use the original installed CoP message-box metal atlas with a charcoal bevel fallback, original warm dialogue ink and adaptive widescreen dimensions. The native reply menu, accepted speaker/NPC response and exact painted input gate remain unchanged. Source-checked; visual Windows acceptance pending.

- Independent native private medicine and consumption lane for two or three managed guests: exact per-role network capability, complete acknowledged body/stock bag cohort, separate owner action receipt and next-step revalidation before native debit/condition effect. The shared world, gear, projectile and other unsupported multi-guest mutations remain fenced. Fresh read-only inventory refresh and old historical receipts remain independent of current mutation readiness. No native runtime test.

- Original CoP group sleep now uses one ticket and unanimous vote from all exact acknowledged managed owners in the same original native restrictor, one stock clock callback, separate native condition/custody plans and complete wake receipts. Ordinary supported monster melee chooses an exact visible hostile managed body across the current group, reborrows the chosen role at the stock marker, and queues only its own condition effect. Unsupported attacks and specialized effects remain fenced; no Windows gameplay claim.
- Original Jupiter scientist scanning and squad recruitment predicates and original helicopter investigation gates are reviewed against actual shared host story state. A departing native bag no longer faults another member's independently proven pending transaction; common saves still require complete settlement. In-game preflight catches source/worker failure without retaining a stale attempt. No separate multi-copy launcher.

- Four-party staged native admission path: exact locally provisioned party identities and sealed stable party handoff; actual independent durable owner, live ACK/solver and prospective native body preflight before each additional role. Existing roles are refreshed before pending admissions; the third waits for the second's real solve. Legacy shared action mutation remains single-guest; no four-player Windows gameplay claim.
- Per-owner native attribution high-water and anomaly contacts/radiation clocks; original CoP A-Life predicates for twelve exact conditions including the Jupiter scientist quest prerequisite. Ordinary verified inert stock inventory containers now support the six original supply types through actual native child unregister and independent private credit, excluding scripted/quest/secret containers. No retail resources included.

- Native NPC contact now preflights and commits the complete independently verified physical-owner cohort before exposing its rows to the stock contact callback. The old one-owner fallback only applies with exactly one held body; incomplete or changed membership cannot publish a prefix. Original surge-dependent dialogue predicates read the exact installed original manager through verified native Lua metadata, with 61 original XML references identified; no execution of an arbitrary callback. Source-only scope, not a retail gameplay claim.

- Native seed handoff has separate bounded owner lanes and independent retirement witnesses, while production still admits one active managed role. A current actual local solve can sustain motion/context across a stale sent observation without extending input permission or receipt age. Initial pristine party creation authorizes one distinct original native first-body condition receipt per sibling, not on restore; an ACK gap for one guest no longer erases another guest's valid host-death rollback presence.
- Original CoP shelter objective keeps the genuine stock guidance if any independently acknowledged guest is still exposed, even when actor0 is protected. The original task completion remains unchanged. Durable guest wound treatment permits a proven idle held native PM within the existing exact stock owner lane. NPC render tracks reject invalid transforms, make half-turn interpolation deterministic, and bound recipient presentation ranking. Native compilation and actual gameplay remain untested.

- Four-person native integration: reserve each exact native participant before allocation/attach; verify independent mutable body, camera, inventory, animation/model and controller resources, then retire only that owner's claim. Independent live/retained personal custody lanes now merge audited members into the same group checkpoint and recheck all retired members before sealing it. Managed reconnect rejection closes the actual role/control first and retains its exact tombstone until retirement. The native Registry's simultaneous activation gate remains conservative.
- Original CoP source integrations: six exact stock location predicates used by 200 XML references; verified multi-flag dialogue closure candidates; independent ordinary guest item reach rather than a blanket three-metre host tether. New drops still require valid native ALife placement. Vanilla surge preflights the complete acknowledged guest group, separately settles shelter/condition effects, and recognizes a verified same-physics-step repeat/final continuation. No original retail scripts/configs are distributed.
- Buffered remote locomotion follows the rendered capture segment. Nearest NPC render, identity and perception rankings preserve the existing distance/ID priority while sorting only the bounded retained prefix. This is a source-level optimization, not a measured frame-rate improvement. No automatic builds or gameplay tests were run.

- Four-person native integration prerequisites: protected PHWorld body slots for three independent guests, actual per-body contact receipts, distinct trajectories/stance/static impact, and verified same-world pair collision. The native story context now keeps three exact protected role proofs, and retired guest inventories are retained by stable identity during sequential same-world role switches. Actual simultaneous activation of three managed gameplay bodies is still blocked by remaining provider admission/custody barriers; the new physical fixture is not a retail test.
- Native NPC sight reads the complete acknowledged party and ranks the actual visible hostile candidates independently of join order, including private-body occlusion. Stock stalker gaze and ordinary mutant look observation are composed without widening attack permissions. Visual combat lanes now use exact independent OV8 freshness rather than requiring identical paced OV4 grants; idle heartbeats and bounded physical-scene nearest selection reduce repeated work. Actual loose weapons, original script-class outfit and Echo meshes are observed as read-only stock scene objects. Original gravitational Medusa class and verified ordinary binder removal support exact passive native pickup; anomaly-owned artifacts and belt effects remain separately gated. Source validation only, no automatic Windows build.

- Four-person development target: one host plus up to three managed guests in the same location. The native connection slot, live ACK roster, protected motion ownership, pending body reservations, managed dialogue visit bank and durable guest-party profile group now have explicit independent identity checks. One shared quest-transaction owner invalidates pre-write visits, while the actual saved group's inactive members retain their own inventories. The radar distinguishes observed teammates with individual session-local markers and a bounded name/distance legend. Native CActor/physics/contact and full simultaneous live inventory admission remain conservative; this is not yet a four-player retail campaign.
- Original CoP stock public supply pickup for exact ordinary non-story/non-secret scripted items, with actual native destruction/unregister and owner-specific credit; public alias drop remains disabled. The original confirmed marked-only surge final uses the pinned native health-property semantics for the exact existing personal mark, not a new achievement or anabiotic action. [Four-player acceptance](docs/campaign-acceptance-ru.md) must still be run manually after a matching Windows build. `main` now tracks development checkpoints, not a stable release.

- Original CoP 1.6.02 source compatibility: independently evaluated mounted stock script/config hashes, original timed surge with per-player shelter and terminal unprotected-guest native death/party rollback, private survival counter persistence, and refusal to restore a transient anabiotic flag without its full native lifecycle. [Manual surge acceptance](docs/vanilla-cop-surge-local-ru.md); positive anabiotic/achievement effects remain incomplete.
- Original CoP private stock item class registrations: medkits, bandages, antirad and foods recognize the real installed ordinary one-use classes; host applies the timed radiation reduction and food health effects. PM/FMJ, novice outfit and Echo private class and CSE identity use the exact installed registration witness. Public script-backed item promotion remains separate. [Private supply scope](docs/cop-private-supplies-ru.md).
- Guest original dialogue menus now admit verified passive silent routing questions and terminal story flag followed by exact speaker closure, without affecting the host's own talk. Native NPC firing preserves observed stock sight/recoil; shared sleep callbacks use the agreed duration even after the UI is hidden. Live native peers no longer inherit the one-minute menu probe deadline, with exact fresh receipt retention and checkpoint/route rejoin regression fixtures. Source checks only; manual Windows runtime validation is still required.

- Source integration of an authoritative host-side managed native actor with independent personal custody, solved movement, restricted stock interactions, native condition effects, and coordinated same-location recovery. Guest rendering follows the actual host roster and supported stock model/animation observations rather than a second guest A-Life simulation.
- Supported original multi-condition quest progress and turn-in of an exact active repeatable quest, without duplicating rewards or overwriting terminal history. The shared journal shows confirmed current native map objectives.
- Native passive novice outfit pickup (`0`, carried only); selected ordinary antirad/food extraction from a supported stock box (`Q`), independent native ownership and action receipt proofs. Existing commands remain negotiated independently.
- Real supported mutant cycle/phase/speed presentation, actual host physical palettes and visible artifacts, improved interpolation and large-object renderer bounds. No claim of complete NPC AI, anomaly particle synchronization, door/vehicle interaction or all-item transfer.
- Exact accepted stock arrival image is pinned through native level replacement. Repair cannot silently substitute a new campaign. Same-location party rollback and late join remain gated on runtime acceptance.
- Subsequent source integrations: exact active failure/cancellation conjunctions, repeat restore of the consumed arrival slot, live original novice outfit world palette, native stalker leg cycles with known-age correction, source-aged ground observations with retry/withdrawal and actual original stationary looped anomaly particle group visuals admitted through the same bounded exact native spatial membership. No guest detector slot or unrestricted scripted anomaly behavior is claimed.
- Current follow-up: actual ordinary narrative flag-only choices, passive outfit drop and pickup (9 / 0), finite native anomaly Play births with bounded pending visual allocation, friendly/neutral stalker sight and exact flesh/tushkano reaction, managed private role nickname display on both host and guest, actual scene model retry, checked menu Join settings and verified cold first enrollment export. Shared campaign remains source-integrated, not end-to-end accepted in retail Windows.
- Actual ordered narrative flag replacement, CoP symbolic info references with exact installed native source proof, prompt replacement of obsolete partial quest journal editions and verified straight-line quest guidance. Fair scene allocation and transactional NPC model catalog.
- Passive actual native Echo detector pickup (right bracket), independent owner custody and checkpoint identity; no active scanning. Exact ordinary CHairsZone/CAmebaZone host skeletal visual palettes and atomic prop model-catalog retries. Fixed uninitialized destruction flag in detached item constructors.
- Observed unsafe stock game-clock jumps fence stale common saves/personal condition and reconnect until verified recovery. Shared sleep source integration uses the bundled original sleep UI, a common canonical sleep restrictor, a guest F8/F9 vote and one host-confirmed stock clock mutation with exact native condition settlement and original wake flag/audio/UI cleanup. Solo path unchanged; unknown or incomplete shared effects remain fenced. [Source scope and manual acceptance](docs/native-shared-sleep-source.md). No retail validation yet.
- Exact installed AtmosFear compatibility for a shared shelter task when the guest is proved outside all original covers; no generalized script health/wave replacement or game assets distributed.
- Native party radar based on the verified own body and fresh party positions, separate HUD layout; actual passive Echo drop and pickup round trip, final retired Handoff check before a native map transition. Supported stock aliases enter exact contact/melee lanes; compound stock anomaly geometry with value-only rechecked sources. Actual original task terminal consequence through stock SetTaskState and ordered receipt.
- Original ordered multi-info conditions now advance, complete or fail one actual active stock task, with one optional independently witnessed original terminal currency credit. Passive native V5/V6 condition evolution between dialogue clicks no longer invalidates unchanged items/slots/wallets; the commit receipt still uses the exact current native state. Reliable dialogue replies tolerate bounded role ACK/presentation gaps, never re-execute a committed original choice, and require recovery on conflicting completion evidence. Host dialogue cards associate the accepted player's verified nickname, selected text and NPC reply; reply input requires a current painted viewport.
- Original shared sleep button now shows the real consent state; cancellation clears the exact old ballot without needing an unavailable body ACK, waking does not require the old stationary bed pose after original UI cleanup, and transient stock sleep story flags fence common writes and travel. No automatic consent or repeat time mutation.
- Actual active Echo slot (Backslash, PM holstered, `]` pickup, `[` inactive drop), native stock artefact contact/reveal and exact V6 save/rejoin identity. The bounded lane does not claim detector HUD, beep, held model, unrestricted equipment or arbitrary artefact pickup. Independent V6 psyche uses exact native condition storage and live PSY display; legacy unknown stays unknown. Verified ordinary telepathic anomaly pulses can change actual psyche/HP/power, not generalized scripted emissions.
- Actual native stalker torso, head and leg cycles, and supported global/script visual groups (OV10 optional extensions). Exact local authored partitions/phase and resource checks; no execution of remote Lua, generalized AI or IK.
- Exact supplied AtmosFear3 script/config compatibility now observes the original actual repeated psychic pulse and applies the genuine stock native condition receiver only for a separately proved unprotected V6 guest outside the entire original cover roster. Independently sheltered guests receive no pulse. Exact mounted files, original callsite, weather/scene/role, serial and game clock are checked; unknown data refuses rather than reusing the host's survival flags. The original first moving wave additionally applies a single stock psychic impact at an independently observed crossing (or confirmed exposure following cover), without retroactive catch-up or a repeat on rebind. Final lethal condition, anabiotic, protected guest gear and visual postprocess remain outside this lane. No raw game scripts/config distributed.
- Current native source integrations: exact passive jacket wear in V7, private reversible original rig/armor-table preflight, nonmutating stock effective-hit/wear preview, actual protected OUTFIT_SLOT custody primitive and exact native condition/wear receipt (no active runtime armor); additional ordinary fracture/tushkano projectile outcomes and stock NPC weapon threat lanes; actual delivered-item terminal quest flags and one reward; bounded sleep ballot/rejoin recovery and independently latched emission checkpoint readiness.
- Further integrated native source scope: exact free-idle head-only sight for native AI_STL_S; ordinary direct Snork/Pseudodog supported target states; original compound task completion after one verified NPC medicine handoff and ordered information outcomes; bounded timed combat and ground-observation renegotiation. The native loaded group requires actual ALife actor ownership plus the exact reader scene/load serial. The exact original second wave can confirm a guest in unconditional cover; a witnessed exposed or conditional-only crossing blocks new durable saves/transitions until verified recovery, not an invented death or a full survival implementation.
- Independent native detached survival info snapshot V8 (two exact INFO_DATA flags; unknown original Lua counter stays unknown; no personal mark/drug award or final survival yet). Exact saved ordinary outfit skin/CForm/slot inverse in private owner scope. Supported original task acquisition after a verified pure narrative prefix. Same-stock-load personal custody, bounded full NPC name catalogue repair and read-only accepted dialogue speech through temporary reply gaps. Separately negotiated OV10 native gaze observation for identical local stalker rigs, with bounded interpolation of original callback rotations and no inferred target or stock AI mutation.
- Further integrated native source scope: original host dialogue answers for explicitly subscribed managed observers; the exact finite direct NPC handoff now covers all six ordinary supplies. Actual protected anomaly contact no longer demands stock Ready and admits the exact CoP hairs class alias; sleep wake boundaries reject stale issued motion. V8 native survival custody remains exact until a genuine personal producer exists. The exact private worn FireWound receiver consumes stock native armor Hit wear and actual health/power/wound/bag receipt; public active outfit remains closed pending the remaining hit/restore paths. Separately negotiated OV9 carries actual ordinary NPC finite reload phase from the same held/action observation; local correction never repeats a shot.
- Further integrated native source scope: original host non-offered canonical speech and original ordered pure narrative give lists with one removal; actual held hand/back mount and reload support-bone observation, bounded observer early-feedback crossing until independent permit. Exact native private bag pre-writer proof and failure fence. The scoped armor-condition receiver now includes ordinary melee, actual destructive static Strike and closed one-pulse HP/power zone types; active outfit admission remains closed. One exact pristine visible original af_medusa has actual native public removal/private passive CElectricBall/CSE custody, with separately negotiated OV11 pickup and confirmed 0/1 HUD count on SEMICOLON. No artifact belt effects, dropping, generic artifact pickup or runtime verification.
- **Verification checkpoint:** [332eb0d](https://github.com/roxas458/OpenXRay-Multiplayer/commit/332eb0dd2904fdffc648bbf6113d291e7c738515), 196/196 source checks and full pinned source overlay composition; subsequent native sight replication has 197/197. [6cca91d](https://github.com/roxas458/OpenXRay-Multiplayer/commit/6cca91d7c8470c7d74b6a1cd0021e4e6a3f32996) has 199/199; subsequent finite reload replication has 200/200. [094c99f](https://github.com/roxas458/OpenXRay-Multiplayer/commit/094c99fc7b34bfc2d0b547c520eeec5ed9e757c6) has 205/205; subsequent negotiated Medusa pickup has 206/206. No new compilation, CI or actual GOG gameplay run. Windows builds are user-started only; Linux deferred. See the [current feature matrix](docs/native-guest-feature-matrix-ru.md) and [manual Windows validation](docs/windows-managed-contact-local-ru.md).

## 0.15.0-dev — Authoritative Shared World & Drop-in Campaign foundation (historical initial feature stage)

- Typed drop-in offer and snapshot pieces are exercised through an explicit loopback-only read-only preflight. Experimental menu checks the live host and local immutable export; **native gameplay admission/loading remains disabled**.
- Independent bounded durable guest profiles; starter state is enrolled once per campaign/guest identity, with compare-and-swap updates. No native actor inventory application yet.
- Capture and locally stage verified host-native save metadata. Opt-in trusted same-PC packages have a durable campaign lineage, immutable generated files, disk quota and guest non-loadable quarantine. No remote save import, no automatic guest load.
- Complete online host NPC roster verifies same-world/epoch observation integrity before matching unique story NPCs. Separate local AI and physical simulation are still present.
- Quest journal includes the host world epoch; partial/stale baselines cannot complete the campaign bootstrap after rollback. Ordinary same-map QuickLoad fences the journal; controlled travel freezes the ready roster.
- Captured online NPC provenance is tied to actual save and stock registry lifetime. Read-only host-native stalker export does not mutate stock owner, flags or client data; native guest replica creation is not implemented.
- [Acceptance requirements (Russian)](docs/authoritative-world-0.15-ru.md). Older wire builds are incompatible; retail Windows drop-in not yet implemented or tested.

## 0.14.0-dev — Shared World & Cooperative Continuity (feature branch)

- Wire v17 admits only compatible builds. Both roles report real, ordinary dropped supplies in Shared Campaign; the host checks bounded, level-scoped observations and relays non-interactive world meshes from installed game assets. Six stock consumables are supported; owner pickup removes the view. No native item cloning or cross-backpack ownership transfer.
- Recycle retired host NPC/mutant observation slots and distinguish living HP from corpse markers; do not mutate guest AI.
- Page through up to 64 actual host dialogue options, with host authorization retained and no guest reward scripts.
- Display the host’s live shelter objective and verified map point to guests; damage and emission scripts are still local.
- Correct late-entry motion clocks and use reliable final NPC position/yaw after missing movement updates.
- [Russian two-instance acceptance guide](docs/coop-0.14-ru.md). Retail Windows gameplay must still be verified.

## 0.13.0-dev — Shared Campaign & Party Checkpoints (feature branch)

- Opt-in campaign admission uses both real spawn and graph GUIDs; wire v16 rejects older builds. Free Play remains separate.
- Guests can initiate eligible nearby NPC dialogue without the host aiming at that NPC. The host executes the real dialogue choice and publishes observed task changes. Quest items and rewards stay with the native host actor.
- Group checkpoint rollback on a player's death, with per-member immutable saves, prepare/commit/loaded receipts, verified recovery of a previously sealed checkpoint and no automatic overwrite of a solo slot.
- Read-only squad supply reserve in the host's backpack; `Alt+U` shows counts. No physical inventory transfers.
- [Russian Windows two-instance acceptance checklist](docs/coop-0.13-ru.md). No retail Windows or full-campaign pass is claimed by this branch.


## Unreleased — 0.12.0-dev, party visuals and feedback
- Distinguish an empty outfit slot from unresolved appearance. Resolve local outfit actor visuals, removable prop bones, an active off-hand detector and a head-mounted torch against installed models.
- Add party nicknames, teammate aim cards and a dialogue feed; replicate bounded display information without running guest quest effects.
- Wire v15 uses adaptive motion buffering and measured ENet latency. Environment presentation remains separate from guest AI, damage and saves.
- Manual Windows workflow only; no base-game data included. See [retail acceptance steps](docs/coop-0.12.md).

## Unreleased — 0.11.0-dev, host world presentation and campaign coordination

- Use the actual host's localized NPC name; show a world-space host-position tag and override native guest UI names only for a fresh, unique story match. Leave gameplay AI, local hits and saves alone.
- Separate ENet player/NPC motion from reliable controls, buffer source times, preserve reliable lifecycle and repair lost final updates. Apply gaze on remote animated humanoid bones without rotating the feet.
- Add a navigable host quest journal, verified local checkpoint cooperation, and consent-based native travel. Optional ordinary-item offers persist consent receipts; physical delivery is not implemented.
- Keep manual-only workflows and Windows 0.10 portability fix. [Acceptance, architecture and limits](docs/coop-0.11.md).

## 0.10.0-dev, co-op interactions

- Added a native Cooperative / Кооператив launcher, Host/Join fields and live transport status without PowerShell. No retail UI resources are copied.
- Added same-level player markers to the native radar and PDA map without writing persistent spots.
- Added v13 held-section replication, installed world-model attachment to the animated peer rig, and a real local movement response against fresh peer poses. Unrelated AI/physics and ordinary single player are not globally intercepted.
- Added host-authorized invitations and actual dialogue choice selection, participant attribution in a transient HUD feed, and detection of a newly granted host quest. Guest campaign display is a read-only mirror, not a copy of the stock solo save.
- Preserved the 0.9 MSVC endpoint reset fix and manual-only Windows build. See [retail acceptance and restrictions](docs/coop-0.10.md).


Development milestones are recorded here. They are source updates, not promises of playable releases.

## 0.9.0-dev — Host campaign monitor

- Opt-in native host observations of online stalkers and mutants: new incarnation on ID reuse/respawn, position, yaw, normalized health, hostility to the host, death and retirement.
- Read actual PDA task occurrences and child goals, and show bounded read-only host records in a guest HUD with local content labels. No guest AI/physics or quest/reward callbacks.
- Protocol 12: bounded authority, revisions, deltas, late-join snapshots and reconnect. Old peers are rejected. Added transport, native capture, bridge-to-HUD and identity tests. [Manual validation and limitations](docs/campaign-0.9.md).

## Unreleased — 0.8.0-dev co-op playtest fixes

- Deliver the newest valid pose per sender after a burst. Exercise host and two guests over real local ENet, including stale poses, recovery, departure and rejoin.
- Fall back to the local actor's default outfit or an installed catalog mesh when the current local skin is missing. No peer can supply a file path.
- Register the remote model using its current animated bounds, repair uninitialized visual bounds, and preserve the renderer's main/auxiliary pass contract. Added a headless pinned-engine frustum/teardown test. Still a visual proxy, not a second campaign `CActor`.
- Wire protocol and manual-only build policy are unchanged. See [validation](docs/validation-0.8.0.md) for what still requires two retail installations.

## 0.8.0-dev — Native Actor & Physics Foundation

- Bind the single-player local pose to the engine's actual g_actor rather than the current camera/control entity.
- Add an opt-in isolated native ISpatial_DB for private CPhysicsShellHolder/CCF_Shape proxies. Register, move, query and unregister these objects with per-session ownership. This is not the campaign CObjectList.
- Validate capsule-like query bounds, compute enclosing spheres, preserve actor tokens while present and isolate per-peer update errors.
- Retry missing locomotion cycles, retain visual fallback on native body allocation errors, and avoid learning a new outfit against an obsolete local mesh.
- Add registry reconciliation and shape bounds regressions; add -NativeSpatial, independent from the existing inactive movement-controller mode.
- Full remote CActor spawn, active dynamic physics and campaign object registration are deferred: pinned CActor::net_Spawn touches singleton, script, map and scheduler state. No build or gameplay verification. Protocol v11, license notices and manual workflows retained.

## 0.7.0-dev — Cooperative Runtime Continuity & Remote Presentation

- Service existing ENet sessions when the local actor pose is transiently unavailable; never publish fabricated coordinates. Keep the existing level and actor teardown boundaries.
- Keep transport alive on presentation exceptions; retain trusted local mesh fallback and resolve remote models against the local catalog even when the current local model is unavailable.
- Freeze stale movement animation after a short gap while retaining the two-second expiry.
- Add an isolated two-process bridge runtime regression with a temporary host pose outage, plus replica recovery tests. Optional OXRMP_PORT supports isolated tests; default remains UDP 29860.
- Wire v11 and manual workflows retained. Windows build and in-game visibility are not verified.

## 0.6.3-dev — Critical Remote Player Visibility & Network Runtime Fix

- Enable the pinned engine's existing always-active flag during an OXRMP level session and restore an override on teardown. Record focus, pause and frame heartbeat.
- Avoid disconnecting on a single transient invalid actor frame; use body orientation when the camera is temporarily unavailable.
- Flush published poses immediately; report first TX, raw RX, accepted samples, visibility and pose rejection reasons.
- Add independent per-launch transport logs and enable upstream forced/unique logs. Report native visual gates and level-bound filtering.
- Extend loopback and replica expiry/recovery coverage. Preserve protocol v11, existing rendering bounds, licenses and manual-only workflows.
- Windows compilation and in-game visibility still require validation; this is a source candidate, not a confirmed gameplay fix.

## 0.6.2-dev — First Unified Native Windows Build Candidate

- Prepare versioned Windows x64 build and core regression candidate from 0.6.1.
- Build/test results pending; no claim of successful compilation or gameplay.
- Main workflows remain manual-only.

## 0.6.1-dev — Advanced Native Runtime Stability & Pre-Build Validation

- Enforce packet length and host control-message identities; own incoming ENet packets with RAII and require the actual ready flag.
- Align private address parsing with the launcher; add boundary and round-trip tests across all wire v11 message types.
- Avoid restarting already consumed one-shot actions after model replacement, cache local mesh checks per session and back off failed model creation.
- Add read-only patch and MSBuild XML preflight flags; invoke them before the manual Windows build steps. No push-triggered workflows.
- No build or gameplay test executed; full CActor registration and physics remain pending.

## 0.6.0-dev — Unified Native Runtime & Integration Audit

- Consolidate frame and teardown entry points into a single Level.cpp implementation with a narrow API in Level_network.cpp.
- Skip native presentation/world scans before admission; clear the session when the local actor ID changes.
- Fix rejection/closed-connection ordering, filter unready peer state traffic, expire unready members, send recent poses on ready.
- Return logical test items to the last accepted player position on departure; never alter native inventory.
- Validate loaded level bounds and locally installed model names before remote visual creation; replace native shape only after construction.
- Make native world state application separately opt-in with -ApplyWorldState; keep observation/diagnostics available.
- Fix loopback readiness assumptions and add regression cases for interpolation, late join and item recovery.
- Check 14 exact pinned upstream edit anchors, update MSBuild overlay marker, avoid legacy Windows near macro, latch native frame errors until teardown.
- Wire v11 retained. No build or runtime test performed. Native remote actor registration and solver integration remain pending.

## 0.5.8-dev — Native Item Spawn & Identity Foundation

- Protocol v11 adds ground coordinates to native item snapshots; held and unavailable records have zero coordinates.
- Terminal retirement records prevent resurrection of obsolete tokens; unique identity matching rejects ambiguous local or host records.
- Experimental explicit host-only test spawn through CLevel::spawn_item and the engine spawn packet. One request per process; no network-triggered spawning.
- Native clients compare loaded item identity and condition without modifying inventory.
- Actual remote native ownership transfers, client spawning and applying condition remain pending.
- Extend codec, matching and late-join regression tests; no builds or tests executed.

## 0.5.7-dev — Native Inventory Ownership Observation & Item Replication

- Protocol v10 adds distinct host-only native item records (token, identity, section, revision, location and condition).
- Observe successful GE_OWNERSHIP_TAKE/REJECT for the local actor, retire bindings on object destruction and scan actual host inventory/previously dropped items.
- Bounded session token registry; stale or duplicate snapshots rejected; late join/reconnect receives current records and unavailable tombstones.
- Opt-in NativeInventory switch; never write native item lists, execute remote ownership packets or spawn duplicates.
- Add native codec, registry, token reuse and loopback recovery regression tests. No builds/tests executed.

## 0.5.6-dev — Shared Inventory & Native Interaction Foundation

- Protocol v9 adds item transfers, host item snapshots and bounded native container section-count snapshots.
- Host logical ledger validates unique item identity, current owner, revision, recipient, proximity and request sequence. Synthetic test items only; no native ownership events.
- Observe explicitly selected CInventoryBox contents, send changes and late-join snapshots; compare local copies without mutating contents.
- Read local CInventory/CInventoryItem section fingerprints for diagnostics in opt-in catalog/discovery mode.
- Review pinned RayLink ownership and inventory-state architecture; independent implementation.
- Add codec, ledger, mirror and loopback/late-join regression tests. No automatic builds or tests executed.
- Native pickup/drop/transfer and actual client use hooks remain pending.

## 0.5.5-dev — Native World Object Binding & Shared Environment

- Add explicit level/name/section/visual catalog and stable object fingerprints; reject ambiguous entries.
- Bind CPhysicObject animation endpoints and CInventoryBox status flags to the existing host snapshot protocol.
- Native entries are observation-only at the host; client requests cannot mutate their logical records independently of real engine state.
- Apply confirmed revisions once per local binding/session; retry unresolved or in-use objects and restore snapshots on reconnect.
- Add local section-multiset inventory diagnostics, not item replication or ownership changes.
- Add candidate discovery, launcher catalog option, binding and observed-state regression tests.
- Protocol v8 retained; no build or runtime test executed.

## 0.5.4-dev — Host World Synchronization & Interaction Runtime

- Protocol v8 adds interaction requests and host world snapshots.
- Host-owned bounded door/container catalog, revision checks, proximity checks using recent reported player poses, duplicate and rate filtering.
- Clients maintain a revision-checked mirror; late joiners receive current snapshots.
- Native bridge exposes trusted registration, query and request APIs; no stock game object hooks or mutation yet.
- Gate inactive native movement allocation by loaded level bounds, cache stance dimensions, clear remote actors on connection epoch change.
- Review pinned RayLink architecture; no source copied or linked.
- Add codec, world runtime and loopback/late-join regression tests. No builds or tests executed.

## 0.5.3-dev — Character Controller & World State Foundation

- Protocol v7: normalized read-only game health in pose snapshots, bounded at 1000.
- Optional private CPhysicsShellHolder and CPHMovementControl allocation, stance box and position updates; no active solver body or callback binding.
- Standalone revision-checked door/container state model; no networking or live object mutations yet.
- Reject ambiguous local outfit-to-model mappings; preserve the exact appearance priority.
- Extend codec, replica, relay and world-state regression tests.
- Manual-only builds; no compilation or runtime test performed.

## 0.5.2-dev — Native Query Object & Contact Lifecycle

- Private per-participant registry with nonreused tokens and bounded capacity.
- Optional independent CGameObject with native CCF_Shape, updated per pose and queried explicitly; never registered in campaign or solver.
- Local/remote and remote/remote contact enter/exit detection; no force response.
- Learn trusted local outfit-to-model mappings for fallback appearance.
- Repair malformed PowerShell launcher parameter block; add opt-in NativeObjects switch.
- Add registry and contact lifecycle tests. Protocol v6 retained. No builds or tests executed.

## 0.5.1-dev — Remote Actor Lifecycle & Collision Queries

- Protocol v6 adds read-only outfit, helmet and backpack section fingerprints to pose snapshots.
- Session-owned RemoteActor stores identity, appearance, equipment and geometry independently of its replaceable visual.
- Add stance-sensitive overlap checks and native ObjectSpace static ground probes; query-only, no physics response.
- Capture actual local inventory slots without creating remote inventory items.
- Audit CGameObject registration, script binding, spawn flags and CPHMovementControl ownership requirements. No native registered CActor, solver body or object interaction replication yet.
- Extend codec, replica, relay and bounds regression coverage; manual-only builds remain disabled by default.

## 0.5.0-dev — Remote Appearance & Reliable Action Foundation

- Protocol v5: model appearance fingerprints and separate sequenced jump/landing messages over reliable ENet.
- Capture short motion transitions before periodic pose sampling; deduplicate, bound and expire pending events.
- Resolve appearance only through a local bounded mesh catalog; retain fallback for unknown assets.
- Replace a remote player's visual instance without resetting unrelated peers; preserve action sequence on model replacement.
- Audit native CActor spawn/destruction: local player identity, camera, news and inventory registries need isolation before full actor integration.
- Add appearance, codec, replica and transport regression cases.
- Physical collision, synchronized inventory and full native actors remain pending. No new builds or tests executed.

## 0.4.5-dev — Advanced Remote Player & Animation Synchronization

- Wire protocol v4 adds bounded body yaw, locomotion and movement direction to pose packets; incompatible with v3.
- Native adapter samples real actor movement state; proxy selects safe model-dependent directional, crouch, run, jump, fall and landing cycles.
- Interpolate body yaw across the shortest arc, including the +/-180 degree boundary.
- Add codec, interpolation and transport regression coverage.
- Define future equipment and full actor lifecycle contracts; neither is implemented in-game.
- Manual-only builds; source changes not compiled or tested.

## 0.4.4-dev — Connection Recovery & Multiplayer Stability

- GitHub Actions is manual-only; no push-triggered builds.
- Bounded retry delay of 1, 2, 4 and 8 seconds for transient connection loss.
- Clear stale session replicas and local sequence state on retry; explicit rejection blocks retries until level reload.
- Add deterministic retry-policy tests and reconnect regression coverage.
- Prior 0.4.3 native Windows/Linux and core CI passed; 0.4.4 source has not been built or tested.

## 0.4.3-dev — Remote Player Rendering Fix

- Actual Call of Pripyat test: successful client admission, host pose reception, proxy creation and teardown; no visible remote player.
- Create separate named model-pool instances instead of duplicating the active actor model.
- Restore skeleton bone visibility; select safe default idle/walk, torso and head cycles.
- Retry invalid sector lookup and report registered state, sector validity, visible bones, distance and render submissions.
- Preserve protocol v3. Native and core CI passed; actual rendering validation pending.

## 0.4.2.1 — Windows Playtest Packaging

- One-command local Windows build and ZIP preparation, with original and upstream notices.
- CI full-kit packaging validation without full-kit upload.
- Experimental single-DLL mod overlay artifact, with matching upstream build reference and notices.
- Engine remains 0.4.2-dev; actual gameplay test pending.

## 0.4.2-dev — First Windows Build & Cooperative Gameplay Validation

- Verified the previous Windows x64 full-solution build and Linux native component build.
- Added a separate-process host/client smoke test.
- Added local Windows playtest preparation, start and diagnostic scripts.
- Improved model initialization and participant diagnostics.
- Core CI passed; native 0.4.2 and actual game runtime validation are separate checks.
- Added project documentation and MIT licensing for original OXRMP code.

## 0.4.1-dev — Native Runtime Validation & Remote Player Stability

- Adaptive interpolation and stale/teleport recovery.
- Movement hysteresis and heading stability.
- Private IPv4 binding tests and Windows MSBuild integration.
- Windows x64 solution and Linux xrGame compile verified; no actual gameplay verified.

## 0.4.0-dev — Remote Actor Integration & First Cooperative Runtime

- Experimental render-only remote player proxies.
- Private LAN address support, proxy lifecycle and optional animation cycle selection.
- First successful Linux native compile after pinning Ubuntu 24.04.

## 0.3.0-dev — Native Player Synchronization & Engine Runtime

- Player position, look direction, movement hint and sequence replication.
- Host player ID, interpolation, presence and stale sample handling.
- Native actor sampling and patched engine CI.

## 0.2.0-dev — Native Engine Integration & Multiplayer Core

- ENet local endpoints, binary control protocol and readiness events.
- Initial native bridge and focused RayLink architecture review.

## 0.1.0-dev — Source Integration & Session Foundation

- Sixteen pinned external references as submodules.
- Original C++ session foundation and tests.
- Source attribution and initial architecture documentation.
