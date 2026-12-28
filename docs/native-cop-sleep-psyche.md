# Original shared sleep: independently depleted psychic health

The privately supplied CoP `ui_sleep_dialog.script` and
`configs/creatures/actor.ltx` were checked locally against exact file
fingerprints. The original sleep dialog rejects radiation and bleeding,
not depleted psyche. `dream_callback` performs one original game-time
skip and the original queued power change; it does not explicitly set
psyche. The pinned OpenXRay condition loader reads the unsuffixed active
`psy_health_v` rate, and the stock `CEntityCondition::UpdatePsyHealth`
adds that actual loaded rate over the same elapsed condition tick. The
unused `_sleep` config suffix is not substituted or guessed.

Each known durable V6-or-later guest's actual psychic-health word is now
part of the existing native sleep source, preflight and settled result.
All admitted guests share the one original game-time change but use their
own starting psyche, actual loaded condition coefficients and independently
verified private owner. The prediction preserves stock binary32 arithmetic
and clamp; the actual native `UpdatePsyHealth` operation and readback must
agree, then the whole personal bag/profile must match the exact expected
result. No unconditional full-heal, separate time jump, second callback,
profile mint or arbitrary psi writer is added.

Older unknown-psyche profiles may retain the existing full-psyche sleep
path without adding a new V6 word. The original radiation, bleeding,
medical timers, and unsupported condition restrictions remain. The only
active belt supported is the existing stock Medusa, with the original
supported worn outfit, actual personal clock and complete inventory proof. Separate guest camera/postprocess effects are not
claimed. The existing unanimous group consent, one original clock jump,
rollback fence, and original host sleep UI/cleanup remain unchanged.

Suggested manual Windows acceptance: a host and 1–3 guests with distinct
pre-sleep psychic-health values, exact durable profiles, no radiation or
bleeding. Each chooses the original shared sleep, verifies their own
recovery and unchanged inventory; confirm one stock time jump, no extra
profile knowledge, and matching save/reconnect. For refusal cases, a
radiation/bleeding or invalid/unknown depleted profile should not advance
the shared clock. The supplied retail files are not included here.
Compilation, native game and network runtime have not been performed.


### A guest sleeps with a Medusa

Only the original host sleep callback advances world time. The native
guest sleep transaction verifies the exact artifact slot, role and saved
clock before using that same elapsed tick. Stock checks the *previous*
accumulated age against 0.1 s. If already due, it emits a delta for the
previous age and clears it. Otherwise it adds this entire time skip to
the accumulator. This is not immediate hours of radiation healing. The
next stock condition update consumes the previous queued delta once, even
if the Medusa was subsequently removed.

A sleep can consequently leave one long interval or one corresponding
negative delta. Only those bounded 1–24-hour states use the V14 personal
profile. Normal V13 profiles and earlier saves keep their original bytes.
V14 and V13 clock domains do not overlap; older versions reject a V14
profile rather than interpreting it as an ordinary clock. All peers should
use the same revision. The whole personal bag (including the unchanged
belt item) and the actual new clock must agree before sleep completes.

Windows check still needed: host plus three guests, one with an active
Medusa, one with it removed after an ordinary pulse, one without an artifact.
Sleep for one hour and again for a full day, save/rejoin immediately after
the skip and on each of the next two ticks. Compare the individual
radiation values, HP, satiety and total elapsed game time to stock; check
that a reload neither duplicates the dose nor clips the previous age.
