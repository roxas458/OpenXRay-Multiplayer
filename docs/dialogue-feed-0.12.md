# Player speech in co-op

In 0.11 the host received a confirmation for an approved shared offer, but a
guest clicking a native reply in an ordinary local NPC conversation sent **no
event at all**. The previously documented Alt+number route alone did not cover
this ordinary click. The old counterparty was also labelled only by player
number and transient notices could push speech offscreen.

* Use the usual dialogue options. After the native player phrase actually
  executes, other participants see the player's admitted nickname, NPC name,
  and selected response in a high-contrast card in the upper-right, including
  while the host is in a talk window or the PDA. A shared offer is still
  host-authoritative; rejection, a stale option, a rapid duplicate click, an
  automatic greeting or a dummy line is not a successful player choice.
* **Local conversation** marks a line reported from the guest's own native
  dialogue. It does not confirm a quest, an item transfer, or a change to the
  party save. That report contains only bounded visible text and a sequence
  number scoped to the current level. The host attributes it to the connected
  member; display strings are never used as script names, IDs, markup or commands.
* Up to three recent choices are shown, newest first, independently of status
  messages. Cards expire after 9.5 seconds and do not replay on later join or
  survive a level/session change. The sender already sees their own local NPC
  dialogue; ordinary observations aren't echoed into their feed a second time.

**Windows retail check:** run two copies with the same manifest, choose distinct
nicknames and wait for both players to appear. On the guest, click a response
in an ordinary nearby NPC conversation. Check the host sees the actual text
once. Repeat with the host's shared conversation opened and a guest choosing
an offered answer. Refuse/expire an offer, leave and rejoin. There should be
no successful-choice card for the rejected answer or stale replay. This
procedure needs licensed game data; the automated suite uses actual ENet
hosts and native bridge/HUD projections, not a retail level.
