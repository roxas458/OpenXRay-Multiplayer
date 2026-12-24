# Host-only marked checkpoint recovery (0.15 experiment)

This path belongs only to the same-PC pending observer experiment
(`OXRMP_LOCAL_DROPIN=1`, loopback, `OXRMP_HOST_OBSERVER_WALK=1`, actual
Shared Campaign host and no ordinary Ready guests). Solo, Free Play and the
existing ready-party rescue protocol are unchanged. A pending observer never
becomes a rescue participant and its detached body has no genuine gameplay
death event.

## Controlled recovery sequence

1. A native host save must pass the stock writer's byte verification, exact
   world/lineage proof, current private export, and one complete immutable
   locally paired personal checkpoint group. The group must satisfy the same
   current single-pair, zero-or-one private medkit policy as normal observer
   startup; a generally valid record with multiple medkits or a larger roster
   is not an eligible recovery source. A first baseline without an enrolled group is **not** a
   recoverable party checkpoint.
2. The same verified, alive story actor must be continuously observed through
   an actual positive-to-zero health/death transition. A replacement actor,
   unknown health, lost scope, roster change, failed write or stale candidate
   cannot manufacture this transition. Pending observers and old join offers
   are withdrawn on death.
3. An eligible death offers a **local host-only choice**: left Alt+left
   Shift+R. There is no automatic load. The key must reach the native level
   owner on a focused game; ordinary stock load is still available if the game
   UI captures the key. Confirming rechecks the exact dead owner, configured
   transfer path/profile, previously captured bytes, and exact private group.
   It creates one new exclusive `oxrmp_cp_152_<epoch>_<generation>_<receipt>.scop`
   in the actual game save directory, within the existing local quota and
   free-space bounds. It never replaces any pre-existing file or slot.
4. A one-shot, separately tagged local `Game:QuickLoad` event can be authorized
   only for that generated basename and within five seconds, with the same
   current dead owner, exact byte comparison and group check. It uses the
   existing stock `restart_simulator` path. Before native object removal, the
   ordinary world barrier is raised; storage loading is required to consume
   the immutable in-process writer bytes (no disk fallback for this event).
   This event cannot be triggered by guest input, rescue packets or filenames
   from another process.
5. The callback after stock ALife load and groups/graph restoration must
   witness the exact marked lineage, saved level/world, saved actor ID and
   pinned image. Only the subsequent fresh, actual ready local CActor with
   correct stock server/scene/client/ALife registration and positive health,
   exact private group and still-closed transport fence can complete the
   recovery. Failure or timeout leaves admission/actions fenced rather than
   claiming success. A separate actual ordinary stock load or deliberate
   native teardown is the fallback.
6. On success the private loaded witness names the same immutable group;
   the host must save again to publish a new confirmed join snapshot. Former
   pending observers must reconnect against the new offer. No guest receipt,
   Ready state, independent stock actor, guest death, group QuickLoad, or
   automatic guest resume is fabricated.

Test only disposable campaigns on matched binaries. `host_only_recovery`
exercises the authorization state machine with exact local files, group and
owner fixtures, including stale/tampered/colliding checkpoints, wrong native
bytes, wrong loaded lineage and wrong post-load owner/group. The Linux native
`oxrmp_check_host_only_recovery` fixture additionally uses the pinned CoP
CMemoryWriter, RTC compression/decompression, real stock
`CSavedGameWrapper::valid_saved_game(IReader&)`, verified lineage and the exact
pinned bytes. Graph and replacement actor facts in that fixture are controlled
inputs, not an actual retail ALife restart. Native compilation or this fixture
is not proof of working retail Windows checkpoint recovery.

## Automatic confirmation timing (test fixture only)

The next candidate policy is tested only by the fixture executable, behind
**both** its `--auto-fixture` argument and the exact local development test
setting `OXRMP_DEV_FIXTURE_HOST_AUTO_RECOVERY=1`. The actual game, launcher,
menu, runtime and event hooks do not consume this setting. Once the same
verified `Recovery` has an eligible observed dead owner, this test-only driver
waits three seconds before invoking the existing `Recovery::prepare`; after
eight seconds without a valid poll it cancels automation and keeps the manual
choice. A manual confirmation preempts the timer; owner/world/life changes,
newer offers, another coordinator, changed bytes/group or a failed one-shot preparation cannot
produce a retry or a second load. The timer never authorizes or constructs a
stock event, mints a death, or creates guest receipts. The native fixture can
then feed exact stock reader bytes and controlled post-load facts through the
same coordinator. This does not enable automatic recovery in actual gameplay.

`ctest -R host_only_recovery_auto_fixture` runs the controlled automated path;
`oxrmp_check_host_only_auto_recovery` on the native Linux build exercises the
same timed preparation with the pinned stock writer/RTC/IReader fixture. A
future actual engine auto-mode needs successful matched Windows death/recovery,
post-load actor and checkpoint validation and normal recovery UX first.
