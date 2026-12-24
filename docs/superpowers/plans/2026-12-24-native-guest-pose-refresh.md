# Native guest prepared pose refresh implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: use superpowers:executing-plans for the bounded implementation. Steps use checkbox syntax.

**Goal:** Keep the real prepared native CPHActorCharacter synchronized with a separate verified host descriptor during the quarantine stage, without admitting local gameplay or simulating movement.

**Architecture:** A portable receipt transition validates the exact existing native birth, control grant, scope and bounded displacement. The actual native physics owner validates the prior exact body and local map, checks supported continuous static clearance using the real installed collider dimensions, then updates only its already-held body's pose from host evidence. The registered actor owner will separately prove the current Offer/member/lifetimes/OV2 and update root/torso/camera/health and the controller cache. There is no stock packet, local character simulation, teleport recovery or Ready flag.

**Tech Stack:** C++17, pinned OpenXRay 1.6 CPHActorCharacter/xrCDB, existing OV1/OV2 and local role fences.

## Global constraints
- Loopback opt-in matched development kit only, ordinary stock path unchanged.
- Refuse stale/replaced own actor, invalid receipt, >2m movement or >1m height change, blocked/unsupported path; no reconstructed path or prediction.
- Existing host CDB authority unchanged. Run/crouch/jump require an independently admitted host CActor solver and same typed movement authority, not this quarantine path.
- Revalidate actual native actor and world; native solver remains PreparedOnly and zero steps.
- No changes to the common checkout, default main or user test files.

## Review focus
- Same sequence with changed pose, owner birth/grant/Offer mismatch: refuse.
- Missing floor between otherwise valid endpoints and wall on a swept segment: refuse before any mutation.
- Same pose and look refresh: no native body recreation.
- Exact old native body/asset/owner required: refuse otherwise.
- On failed native postcondition attempt inverse placement; no scene update or stepping, owner retires resource.

## Tasks
- [x] Write `tests/prepared_guest_pose.cpp` for receipt and swept path, verify RED.
- [x] Implement `prepared_guest_pose.hpp` and `prepared_guest_sweep.hpp`, verify GREEN strict C++17.
- [x] Add actual CPHWorld refresh API and cache sync via `tools/patch_prepared_guest_body.py` and new native include, plus pinned checked source assertions. Level owns registered role and higher-level root update.
- [x] Verify pinned source overlay and native compiled TU under coordinated serial slot if available; Level adds end-to-end registered role fixture.
- [ ] Report exact commit and limits; no active role or retail gameplay claim.
