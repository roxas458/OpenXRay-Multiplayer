# OMP integration research: canonical original-task failure

## Reference boundary

The following public sources were examined for co-op design and feature behavior, not game-script implementation. No retail scripts/assets were downloaded, and no external source code was copied in this change.

* [xray-omp/omp-gamedata](https://github.com/xray-omp/omp-gamedata) and its [script listing](https://github.com/xray-omp/omp-gamedata/tree/master/scripts): public metadata indicates a player/session/event separation. No license was identified for the gamedata. Only names and repository metadata were inspected.
* [xrLil-Batya/omp-x64-gamedata](https://github.com/xrLil-Batya/omp-x64-gamedata) and its [script listing](https://github.com/xrLil-Batya/omp-x64-gamedata/tree/main/scripts): an extended gamedata includes named regional dialogue and effects files. No license was identified for the gamedata. Those files may contain edited retail scripts; their contents were not fetched or used.
* [cranebeaker/stalker-soc-coop-fixes README](https://github.com/cranebeaker/stalker-soc-coop-fixes/blob/main/README.md), [quest dialogue notes](https://github.com/cranebeaker/stalker-soc-coop-fixes/blob/main/patches/quest_dialogs/NOTES.md), [repeatable quest notes](https://github.com/cranebeaker/stalker-soc-coop-fixes/blob/main/patches/repeatable_quests/NOTES.md) and [task guard notes](https://github.com/cranebeaker/stalker-soc-coop-fixes/blob/main/patches/task_guard/NOTES.md): shared task state, prior grant status, current active task, and late join must determine available conversation actions. The [license](https://github.com/cranebeaker/stalker-soc-coop-fixes/blob/main/LICENSE) explicitly restricts the MIT grant to original tooling/tests, excluding edited game files. No patch source was copied.
* Public feature descriptions: [xrMPE Call of Pripyat 0.8](https://www.moddb.com/news/xrmpe-update-08-call-of-pripyat-coop-release), [Shadow of COOP](https://ap-pro.ru/forums/topic/4649-shadow-of-coop/) and [Clear COOP](https://ap-pro.ru/forums/topic/6156-clear-coop/). These are behavior references only; no implementation or assets were imported.

## Independent native adaptation

The pinned engine's `SGameTaskObjective::UpdateState` checks failure information before completion information. Previously the OXRMP typed stock quest admission rejected **every** objective with failure information, including unrelated dormant tasks; a genuine original cancel/fail choice could never transition the canonical root. This is inconsistent with a shared active-task menu and can unnecessarily hide a separately supported task.

The native overlay now exposes the read-only loaded `m_failInfos` list. A reviewed original static single-root task may have one to four distinct conjunctive completion flags and zero to four distinct conjunctive failure flags. All must match its actual loaded native objective in original order, both terminal conjunctions must still be false, and no completion/failure flag may overlap. Each active unrelated root contributes both terminal conjunctions and both actual held subsets to its stale-choice witness. For completion or failure, the selected original `give_info` must be exactly the last missing condition of the corresponding stock conjunction; for grant or any terminal effect, the exact unrelated held flags must remain unchanged. After the sole native info mutation, read back every affected and unrelated terminal flag before `UpdateState` and once more before issuing rewards or the journal receipt. One selected exact original `give_info` action must affect exactly one root, and all other active roots must remain unchanged. The original engine's `UpdateState` must return the expected completed or failed state for terminal actions. An earlier missing condition may now be committed as a nonterminal step: the exact complete canonical known-info registry gains only that flag, the task remains in progress, all root/objective identities and marker storage remain unchanged, and both inventories/wallets are identical. Stock `SetTaskState` is never invoked for this progress step. Later any admitted member may supply the last missing condition. The host republishes its canonical journal; no synthetic task or progress marker is added. Neither failure nor an earlier step can authorize a reward, personal debit, or NPC handoff. No new script is run; unknown Lua, multiple objectives, larger or ambiguous conjunctions, timers, unreviewed side effects, and non-proven repeatable task constructors remain unsupported.

A repeatable job already created by the original host game can be progressed and turned in by an admitted guest even when the same original ID exists in completed or failed history. The actual receive key, original local task ID, native registry pointer and single active root must all agree before and after the operation; every prior terminal instance and its history rows remain unchanged. Two concurrently active instances, ambiguous same-tick receive keys, and an attempt to reward an earlier finished instance are denied. The static InfoPortion grant still uses the stock default bCheckExisting=true and cannot create a repeated instance by bypassing that guard. No new repeatable Lua generator or synthetic flag reset is introduced.

A pure original narrative InfoPortion (including a reviewed direct stock give_info_portion on the terminal member phrase) can now be committed even when it does not create, finish or advance any task. Its unique local XML source and loaded native data must agree on every passive dialogue unlock, and the original source/data must have no task grant, disabled info, arbitrary script, encyclopedia or reward effect. The exact canonical known-info set gains one flag, every currently active task has a known dormant completion/failure conjunction and unchanged native root, and the initialized (or exactly absent) stock task/marker registries and member/host custody stay unchanged. No task is synthesized merely to show a collective result; later original dialogue availability is derived from the actual host's received flag. Ambiguous/uninitialized catalogue sources and tasks with unknown active Lua predicates still fail closed.

A single exact original terminal XML `disable_info` (or reviewed one-call first-speaker LuaJIT `disable_info_portion`) can now remove an already-received pure narrative flag. It must not be a task-bearing or scripted InfoPortion or a currently active task condition. The actual original passive dialogue unlock source must match the loaded data. The owner transaction checks the complete canonical info ID set and the ordered INFO_DATA records including every retained receive time, exact unchanged native task/marker registries and independent inventories, plus an unbound stock eInventoryInfoRemoved callback.

The removal uses the actual stock public CActor::OnDisableInfo in verified direct-local SP only. On the pinned engine TransferInfo(false) sends GE_INFO_TRANSFER and invokes that same method immediately; the direct-local server only broadcasts the event back to the same stock accepted client, which invokes it again. The owner checks that there is exactly one accepted local stock recipient and both the real stock receive queue (under its lock) and Level event queue are empty. It does not enqueue a redundant inverse echo which could erase a later original re-grant. Pending stock events cause no-effect denial. No queued packet is drained or changed. Other modes, multiple removals, callback-bound or ambiguous effects remain unsupported. The user's manual Windows test must verify genuine topic removal and later re-grant; source fixtures are not a retail result.

One original phrase containing one to four distinct ordered XML `give_info` entries followed by one distinct `disable_info` can also carry a pure narrative transition. All exact indexed or CoP symbolic sources and their loaded data must be passive original InfoPortions; each added flag must be absent and the removed flag present, and none may affect an active task. The stock helper always runs its give list before its disable list. In the same verified direct-local owner frame, call the public stock `OnReceiveInfo` for every original give in order followed by one `OnDisableInfo`, without redundant local server echoes. Verify every actual appended INFO_DATA row against game time and all retained ordered rows before proceeding, then the exact removal; all native task/marker identities, held predicates, other timestamps and both inventories stay unchanged. A partial write requires the existing shared-checkpoint recovery and cannot be acknowledged or replayed. Unknown scripts, multiple removals, overlapping source IDs and quest-bearing mixed lists remain unavailable; the user must manually validate the Windows native path.

The original CoP loader explicitly accepts a symbolic info ID without any indexed InfoPortion XML: it returns from the absent lookup and the native shared loader marks the empty real data loaded. The original XML phrase or exact reviewed native binding may therefore also commit a symbolic story flag or advance/complete/fail an already-active native stock quest whose exact predicate mentions that flag. A stock task's original completion/failure XML reads its ID through HasInfo, so those predicate references may be truly symbolic too, including an otherwise valid indexed original grant. Require a live nonempty installed catalogue, exact full selected-ID scan and matching original GetById result, CoP mode, same catalogue identity/count after native Load, and real loaded empty shared data (no tasks, articles, unlocks, disable lists, callbacks or scripts). Duplicate/unknown/uninitialized sources and nonempty cached data fail closed. No synthetic XML, unknown callback invocation, new task grant from a symbolic flag or peer-selected info ID. Native completion, marker, personal reward and rollback fences remain unchanged. Actual symbolic CoP game progression still requires the user's manual Windows test.

An actual original single-root task may declare an ordered list of up to four `infoportion_set_complete` and/or up to four `infoportion_set_fail` values. Both complete original XML lists must match the loaded native task, including order, with no unknown Lua effects. For a terminal choice each selected output is a distinct absent pure indexed or exact CoP symbolic InfoPortion and may not alter any terminal predicate of this or another active task. The pinned original `SetTaskState` removes its map marker, records finish time, and calls stock `SendInfo` for exactly the selected output list. The adapter does not grant those outputs itself. In the exact direct-local owner frame, verify the full ordered native INFO_DATA append of the original dialogue flag(s), then the separate complete append of the stock task output list within its actual game-time interval, with monotone new receive times and every retained timestamp preserved. The real canonical completion/failure, existing native marker and custody proofs still apply. The entire ordered flag receipt must be sealed before any already-supported original money reward, and duplicate/partial/extra/reordered receipts fail closed. Lists larger than four, arbitrary Lua and cascaded quest transitions are not yet supported; Windows owner-frame playthrough is still needed.

A reviewed original terminal member phrase containing the existing exact single medkit/bandage NPC handoff (with its optional existing finite currency credit) can also complete such a task with its pure original terminal output list. Before irreversible promotion, preflight the complete current canonical flag registry, output sources and available capacity. The original active task remains unchanged until the actual same-CSE item has reached the proven ordinary NPC inventory/ALife parent, not merely appeared in the world or disappeared from the private bag. If the stock ownership event queue has not yet become idle, only the actual delivered receipt may wait in its original bounded deadline; no second take, quest transition, or currency credit occurs. Recheck the exact original graph, current role, target, delivered-only custody and canonical flag sources; then commit the one genuine stock terminal transition and full ordered output list. Match the complete fresh delivered-only custody (rather than the old pre-debit bag) when sealing all native flags, then allow the original reward once. The existing final native NPC inventory and wallet readback remains mandatory before publishing the shared journal/receipt. Partial delivery, output, or reward requires the prior immutable shared checkpoint; no generic Lua, new item recipe, synthetic handoff or failure/progress debit is permitted. Item grants remain outside this reviewed shape.

One original phrase containing two to four distinct ordered XML `give_info` values can also commit as one pure narrative transition. The complete XML and actual loaded stock give list must match exactly; every selected flag must be absent and independently proven pure indexed or exact CoP symbolic, and none may alter an active native root's terminal predicates. In exact direct-local stock SP the real public `OnReceiveInfo` override applies each original flag in list order, preserving every actual existing INFO_DATA row/timestamp and checking the new appended record against stock game time before proceeding. No queued duplicate local echoes, no extra task/marker/currency effect. A partial application fails into the prior shared-checkpoint recovery; only the full ordered group can earn a single receipt. Already-held gifts, multiple removals, quest-bearing mixed lists and arbitrary scripts remain unavailable; mixed pure narrative lists with one distinct held removal are supported as described above. No user-provided gameplay assets are included in this repository.

The bundled OpenXRay sleep UI owns its actual story transitions: confirmation gives `actor_is_sleeping`, interruption gives `tutorial_sleep` and removes `sleep_active`, and the final dream callback gives `tutorial_sleep` and removes both transient flags. A separate local read-only native witness verifies the exact current host actor-0 ALife known-info registry and installed vector, independent of the shared sleep/save fence. A persistent tutorial flag is never itself a gameplay lock; a live or orphaned transient flag refuses typed guest story/task actions. The typed gate cannot manufacture any of these three flags, including inside mixed/multiple story actions or a native selected terminal output. Original host sleep callbacks remain responsible for their own effects. After synchronous wake/cancel, the coordinator can separately observe that the original direct-local stock receive/event queues are empty before releasing a new sleep or save fence; the observer never drains a packet or rewrites a flag. This is a canonical story interlock, not evidence that the full shared-sleep implementation works at runtime.

An original static phrase may also grant a genuine new stock task as the **last** flag of an ordered XML give list, after one to three independently pure absent narrative InfoPortions. The pure prefix must not trigger any existing or new task predicate or pre-consume an original terminal output. Under the exact direct-local owner, apply each pure receive in original order and read back its native INFO_DATA record/timestamp while the complete prior task registry, native root identities, dormant predicate subsets and all map markers remain unchanged. After the whole pure prefix, independently re-derive the exact installed final indexed task-bearing InfoPortion, native task metadata and optional map factory against the still-absent root and unchanged original definition. Only then let the actual stock `TransferInfo` → `OnReceiveInfo` → `AddGameTask` → stock constructor grant that task (with its original marker if present). The new native journal row, whole ordered flag registry and complete unchanged custody must seal one receipt. A failure after the pure prefix requires prior immutable shared-checkpoint recovery; no task-bearing flag before the end, second grant, arbitrary script, fee, reward, item mutation or counterfeit task is accepted. This extends actual installed original grant patterns, not a proven retail campaign walkthrough.

The same exact ordered XML list may also provide two to four missing conditions of **one** already-active single-root native stock completion or failure conjunction. Each individual original flag must be independently pure indexed or exact CoP symbolic and identify the same actual native task, original metadata, marker, dormant held subsets and unrelated roots; all members must belong to one conjunction only. If some conditions remain missing, preserve the native active root, all marker rows and its journal progress. If the list supplies the entire remaining conjunction, first verify every ordered native INFO_DATA append while the actual task/marker registry is still unchanged. Only then call native UpdateState and its exact original SetTaskState once for that root; the existing optional pure native terminal output list must itself be actually appended by the stock manager and verified. Only the complete journal/flag/custody receipt can acknowledge the choice. Never advance two roots, mix success/failure predicates, turn the AND completion into a new grant, or attach an arbitrary scripted effect, fee, or unreviewed item transfer to this group. Partial application requires prior shared-checkpoint recovery. No complete retail playthrough is established.

A complete original multi-give AND turn-in can additionally carry one exact direct native money credit on the same terminal member phrase. Pinned two-speaker stock helper executes the original XML give list before the original action; the loaded action must independently match the full reviewed local LuaJIT prototype for `a:give_money(N)` or `b:transfer_money(N,a)` with a finite supported literal and no other effect. Recheck that exact prototype before the native mutation and again before paying. No script is invoked. The existing actual member wallet/NPC source provider is preflighted; only after the entire original list, the real canonical task terminal result, and any original stock terminal info output have been verified and sealed can the one owner receipt authorize the native currency credit. The exact final wallet and counterparty readback is mandatory, and a partial or stale mutation preserves prior checkpoint recovery. No fees, unknown callback, progress/failure payout, or narrative-only reward on this group. Actual original installed callback coverage and Windows playtesting remain unverified.

The same terminal member phrase may now carry the exact existing one-medkit/bandage NPC transfer (and at most its existing one finite currency credit) with two to four original missing flags of **one** genuine same-root native AND completion. Require every original ordered condition independently to identify that same active stock task, and verify all pure dialogue/output sources and exact native capacity before the first irreversible physical promotion. Do not mutate the shared task until the real exact item reaches the ordinary NPC inventory/ALife parent. The still-retained actual delivery may wait for an idle stock event queue within its existing deadline, without a second take. Re-read the complete original phrase graph, fully reviewed direct transfer prototype and entire ordered condition definition after delivery; execute the original flags with exact native INFO_DATA readback, then one native task terminal result and its optional stock output list. The full actual delivered-only custody and native flag receipt must seal before the one reviewed money credit, and final actual NPC readback remains required before shared publication. No group handoff for a failure/progress/narrative-only path, item grant, arbitrary script, fee or ambiguous multi-item transfer. Scope is limited to these reviewed original native constructs, not a full campaign playthrough.

The native living condition clock no longer invalidates an otherwise identical managed dialogue solely because the player took time to read it. Across owner frames, both fully audited bags must retain the exact personal asset/physical item identities, stock inventory modification frame, equipment, money, NPC balance, original graph, task/flag witnesses and condition-provider presence. Only actual independently observed living health, wounds, metabolism and psychic-health values may evolve. An item handoff recipe additionally retains the real native unit birth and child ticket; a freshly reviewed choice supplies its own actual current debit plan. The real asynchronous NPC receipt similarly permits this condition evolution while requiring unchanged assets (apart from the exact delivered item) and both wallets. Once the owner claims that receipt, the entire current native condition is sealed into the same-frame custody witness. The same-frame action, reward and canonical commit gates still compare complete snapshots bit-exactly; no condition default, unknown provider, new wallet or replay is accepted.

Once the actual native NPC delivery and canonical quest/reward transaction have sealed (or entered irreversible recovery), an allocation/transport exception during terminal reply handling may no longer cancel that still-retained final result. Preserve only the immutable valid committed/recovery receipt under the same live body and socket lease, exact original acknowledged ordinal/token/role and matching retained transport reservation. If the reservation was already consumed or the role or scene retired, the provider has nothing to retry. Unfinished native transactions still follow existing failure/recovery handling. No stock action, reward, item movement or native contact re-selection is retried.

Portable regression source covers grant/progress/finish/fail and pure narrative flag choices/removals, wrong terminal outcome, exact prior and final compound completion/failure, actual held-subset readback, stale and colliding sibling flags, refusal of failure payment, and one-shot receipts. The native metadata fixture loads real `CGameTask` XML with an optional failure conjunction and checks parity/ambiguity. The read-only source regression checks the authority and terminal-state fences. Native and portable C++ fixtures require the user's manual Windows build; this change does not establish a full retail campaign playthrough.

**CoP conversational hubs.** The installed Zaton and Jupiter dialogue data use a pair of empty original phrases to return to a menu of questions (for example Nimble and the Jupiter scientists). The managed guest can enter a static, purely conversational topic of this shape and revisit its original choices until selecting a real exit. The host checks both native CPhrase objects really are dummy, the entire installed graph and each visible translation. It advances the two automatic edges without emitting fake text or spending a guest choice. Every subsequent real choice has a fresh token and is rechecked against the actual visit. Original topic-level info requirements still apply. Hidden effects, scripted choices, ambiguous automatic branches, loops outside the reviewed hub, and closed loops are refused. Conversation-only topics fill unused slots in the eight-choice managed catalogue; they do not evict quest options. This is native source integration, not evidence that a Windows retail playthrough passed. No retail data are bundled.

**Terminal stock conversation close.** In the supplied CoP dialogue data numerous story branches both give an original info flag and stop the conversation. A managed guest may now select an otherwise supported original terminal phrase carrying precisely one positive XML info flag and the original two-speaker close. This includes a verified NPC reply carrying that close. The adapter verifies the full three-parameter local LuaJIT body (exactly both original stock talk stops, in speaker order); it never calls the Lua callback. After applying and verifying the real canonical flag, re-identify the same leased guest and native story NPC, check that neither has another partner and that the host's stock talk window is not shown, then stop those two actual owners in the original order. Recheck both before the existing quest receipt. A failure after the flag fences recovery, not a second payment or flag. The local host actor is never one of the two targets. Mixed callbacks, extra script effects, multiple flag/close combinations and modified close bodies are not enabled. The installed native path still needs a paired Windows test.

### Managed party dialogue visits (host and up to three guests)

The OV7 transport already addresses each managed role separately. The native
stock dialogue provider now retains a bounded owner-thread session per exact
observer-control lease, using the bootstrap participant capacity, rather than a
single shared active graph. Guests may open separate original dialogues at
different canonical NPCs; a second guest may not reserve the identical current
NPC while that visit is active. Selection, cancellation, timeout, and native
body retirement affect only the exact lease. The visit slot's token counter
survives slot recycling; a new body's scope cannot borrow the previous visit.

There remains exactly one canonical story mutation gate. The source graph,
shared journal, flags, and personal bag are re-read before each offered choice;
a successful native story write revokes all pre-write visits, so another guest
must reopen against the updated world instead of delivering a second reward.
For an asynchronous original NPC handoff, the native writer reserves the single
stock dialogue mutation window until the exact retained receipt is disposed.
An unrelated guest cannot consume a second choice, and ordinary host stock
dialogue writes cannot overlap the original custody transaction.

This is source-level isolation, not a four-player gameplay acceptance result.
The portable test fixture exercises three exact local leases and the retained
writer fence; it still needs a manually built Windows campaign playtest.

### Three independent protected native story roles

A managed story Book now holds up to the exact three-guest Shared Campaign
capacity. Only bodies with distinct native actor/client IDs, participant
owner identities, object/inventory addresses, birth/role and lifetime marks
may coexist, and only while they belong to the same original host scene,
world generation and campaign. An ordinary or frontend story role remains
exclusive. A live role's native provisioning/body/motion/action witnesses
are retained by its own immutable local Book ticket, not a process-wide
last guest. The motion and full-action admission checks remain separate.

Every protected guest object and inventory owner remains excluded from stock
story scripts until its actual native actor lifetime and registration have
ended, even if its socket lease expires. Releasing a single ticket leaves
the other exact participants fenced. Explicit participant script context
is still a single global deny-only exclusion and cannot give a guest the
canonical actor-zero authority. This change lifts the story-role singleton;
it does not relax native body activation, solver, personal inventory or
checkpoint gates and is not evidence that four-player gameplay has passed.

### Original CoP location-dependent dialogue predicates

A fresh audit of the privately supplied original CoP dialogue configurations
found 200 references to the six ordinary positive/negative Zaton, Jupiter and
Pripyat conditions. The guest dialogue provider now recognizes these exact
original two-argument prototypes, reads the current canonical native host
level, and records the actual result in the visit condition witness. No peer
can supply a replacement level string.

The pinned CLevel script export roots the real level.name table, C closure
and its original upvalues in the exact local Lua VM during its original
registration. A later source review proves the actual dialogs namespace,
its raw level binding or exact stock global-table fallback, and unchanged
native closure/upvalues before comparing the complete local prototype to
one of six closed templates. It never runs the installed callback or
resolves a script metamethod. Replaced names, wrong namespaces, altered
bodies/upvalues and unknown scope fail closed. These predicates can admit
original map-dependent quest topics or options into the existing checked
campaign graph; this does not assert that every one of the source references
or downstream script effects is supported or has been played through.

### Complete original dialogue effects before closing

Original CoP dialogue configs also contain 19 terminal phrases with the
exact stock two-speaker close and multiple gives or a give followed by a
removal. The native single-give close now composes with the independently
proved bounded story-sequence, pure replacement, same-root conjunction
and pure-prefix-plus-one-final-grant shapes. The native graph requires each
original XML entry in order, and the transaction observes the complete
canonical info list and required removal before either actual native speaker
is stopped. The same canonical task/flag transition and one-shot gate must
still finish. Unproved source groups, altered order, missing or additional
flags, unknown callbacks, reward/payment or other scripted effects merged
into this close are refused. No independent guest Lua action or extra
quest reward is executed.

This admits the exact supported structure; the supplied XML count does not
establish reachability of all 19 branches. Subsequent original script-driven
teleports and travel remain separate unverified mechanics and require a real
multiplayer campaign playtest.

### Original passive terminal conversation close

A further fresh scan found 65 terminal original CoP phrases carrying the
exact two-speaker close but no give/remove info (18 Zaton, 42 Jupiter, four
Pripyat, one common). These now have their own bounded, reviewed visit effect,
without fabricating a narrative flag, quest record or reward. A managed guest
may select the member's original terminal line or receive the exact terminal
NPC reply, and the same original graph and Lua shape are revalidated before
the actual idle guest and NPC talk owners are stopped, one after another.
The close consumes the original visit token only once. Canonical flags,
journal/markers, both inventories and the current participant/NPC identity
must remain unchanged; the original host talk owner is never targeted.

The raw XML/graph admission also now accepts the exact terminal native
close after a checked give/remove list, including an original NPC speaking
a compound give. Unknown actions and nonterminal/overlapping removals remain
refused. These are source-level behavior changes, not proof all counted
original dialogue sites are reachable or that later story scripts run correctly.

The same six verified location-only conditions may now appear on an original
NPC-side phrase as well as a member-side phrase. A parity audit of unambiguous
original dialogue graphs found 155 such references on NPC phrases and 31 on
member phrases. The world predicates ignore both player/NPC arguments; any
other NPC-side callback remains unavailable, and a rebound world predicate
cannot fall back to a member-inventory or currency method.

### Original CoP surge-dependent dialogue conditions

A fresh audit of the supplied original dialogue XML found 61 references
(28 running, 33 not-running; 27 Zaton, 28 Jupiter, six Pripyat) to two
world-only stock surge conditions. The managed guest dialogue inspector now
reviews both against the actual installed original surge-manager script/config
pins and the complete loaded callback and getter prototypes. It does not run
the original getter, which would lazily construct a missing manager.
Instead it verifies the exact module environment, original single capture
and existing CSurgeManager Lua class instance, then reads the actual raw
started/finished Boolean fields. A missing, shadowed, modified, uninitialized
or conflicting manager is unavailable; weather visuals, a guessed phase or
the guest's personal state never substitute. Conditions may occur on a
member or NPC phrase. A changed canonical phase makes a previous choice
stale. This is native source compatibility, not a claim that all 61 original
dialogue sites or a full emission/playthrough have been verified in game.

### Original shared A-Life quest dialogue conditions

Review of the private CoP scripts/configs found 24 active XML references to
12 stock dialogue predicates that consult only the world's original A-Life
info registry (toolkit and military quest guidance, squad recruitment,
scientist guard/scan choices, medic testimony and Soroka). In particular the
original Jupiter scientist's products dialogue has a real topic gate: exactly
one of the preceding scan-task success/failure flags must be present. Its
ordinary terminal member answer gives the existing original start flag; the
stock Jupiter logic owns the actual later task script. The gate is now
available to the native dialogue inspector, rather than always rejected.

The new adapter checks the whole effective mounted original _g helper and
relevant dialogue script pins, compiles only their bounded leaf slices into
an isolated no-library VM, and compares exact normalized, loaded LuaJIT
prototypes. It never invokes the live helper or original callback. The
original _g helper's sole captured variable must identify the current
native CALifeSimulator. The original C++ has_info binding is captured
at registration and rooted with its class table, native userdata metatable,
raw index/tag and closure upvalues. Unknown bindings, overridden methods,
wrong simulator, nil captures and changed modules deny the condition rather
than masquerading as absent campaign flags.

The unchanged actor-zero registry is the sole source of all referenced
flags. Every flag is included in the visit's shared-state witness, even if a
Boolean branch would have short-circuited. The exact world-only callbacks
are permitted on either speaker; inventory and arbitrary NPC callbacks
remain excluded. The Jupiter gate regression distinguishes both outcomes,
neither/both, and a change of prerequisite flags even if the Boolean result
stays true. Counted XML sites may still have other unsupported callbacks,
effects or task scripts. Native Windows compilation and the actual quest
progression have not yet been tested; no retail script or config is shipped
by this adapter.

### Original Jupiter scientist scan/replacement-squad branch

The previous shared A-Life predicate work left two original conditions in
the scientist anomaly-scan dialogue unsupported. That dialogue contains 18
original phrases and four original callback names. The remaining positive
condition checks the original scientist-squad death flag and four possible
replacement employment flags; the original negative condition is an
explicit invocation of that same positive function followed by negation.
Both are now admitted as exact world-only conditions. The negative wrapper
must resolve its independently pinned positive peer through the actual same
native script namespace, with the exact loaded leaf prototype and already
verified A-Life helper. Neither live script is invoked. Arbitrary delegated
callbacks and replacement global aliases remain unavailable.

The same review adds the original six-flag helicopter-search condition.
Across all 15 reviewed predicates, the supplied dialogue XML now has 31
active references (seven more than the previous pass). Every prerequisite,
including masked replacement or helicopter flags, goes into the immutable
visit witness. The original scan topic's ordinary choices can now derive the
existing scanner-request, unavailable-squad and accepted-measurement
effects through the same authority and quest receipt path. The original
Jupiter control logic already starts its scanner task on the actual
scanner-request info portion and starts its add-on task on the original
add-on portion; this change does not invent a task or execute arbitrary
guest Lua. The C++ fixture represents the original topic's IDs, alternation,
gates and terminal flag IDs, but uses synthetic text/metadata and remains
uncompiled under the current no-build policy. Full scanner-task assignment
and original script-driven consequences require actual Windows campaign
validation.

### Original actor wallet dialogue conditions

The supplied original Jupiter and Zaton modules and dialogue XML identify
24 closed pure wallet predicates (35 active XML precondition references).
They cover 200–15000 rouble boundaries, including four exact delegates
which negate another matching original predicate, and the stock Snag
constant-price expression. The mounted complete source pins, exact loaded
leaf prototypes and actual namespace identity are independently required.
The reviewer follows the raw `db.actor` alias to the existing native actor
script object and verifies the registered stock game-object money binding
without invoking a live script or its money method. A verified finite
balance for the requesting member's exact private bag then evaluates the
original comparison independently of which speaker owns the phrase.
An unknown or stale balance never authorizes either branch; a cash change
invalidates an old offer even if the predicate remains true.

This is read-only condition support, not a generic fee/reward action, nor
a claim that every referenced purchase/mission is now executable.
Variable-price, story-dependent fee logic and unsupported stock effects
remain refused. The supplied original script/config files stay private;
no retail source is distributed. Static source verification only; the
native C++ regression fixture and actual Windows campaign remain unrun
under the no-build policy.
