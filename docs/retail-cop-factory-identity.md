# Original CoP private item class identities

The owner-provided CoP 1.6.02 configurations use script registration aliases
for ordinary inventory items. The private guest rucksack previously compared
its loaded PM and FMJ box against the engine's distinct native class IDs
only, refusing those installed sections before actual native construction.
The enclosed private PM/box paths now also accept their precise mounted
script registration pair when the object factory exposes that witness. The
private C++ object and stock CSE must retain the same exact installed class
ID throughout construction, ownership and readback. A missing witness or
mismatched registration still refuses the alias. This does not run the Lua
factory, authorize a public spawn/weapon drop, change ammunition quantities,
or introduce any additional shooting authority. The native registrations
are retained for the existing compatibility profile.

The original archives are private references and are not distributed. This
source-level change requires the manually built original CoP two-player
runtime to verify actual local resource loading and placement.
