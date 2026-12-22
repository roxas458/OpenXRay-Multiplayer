# v13: equipment and shared dialogue

v13 is a private-LAN protocol. The sender of a guest message must match the
member assigned to that ENet connection. This is connection attribution, not an
account login or an Internet security boundary. v11/v12 handshakes are refused;
never mix 0.9 and 0.10 clients. The wire ceiling is 1,024 bytes.

* **Pose:** four uint64 section fingerprints: outfit, helmet, backpack, held.
  Zero means empty/unknown. A receiver must resolve a known section against its
  own installed content. This is appearance only; no item spawn, ammunition,
  damage, inventory transfer or arbitrary remote asset path.
* **Offer (17):** host only. One level, one host NPC incarnation, one dialogue
  fingerprint and at most eight distinct phrase fingerprints. Host-issued
  generation changes on a new list, closure or reopening. Labels are printable
  bounded UTF-8 (96 bytes/option, 64 bytes/NPC); render as plain text. An empty
  offer closes that visit. Late joiners get the current offer, not old lines.
* **Choice/reply/event (18–20):** ready guests send only their sequence and the
  exact generation, level, host NPC, dialogue and phrase fingerprints. The
  endpoint requires a matching host offer and a living guest within 4 m of a
  host-observed living stalker; both observations expire in two seconds. One
  choice can be pending globally; the native host must claim it and revalidate
  the open native dialogue and eligible option on the game thread. The two-
  second reservation is consumed once. Only after the native action succeeds
  may it be resolved as accepted. The speaker and other ready players see a
  transient host-authored event; only the requester gets the reply. A native
  rejection, wrong level/visit, duplicate, busy offer, distant actor, or timeout
  must not change a task or emit speech. All these messages use reliable ENet.
  At most four guest choices may be outstanding; a member may submit one
  actionable choice per 200 ms. The host’s own committed choices use the same
  feed. An optional host-observed task fingerprint is informational only.
* **Talk invite/receipt (21–22):** a guest can ask the host to open a conversation
  when there is no shared one. Input consists only of sender-bound sequence,
  level and host NPC token. The NPC must have a known story ID, be non-hostile,
  live and within the same freshness/range bounds. At most one invite is shown
  globally; per-member cooldown is three seconds. An accepted delivery receipt
  means the invitation was forwarded, **not** that a conversation or quest
  started. Explicit host consent must consume the eight-second invite, recheck
  the participant and native NPC, then let the ordinary native talk path run.
  Invites expire on disconnect, level/session reset or opening another offer.
* **Campaign state:** quests continue to come exclusively from the host’s
  ordinary game state. No client sends Lua, task-grant commands, free-form
  choice text or native object handles. Quest mirrors do not write guest saves.

Portable checks include strict wire truncation and length checks, old-version
handshake refusal, a simultaneous-choice and consent test, and four real ENet
processes (including a late join and reconnect). The four-process fixture
simulates native consent and a quest transition; it does not replace a test
using matching licensed game installations and an actual NPC quest.
