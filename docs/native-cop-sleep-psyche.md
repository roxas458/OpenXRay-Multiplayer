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
medical timers, worn-outfit/active artefact, and unsupported condition
restrictions remain. Separate guest camera/postprocess effects are not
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
