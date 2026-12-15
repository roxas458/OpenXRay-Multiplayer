# Remote actor and appearance contract (design only)

Protocol v4 transports position, view direction, independent body yaw, locomotion and movement direction. The receiver chooses compatible local animation cycles, not arbitrary remote animation strings. Rendering, movement and native compilation of 0.4.5 require manual validation.

Future equipment replication:
- Negotiate a shared catalog/manifest before admission. Map compact catalog IDs to known local assets; never accept arbitrary remote paths.
- Separate visual appearance from authoritative inventory. A snapshot contains a participant ID, revision and catalog IDs for appearance slots; unknown IDs use local fallback.
- Apply only after admission and actor readiness, reject obsolete revisions, discard state on disconnect or level change.
- A model change should preserve participant identity and pose; create replacement on the engine owner thread, then remove previous representation after successful initialization.

Future native actor lifecycle:
1. Allocate engine object on the game thread using an approved local class and server-issued identity mapping.
2. Keep remote replicas separate from the local controllable actor, quest logic, AI and persistence. A remote character must not create duplicate campaign actors or acquire local control.
3. Apply interpolated pose and animation state through native APIs, then validate collision and ownership separately.
4. Tear down engine object, callbacks and mapping on leave, timeout, level unload or reconnect.

No equipment packets, actual inventory authority or native actor spawning is implemented in this update.
