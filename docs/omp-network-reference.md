# OMP reference audit: networking and replication

This is a reference-only architecture review, not a merge of either OMP tree.
The original OXRMP core remains under its existing MIT license scope. No OMP
source, assets, SDK, binaries or scripting content is copied or distributed.

## Exact upstream revisions and license status

- [xray-omp/omp-engine @ 0edc9b6c](https://github.com/xray-omp/omp-engine/tree/0edc9b6c4ac08654aec9d59aabf75fc493a750ae): repository metadata reports no license and the revision's root contains no license file. The README describes a shared development resource, but a general description is not an explicit permissive source license. Do not copy its code.
- [xrLil-Batya/xray-omp-x64 @ 88820ce3](https://github.com/xrLil-Batya/xray-omp-x64/tree/88820ce3b4f0647264b34206e7e641482508ae1f): [LICENSE at this revision](https://github.com/xrLil-Batya/xray-omp-x64/blob/88820ce3b4f0647264b34206e7e641482508ae1f/LICENSE) is GNU AGPL v3. The [README](https://github.com/xrLil-Batya/xray-omp-x64/blob/88820ce3b4f0647264b34206e7e641482508ae1f/README.md) explicitly identifies the first OMP and several other X-Ray trees as sources. The root AGPL statement alone does not establish rights for every inherited component. Do not copy or link its implementation into the differently licensed OXRMP core without an appropriate rights/compatibility review.

## Read-only references

Both implementations have a transport abstraction choosing DirectPlay or
SteamNetworkingSockets ([original selector](https://github.com/xray-omp/omp-engine/blob/0edc9b6c4ac08654aec9d59aabf75fc493a750ae/src/xrNetServer/NET_Server.h), [x64 selector](https://github.com/xrLil-Batya/xray-omp-x64/blob/88820ce3b4f0647264b34206e7e641482508ae1f/src/xrNetServer/NET_Server.h)). Their Steam transport interfaces identify native connection and pending-client stages ([original](https://github.com/xray-omp/omp-engine/blob/0edc9b6c4ac08654aec9d59aabf75fc493a750ae/src/xrNetServer/SteamNetServer.h), [x64](https://github.com/xrLil-Batya/xray-omp-x64/blob/88820ce3b4f0647264b34206e7e641482508ae1f/src/xrNetServer/SteamNetServer.h)). Native entity updates are scheduled per recipient using owner-relative relevance and several update rates ([original server](https://github.com/xray-omp/omp-engine/blob/0edc9b6c4ac08654aec9d59aabf75fc493a750ae/src/xrGame/xrServer.cpp#L342-L455), [x64 server](https://github.com/xrLil-Batya/xray-omp-x64/blob/88820ce3b4f0647264b34206e7e641482508ae1f/src/xrGame/xrServer.cpp#L340-L453)). The native update importer ([original](https://github.com/xray-omp/omp-engine/blob/0edc9b6c4ac08654aec9d59aabf75fc493a750ae/src/xrGame/xrServer_process_update.cpp), [x64](https://github.com/xrLil-Batya/xray-omp-x64/blob/88820ce3b4f0647264b34206e7e641482508ae1f/src/xrGame/xrServer_process_update.cpp)) is not a substitute for OXRMP's typed owner/ACK/custody admission. OXRMP neither reuses it nor grants stock `net_Ready` or arbitrary entity writes.

The original [README](https://github.com/xray-omp/omp-engine/blob/0edc9b6c4ac08654aec9d59aabf75fc493a750ae/README.md) lists dedicated-engine build configurations; the x64 README describes only its Release/x64 configuration as working. Neither fact establishes compatibility with the pinned OpenXRay 1.6 gameplay source, the existing ENet wire, or a headless host-owned campaign. Replacing ENet or enabling a dedicated host is therefore a separate integration effort, not a capability provided by this change.

## Independent OXRMP implementation

The relevant general design idea is recipient-specific update scheduling. OXRMP
already has bounded separate presentation streams and native recipient scopes;
its fixed bulk flush order, however, can allow the first active stream to spend
every newly freed reliable slot while a WAN peer waits for the others.

`net/src/probe_scene_schedule.hpp` implements an original per-peer rotating cursor.
`flush_probes` uses it only for native-capable peers, while older clients preserve
exact previous ordering. Critical owner/action/quest receipts, bootstrap pieces,
and the managed canonical journal retain their priority. The cursor advances
only after visiting a stream with available bulk room, retains its position
across temporary saturation, scans idle streams without blocking, and resets on
world/offer revocation. Each stream still owns its existing scope, source age,
codec, sequence, and immutable page cursor. All traffic keeps the existing ENet
channel and reliable ordering. No stale evidence is refreshed by the scheduler.

The existing source oracle checks the production wiring and no priority bypass.
The loopback C++ regression source reserves exactly one bulk slot per pass in
actual ENet queues, expects all presentation streams to receive turns, preserves
private receipt priority, and checks cursor independence/reset. It is not a
retail gameplay or measured WAN performance result until the user's manual
build/test runs it.
