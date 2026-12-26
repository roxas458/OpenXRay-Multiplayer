# Original native physical world presentation (OV13)

The persistent managed guest no longer has to obtain all visible objects by
creating another single-player A-Life simulator. OV13 is an independent,
explicit observer subscription on the exact native guest role. It represents
render-only observations of supported stock host `CPhysicObject` and
`CInventoryBox` instances, not copied gameplay objects or inventory children.

The host checks actual local ready root objects, matching server CSE classes,
owner, section, story registry and A-Life graph/online membership. An internal
birth token covers the actual local object and CSE identity and native spawn
time; no native pointer or raw server ID is sent. Model paths are never sent:
only the fingerprint for the corresponding installed local model is transmitted.
The host reads the already-calculated genuine stock bone palette and confirms
the renderer matrices against the original rig. It does not update host bones,
modify the physics shell or invoke scripts to manufacture a visual.

The bounded source ranks actual eligible nearby props for each exact active
guest body; a recipient can show up to twelve verified nearby props, independently
of the NPC and ground-supply budget. The guest uses a detached local render
model with the matching rig signature and actual pose, using the same verified
local skeletal override as settled corpse presentation. It owns the visual in
its exact prepared spatial inventory. No native game/physics object, collider,
container ownership or interaction command is created in the guest.

An original animated door or physical container can therefore have the actual
host-observed model-space bone transforms rather than a guessed open/closed
state. Unsupported/non-skeletal visuals, models outside the installed prop
catalog, invalid geometry, missing or expired observations are withheld. This
is not proof of all original doors/containers, vehicles, script interactions,
or real in-game correctness. Native host collision and all commands continue to
be independently governed by the real host world, not by these renderer rows.

Manual acceptance: in a disposable shared CoP campaign, compare the actual
host and guest visual of an ordinary native skeletal physical prop/door and
ordinary box, including opening or movement performed by the host. A rejoin
or disappearance must not leave the old independently rendered model. Keep
logs when the model is absent; the pinned rig, asset category, native ownership
and freshness guards may withhold it. No build or retail scene test was run
by the source-only regression suite.
