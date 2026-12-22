# The host's quest journal

**Left Alt + J** opens the same party journal from the world or the PDA. The PDA
displays the shortcut in a connected session. Up/Down moves one row, Page Up/Down
moves a screen, Home/End goes to either end, Enter opens or closes full details,
and Esc goes back. The game is not paused for the party. This view cannot grant,
abandon, mark complete, or pay out a quest.

The source of truth is the running host's native game task registry, not the
guest's local single-player journal. Active, completed and failed tasks include
their indexed objectives, status, host-tracked objective and the current
localized title and description (in the host's game language). The list places
active tasks first, newest first within each group. Repeated grants are separated
by task ID, native receive time and a registry-order tie-breaker for the same
game tick. No retail texts or textures are bundled.

Guests can still choose an offered answer (Left Alt + 1–8), or use a uniquely
identified nearby story NPC to invite the host to open a conversation. Ordinary
host dialogue and guest choices accepted in the **host's actual dialogue** run
through the same native quest scripts once. If a conversation, item hand-in,
location trigger, info portion or other host-side event actually changes a task,
the journal reflects the resulting change. Local sandbox actions, disconnected
guest dialogue, local-only scripts and items in a guest's own save do not advance
the host's story by being displayed here. The mod never invokes guest
GiveGameTaskToActor, SetTaskState or reward callbacks to imitate that progress.
Guest inventories, private PDA map spots, queued Lua and separate saves aren't
cloned by the journal.

Journal editions update atomically, roughly three quarters of a second after a
host observation plus network time. New arrivals get a complete edition; a
changed edition reuses its unchanged prefix and suffix. During transfer, the
prior complete edition stays visible. Closing or changing the level discards the
old journal. After travel or checkpoint loading it is rebuilt from the host's
current native registry. This does not depend on the optional diagnostic
campaign HUD. The cap is 4,096 rows including objectives (native source scan up
to 16,384 task records); oversized, uninitialized or excess tasks are counted
and displayed as omitted, not silently shown as complete. Titles are limited to
144 UTF-8 bytes and descriptions 384; text is sanitized, not evaluated.

## Retail Windows check (bring your own CoP 1.6.02 data)

1. Host the same save/manifest and join with two guests. Open the PDA and use
   Left Alt + J. Compare a native host PDA task title, description and tracked
   objective against the shared journal on each machine; check Cyrillic at
   windowed and fullscreen sizes.
2. On a nearby quest giver, have a guest request a native host dialogue answer.
   Confirm that the host's actual PDA records the quest and there is no second
   reward in either guest's save. Advance a native objective; complete or fail
   a separate task, then verify the exact text/status on an already-connected
   guest and one who joins afterward.
3. Save, travel to another level and load an older checkpoint. The prior
   incomplete edition must not flash on reconnect. Check that the journal now
   matches the *loaded host save*, even when the previous session had tasks
   the loaded save lacks.
