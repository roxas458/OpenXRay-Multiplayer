# Party nicknames & target identification

In **Cooperative** (also available from the pause/main menu), enter a nickname and choose **Save nickname**. Resume play to update connected players; no reconnect or new game is necessary. Host and Join also apply valid text before connecting. Back alone does not save edits. The name is stored in the local game profile’s `$app_data_root$/oxrmp_nickname.txt` as UTF-8. Two installations using one writable profile will share the saved preference; use separate profiles to keep distinct names. Empty restores the slot label, such as P2.

Use up to 24 Russian or English letters, digits, spaces, hyphens or underscores. P1, P2, etc. are reserved. A duplicate display name is suffixed by its authoritative player slot, never used to authorize a game action. Names are display-only, not accounts.

With the game's normal crosshair information enabled, point at the visible body of a party member within 50 m. The existing native target text shows two centered neutral-yellow lines: their name and the locally translated character community, or **Player** if unknown. Pointing at a nearer NPC retains the vanilla target text; walls and doors block player labels. Stale, unloaded, dead or disconnected proxies are not targeted. This is a conservative intersection with the rendered remote actor's stance-adjusted body volume, not per-pixel mesh testing. The player's chosen name is not written into retail NPC definitions or savegames.

When a connected peer has supplied timing samples the menu also shows link RTT and jitter in milliseconds (worst measured active link values on the host). No live samples means no latency row, not a fictional 0 ms.
