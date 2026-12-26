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
state. The renderer interpolates between two verified palettes over a bounded
75–300 ms interval based on distinct actual palette arrivals; new identity,
rig/visibility changes, idle gaps or large corrections snap. Unchanged heartbeats
do not restart a blend. A stable installed local rig refreshes its already-owned
bone callback palette without rebuilding the rig fingerprint or resetting every
callback on every interpolated render frame. Larger original skeletal props
use their own verified local model sphere (bounded to 50 m), while ordinary
ground items retain their independent 5 m ceiling. Unsupported/non-skeletal visuals, models outside the installed prop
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

## Actual revealed stock artefacts

The same existing physical visual row can now represent an ordinary actual
host world artefact, not a second local loot or detector simulation. The
owner-local source subtype requires a pinned native CArtefact factory class
(including the original `SCRPTART` registration, not CTA multiplayer), a
matching `CSE_ALifeItemArtefact` and the real ready, local, spawned,
unparented CInventoryItemObject with no owning inventory. Its actual
canonical CSE/ALife and story identity and stock section are revalidated on
each sample. The native object's actual named model, CSE visual and installed
section `visual` resource must resolve to the same locally available OGF
fingerprint; the guest still checks the exact stock bone rig and pose.
`dynamics/` and `artefacts/` model roots are covered without sending an asset,
path, native ID or section identifier to the guest.

The original `SArtefactDetectorsSupport::SetVisible` changes the actual
stock `getVisible` flag. Only the currently visible, unparented genuine
world artefact can be ranked and rendered. The stock HUD `eHidden` state
alone does not hide an unparented world model. No unseen hidden artefact
gets a row, coordinates, or new public token. If the same previously
projected real birth becomes hidden, the next actual host capture omits
it immediately (retaining only the private identity for a later actual
reveal); actual pickup/parent change/despawn removes its lifetime entirely.
The existing complete physical snapshot path cancels a stale in-flight image
when source identity/visibility is withdrawn. Delivery still has normal
network/source cadence, not instantaneous distant vision. No guest detector
rank/radius guesses, local `SwitchVisibility`, hidden artefact projection,
A-Life spawn, activation, pickup, quest mutation or inventory/equipment side
effect is added. Only actual stock host reveals are visible to the party;
independent guest detector gameplay and real artifact transfer remain
separate work. Unsupported or mismatched native meshes are withheld. This
is source-checked, not a retail Windows playtest.
