# Personal guest state (0.15 preparation)

The host's campaign/world, its read-only party reserve and each guest's belongings are separate. This module never opens an OpenXRay save, executes a script, creates an item or decides who a network peer is. The stock game does **not** yet apply these profiles to a guest actor.

The integration contract is deliberately small:

1. Establish trusted membership first. Pass the validated shared CoP profile, exact durable campaign GUID and exact durable member GUID to `personal::bind_guest`. Do not derive those GUIDs from a display name, transient player slot, address, checkpoint receipt or session nonce. Two host playthroughs with the same game assets must have different campaign GUIDs. Both world GUIDs and the campaign label are checked on reading a record; changing level in the same campaign is permitted.
2. Construct `personal::Store` from an existing, absolute, locally chosen private application directory. No peer supplies a path. Sidecars live in the dedicated `oxrmp-personal-v1` directory, never in the save format or a solo save slot.
3. Only a **newly enrolled** member may request `join(key, Arrival::first)`. The OXRMP v1 starter kit is one empty PM, 16 loose cartridges, one medkit, two bandages and one bread. It is not read from the host. A repeated first-join returns an existing record, never another kit. A reconnect always requests `Arrival::returning`: missing, unreadable, corrupt or incompatible data is an error, not a new character.
4. Save the complete supported personal state via `update(key, expected_revision, state)`. Obtain that revision from the previous successful read. Concurrent writers cannot both advance the same revision. A temporary I/O error is not proof of failure to publish: re-read the record before retrying. Unknown sections, invalid equipment references and incomplete snapshots must not be written. Empty inventories and zero health are valid states.
5. The latest personal sidecar is **not** proof that a particular shared world checkpoint includes it. Do not apply it across a world rollback without the matching verified checkpoint/member receipt. No host backpack import, world transfer, automatic recovery overwrite or legacy migration is enabled here.

The first schema supports a bounded catalog, not arbitrary stock/modded items: PM and its plain 9×18 ammunition, jacket, Echo detector, medkit, bandage, antirad, bread, sausage and canned food. It stores item counts, basic condition, loaded rounds, equipped references, and health. It has no representation for arbitrary upgrades, script/quest effects or unique world objects.

Portable CTest gates: `personal_profile_store` and `personal_profile_process_race`. The latter runs eight competing processes and restarts a reader, verifying that exactly one revision and its writer's actual state survive. These are storage tests, not a Windows retail playtest.

For the proposed transition from detached private custody to a genuinely active native guest inventory, see [Live guest custody boundary](native-guest-live-inventory-boundary.md). This is a prerequisite contract, not an enabled inventory path.
