# OXRMP 0.13.0-dev: Shared Campaign and party checkpoints

The `feature/0.13-party-checkpoints` branch is under development. Do not install its source archive as a game overlay. Never mix v15 and v16 clients. `main` and its 0.12.0-dev Windows overlay are unchanged.

## What the feature branch contains

* Free Play is the default. Shared Campaign must be selected on **both** machines. Select the same mode before choosing Host / Join. The optional Windows launcher flag is `-SharedCampaign`; `-CampaignSync` is the older observation panel, not the campaign switch.
* Both the exact 128-bit all.spawn GUID and the loaded game graph GUID are incorporated into admission, alongside the level, game, protocol and profile label. They identify world data, not a byte-for-byte identical save or all mod scripts. Use matching installations; use trusted private networks only.
* Guest conversation choices go to the host. A nearby guest may request a unique reachable NPC while the host is nearby; the host need not aim at the NPC. The host checks validity and runs the native dialogue and rewards. Party quest cards describe observed host task changes, not remote copies of a reward.
* The reserve ledger and count messages are read-only for guests. They are **not** physical item transfers, not changes to quest-item ownership, and not a way to make guest items satisfy host quest requirements.
* The host checkpoint coordinator distinguishes sealing, countdown, preparation, commit, receipts, and abort/recovery. Each member needs their **own** sealed local save. A party reload uses the stock CoP save loader. Without a confirmed slot for each participant the coordinator must not pretend everyone loaded. Do not test with irreplaceable saves.

## Windows acceptance check

Before considering this ready for regular play, run the manual Windows job for **this branch**, then complete [the two-window retail CoP 1.6.02 checklist](coop-0.13-ru.md) with separate writable profiles. Specifically try guest A taking a task, guest B attempting to turn it in without the required item, and guest B turning it in after the host obtains it. The reward must be delivered once on the host. Seal a common checkpoint and test both guest and host deaths; a missing or changed member save must prevent loading. A source checkpoint or green headless fixture does not establish these retail outcomes.
