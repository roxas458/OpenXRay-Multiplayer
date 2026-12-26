# Actual native combat presentation (OV9)

OV9 is optional and observation-only. It is not a request to fire, reload,
zoom, equip, hit or damage anything. The ordinary ON v2/v3 serializers still
carry precisely their original layout and reject the new local aim kind.

* Current exact native recipient Offer/grant/world/actor-birth/member/OV1
  sequence is checked at subscription, publication and receipt. Subject
  domains remain disjoint (story host, canonical NPC, managed companion).
  Bounded snapshots never contain the recipient's own companion grant or
  attach to an ordinary NPC with the same numeric identifier.
* A new explicit optional timed subscription carries each row's known actual
  host source age. Legacy OV9 subscribers retain their exact prior wire
  shape and old hosts ignore the extra subscription. The native recipient
  expires each timed row using original source age plus local time since
  receipt; an unchanged reliable heartbeat cannot restart the full 500 ms
  window from zero. This is not a measurement of unknown one-way transit.
  An empty expired timed view suppresses fallback to the old visual cache.
  Actual nearby native NPC death clips also use that timed projection, while
  the independent settled native corpse snapshot takes priority.
* The real stock host/NPC `CWeapon` must be the current visible active
  inventory item. The extended observation includes actual addon flags,
  zoom, current state, actual model identity validated against the installed
  section visual, and the active stock blend fingerprint when available.
  The pinned CoP `ActorAnimation.cpp` uses `*_aim_0` for its zoom cycle;
  `*_aim_1/2/3` are ordinary movement/idle, not proof of aimed animation.
  A genuine state with no matched clip displays the actual prop only, not a
  synthesized animation, shot, muzzle effect or sound. The guest resolves
  the expected held-model fingerprint against its installed local catalog.
* An additional opted-in OV9 stock discharge observation comes from the
  existing primary-thread hook after the actual native `AddBullet` insertion.
  The initial closed source is a real living stock host/NPC with the exact
  active `wpn_pm`, registered local CSE parent/child custody, actual native clip
  when available, and matching current held-model census. One cartridge's
  consecutive native pellet births are deduplicated against original ammo
  before stock decrement. Only numeric presentation receipt, canonical
  subject, serial and known age are sent; no trigger, aim direction, bullet
  creation, trajectory, ammo, hit or damage is replayed. Each subscriber has
  a bounded fresh cursor (no earlier shots at join), two events per scene
  flush, 350 ms known-source expiry and exact current clip matching. No
  receipt can synthesize a missing animation or authorize managed firing.
* The optional latest-discharge subscription uses the existing disposable
  ordered channel 2 rather than reliable channel zero. It is still a real
  post-AddBullet host observation, not an instruction to shoot. The new
  receipt names the precise already sent timed snapshot sequence and its
  exact owner/actor sequence. A packet that arrives before its anchor waits
  only inside its original bounded known-age window; it is never displayed
  on a newer snapshot, withdrawn holder, expired clip or a different
  offer/grant. Loss, pressure and unreliable sequence wrap drop an optional
  visual edge rather than fill the control queue or retransmit an old shot.
  Older recipients keep their exact op7 reliable wire format. Unknown
  network transit time is not claimed to be measured or compensated. Existing
  timed ownership retains an explicit empty marker even when its own OV1
  source is withdrawn while the same observer grant remains live; a legacy
  cache cannot reintroduce a stale fire/death clip on that owner.
* The remote renderer now keys observed action handover on the actual held
  section, model fingerprint, attachment state and installed animation slot,
  not just the slot number or clip. If that source changes or withdraws,
  close only its prior detached model action parts. Verify the installed
  native rig's authored partition coverage and non-overlapping bones;
  stock gait can update its authored parts disjoint from the exact ongoing
  action. A full-body walking fallback can no longer erase a current torso
  reload/fire blend, and a direction change does not replay the one-shot
  action. Missing or unsupported local prop/clip/part hides that action;
  ordinary legacy locomotion remains available without admitting it.
  Settled native corpse precedence and exact timed shot receipt stay intact.
* The optional OV9 op10/11 projection now carries one actual finite
  reload phase with its exact canonical ordinary NPC held/action row.
  The pinned native stalker manager must read back the same current
  weapon, actual ordinary torso pair/blend and loaded reload-substate
  table entry, excluding outgoing/ambiguous, scripted or global blends.
  The detached rig independently verifies the same clip, authored part,
  duration, stopping mode and unique callback-free local action. It may
  advance that already active visual toward the actual captured phase
  using source age and local residence; no rewind, restart, gameplay
  callback, weapon state or ammo mutation. This is intentionally not an
  inferred reload from independent OV10 cycles, nor a shot event.
  Old op1–9 and ON bytes remain unchanged; op11 is sent only after the
  same exact owner opts in, with a 2-byte phase presence mask and six
  extra bytes per actual phase (1193-byte worst-case packet). Timed
  shot anchors and explicit empty death/lifetime withdrawal remain exact.
  Story-host and managed-companion phase correction is not claimed:
  their composite body/visual age and original action-instance source
  need separate validation. Windows paired visual testing is pending.
* The optional OV9 op12/13 weapon-mount projection observes the actual
  completed original `CWeapon::UpdateXForm` attachment of a living
  canonical stock stalker. Stock itself chooses the hand/auxiliary/back
  anchors and applies the loaded offset; the observation is recorded
  only after the actual native `UpdatePosition` matrix readback, with
  current owner/visual, actual reload classification and at most one
  native frame of source lifetime. Parent changes, item reload or native
  teardown withdraw it. No second stock attachment or mutating AI bone
  selection is called. The wire contains the exact current local bind-rig
  and loaded-offset fingerprints, two bounded native bone indices and
  actual strap mode; the recipient independently verifies its installed
  rig and matching local normal/strap offset before drawing the same
  owned item. It uses original stock grip math for this exact mode.
  A verified strapped item is drawn on the actual back anchors without
  claiming an in-hand action. On withdrawal, the same gear with a prior
  exact mount hides rather than reverting to a false in-hand mount.
  A never-observed exact mount keeps the older, explicitly approximate
  held-item display; an NPC not rendered/updated by native host may not
  produce an exact source. Older op1–11 and ON remain byte-compatible.
  Nearby source rows retain their complete optional mounts/phases within
  the new 1199-byte packet; the lowest-ranked whole row is omitted rather
  than truncating an actual mount. No gameplay, attachment, or inventory
  command is added. Ordinary actual eReload also changes the local
  two-handed support to the original stock right auxiliary; same-item
  anchor changes do not recreate its mesh.
* Managed observations additionally require the Registry's checked
  synchronous `visit_managed_solved` of the exact admitted native CActor,
  lease, actual OV1 identity, native solved body and step, plus actual stock
  active-slot/Inventory membership and CSE child-parent-owner registration
  for a visible weapon. The transport independently rechecks the live
  acknowledged managed role and same actual body/step. The single existing
  host PendingMesh can receive the actual observed prop/clip only for its
  same live lease and local model; no second model or actor is registered.
  An absent/unknown source clears that supplemental visual. Future additional
  native recipients get a companion overlay only on the exact current ON4
  body grant/model; no stale role/birth resurrection or self model.
* The present native preparation fixture permits only a single paired
  native guest, and the current protected managed actor is an empty
  bootstrap resource, not a combat-admitted actor. Its local visual source
  therefore cannot manufacture held gear or actual combat. Actual managed
  death requires separate terminal native condition/lifecycle evidence before
  the owner is retired; it cannot be inferred from a missing live HP/body
  receipt. Old clients retain their original stock NPC death/corpse path;
  timed native clients use the exact source-age-bounded nearby death clip.

`native_combat_codec` and `native_combat_enet` validate typed boundaries,
actual ENet fixture subscription and role ACK, no self row, old wire
compatibility, source withdrawal, and the existing display-slot lifetime.
The registered `native_combat_wan150`/`native_combat_wan200` local relay
fixtures additionally drop one actual disposable receipt, delay one beyond
its newer anchor and duplicate a fresh one. They require developer-run tests;
this source-stage change does not claim they have executed.
They do not load a retail game asset, shoot a weapon, simulate damage or
establish Windows/retail gameplay. The native source must be built together
with the actual Registry solved-visitor seam and tested in the matched kit.
