# Managed campaign: original host quest targets in J (OV14)

The matched native developer path mirrors read-only map point coordinates
beside the selected task or objective in the managed guest's J journal.
This is the host's actual stock map cache, not a local guest quest,
waypoint, safety indication or a second quest manager. X/Z are in metres.

The owner-frame capture requires the already-initialized canonical task
registry and MapManager storage. Exact task receive identity (including
repeat-grant occurrence and objective index), one live task backlink, actual
registered ordinary location, current/last completed stock map cache,
visible current-level native ALife owner and valid stock map coordinate
must all agree. Expired, hidden, retired, user-defined, other-level,
actor-relative and unverified markers are omitted. The last completed
parallel map update is safe to inspect inside the next owner frame because
the pinned render device joins the parallel sequence before the next
FrameMove.

The optional bounded reliable stream is admitted only after the actual
recipient's managed-role ACK. It follows the complete already-sent
canonical journal revision and world; the guest also checks the exact
current revision, role, owner and freshness. A withdrawn or changed
journal, stale marker, or lost role hides the old coordinates. The host
tracked goals are prioritized if more than 32 exact points qualify.
Legacy journal codecs and stock map/PDA mutation are unchanged.

Validation at source stage: tools/check_managed_sources.py includes the
pinned source and wire/Viewer checks. The C++ codec fixture
native_quest_markers_codec is registered for the user's subsequent
manual build/test. No Windows game acceptance or original full campaign
completion has been demonstrated. A useful real acceptance case is a
managed guest viewing J, host changing a tracked active goal, task
completion/removal, and a late join or rejoin to a different world.
