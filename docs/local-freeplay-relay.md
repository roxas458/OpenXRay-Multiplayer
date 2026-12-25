# Local headless Free Play relay (developer stage)

This explicit OXRMP transport mode runs without a local game, renderer or host
avatar. It is not a dedicated authoritative CoP campaign server. It is a
separate local-only compatibility stage for the existing Free Play client.
The ordinary listen host and managed shared-campaign mode are unchanged.

## Manual Windows build and use

After initializing the existing ENet submodule, the developer may manually
configure a separate build directory from the matching repository checkout:

```powershell
cmake -S . -B build-local-relay -DOXRMP_ENET=ON -DOXRMP_LOCAL_RELAY=ON -DOXRMP_TESTS=OFF -A x64
cmake --build build-local-relay --config Release --target oxrmp_local_relay
.\build-local-relay\Release\oxrmp_local_relay.exe zaton cop-local-test 29860
```

The first argument must be the exact already-loaded CoP level's native name;
`zaton` is an example. The second matches the normal Free Play menu manifest
(`cop-local-test`), the third is an available UDP port. The listener binds
**127.0.0.1 only**; there is no CLI bind-address or public server option. Use
Ctrl+C to stop it. Only the developer starts the build and relay.

On the same computer, open the matching OXRMP Free Play client copies and
load the same native level. In the cooperative menu choose Join/Client,
Free Play (not Shared Campaign or managed drop-in), `127.0.0.1`, and the same
port. Exact game, level, protocol and manifest must agree. Each admitted
client receives its own ID greater than 1. ID 1 remains reserved by the
existing protocol and never receives a fake player pose or roster row. Up to
eight actual ready clients are supported by this relay configuration.

The transport forwards the existing clients' observed poses/appearance,
locomotion and bounded jump/landing events, nicknames/factions, and
client-observed display-only dialogue text. Late joins receive membership and
recent real player poses; disconnects remove that exact peer, and reconnects
receive a fresh ID. The relay does not own native simulation, damage, NPCs,
living world, quest decisions, inventory, terrain objects, host saves, weather,
travel or recovery. Game-state requests do not create or mutate an invented
server world. It never grants managed native roles or campaign admission.
Those still require an actual verified native listen-host owner.

The ordinary local relay regression source uses the real production portable
`native::tick` Free Play bridge with one synthetic actor sample stream and
ordinary localhost Endpoint clients. It covers distinct client IDs, exact
profile refusal, no phantom host, late join, eight-client capacity, disconnect
and fresh reconnect, bounded presentation events, denied unsupported NPC
interaction and absence of world/item mutation. The source-only oracle checks
that these paths remain connected to the separate relay mode. No claim is made
that the Windows executable, network regression or retail clients have run
until the developer manually builds/tests this revision.
