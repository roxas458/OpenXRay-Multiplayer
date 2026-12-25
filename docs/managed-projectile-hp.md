# Managed stock projectile HP (development)

The native host condition lane admits only a genuine local stock NPC firearm
impact with an exact previously admitted managed body. The stock bullet
adapter must prove its primary-thread actual collision and source/weapon
birth, use the actual private skeleton in the stock collision path, then
supply the real stock `ObjectHit` result to the native Registry. No peer can
submit a hit or a health amount over the network. The Registry independently
checks the exact acknowledged native motion scope, same solved step and pose,
private body pair, native stock NPC and actual registered weapon parent/CSE,
and visible bone/material at the collision. A bounded value-only receipt
retains no native source/target pointer and is consumed at most once.

The protected actor does not run generic stock `OnChangeVisual`, so its native
bone damage parameters cannot be assumed initialized. The condition lane
preflights the installed local `[actor]` damage data against the actual
managed skeleton and calls stock `CDamageManager::reload`. Every normal
bone's actual stock hit/wound scale is read back. The actor's exact stock
difficulty immunity/HitProbability is loaded and compared to the story
actor before projectile readiness; unknown/incompatible local configuration
is a refusal. Only the supported immediate firearm HP/power effect on the
currently unarmoured, belt-free, wound-free protected actor is used. It calls
native `CEntityCondition::ConditionHit` with the actual stock damage/armor
piercing and hit bone scale (stock SP actor clears aim_bullet), followed by
the factored stock health/power commit and clamp. Secondary wound creation,
killer attribution, sound/animation/UI, arbitrary stock scripts or normal
`CActor::Hit`/`Die` are deliberately not enabled here.

A receipt is paid on the next genuine owner solver advance, before the native
life observation and before any healing/pose publication. If the role no
longer has a current acknowledged grant it is discarded; it cannot represent
a new life edge for another role. A save/route attempt while a genuine impact
is pending but no newer step exists must wait. A real terminal HP observation
still takes priority and uses the existing confirmed common rollback path.
No old pending receipt can migrate to a successor body or scope.

This is one narrow game-native condition provider, not general combat or a
retail gameplay result. The source/oracle checks actual pinned stock methods
and owner/receipt/life ordering; queue unit test is registered for the
user-started build. No C++ compile or Windows CoP campaign test was launched
in this source-only stage.
