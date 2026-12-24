# Actual native combat presentation (OV9)

OV9 is optional and observation-only. It is not a request to fire, reload,
zoom, equip, hit or damage anything. The ordinary ON v2/v3 serializers still
carry precisely their original layout and reject the new local aim kind.

* Current exact native recipient Offer/grant/world/actor-birth/member/OV1
  sequence is checked at subscription, publication and receipt. Subject
  domains remain disjoint (story host, canonical NPC, managed companion).
  Bounded snapshots never contain the recipient's own companion grant or
  attach to an ordinary NPC with the same numeric identifier.
* The real stock host/NPC `CWeapon` must be the current visible active
  inventory item. The extended observation includes actual addon flags,
  zoom, current state, actual model identity validated against the installed
  section visual, and the active stock blend fingerprint when available.
  The pinned CoP `ActorAnimation.cpp` uses `*_aim_0` for its zoom cycle;
  `*_aim_1/2/3` are ordinary movement/idle, not proof of aimed animation.
  A genuine state with no matched clip displays the actual prop only, not a
  synthesized animation, shot, muzzle effect or sound. The guest resolves
  the expected held-model fingerprint against its installed local catalog.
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
  receipt. Existing stock NPC death/corpse visual observation is unchanged.

`native_combat_codec` and `native_combat_enet` validate typed boundaries,
actual ENet fixture subscription and role ACK, no self row, old wire
compatibility, source withdrawal, and the existing display-slot lifetime.
They do not load a retail game asset, shoot a weapon, simulate damage or
establish Windows/retail gameplay. The native source must be built together
with the actual Registry solved-visitor seam and tested in the matched kit.
