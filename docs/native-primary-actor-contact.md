# Exact primary actor0 contact-only fixture

This matched full-engine development fixture extends the actual protected
managed host `CActor`'s existing ordinary physical body. It does **not**
install a gameplay role, grant OV4, open a native connection, mark an actor
Ready, or enable arbitrary NPC/door/dynamic-shell contact. The option
`--native-guest-host-contact-fixture` requires the existing matched actual
host body fixture and leaves ordinary/default builds unchanged. There is
no automatic runtime arm in this stage.

Only an explicit local native owner may arm the single actual managed body
against the exact ordinary canonical actor0 `CActor`/`CPHActorCharacter`.
The ordinary current NETID row, actual owner and ODE body/creation step,
physical index/activity state, and both observed local CForm/model pointers
must remain exact. The production arm also requires actual stock actor0
readiness and installed real native resources; the private renderer-less
cold native test friend is not reachable through production exports. Losing
an exact already armed native row/resource permanently revokes the pairing
until explicit local retirement, even if an address reappears. The existing
protected native body inverse clears it before ODE unlink/world destruction.

The stock dynamic broadphase guard still refuses all other pairs involving
the protected body. Only the exact two native actors' outer geometry in the
actual ordinary same-thread `CPHWorld::Step` collision loop may enter a new
contact-only path. It validates primary wheel/shell/hat geometry ownership,
actual native bodies and non-passable/non-injurious material/contact data.
Cap/path rays, restrictors/special joints, dynamic shells, other actors and
NPCs are excluded. The exact matched contact retains stock `InitContact`
physical foot/friction/ground handling and actual ODE contact joints/island
merge, while bypassing generic object/near callbacks and **both** stock
static and dynamic collision-damage capture only in that scoped pair.
Ordinary stock pairs, static geometry and unrelated damage handling retain
their original code. A receipt increments only after an actual ODE joint is
attached, from the actual local world solver, not a simulated counter.

The new native cold fixture creates two actual stock actor controllers and
physical bodies, one protected and one ordinary exact actor0 row, on real
synthetic pinned CFORM/material data. It first demonstrates the no-arm
baseline can pass through, then resets the test bodies to the same approved
start, arms only the private native test core and verifies physical contacts
and non-crossing with bounded soft penetration, zero generic dynamic
callback/damage capture, stale row revocation and exact inverse. This test
does not substitute for retail Windows CoP gameplay or subsequent reviewed
native dynamic damage/NPC roles.
