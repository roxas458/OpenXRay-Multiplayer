# Party saves and coordinated travel (CoP, 0.11)
* **Save:** A real host quick/manual save through the stock game sends a checkpoint request to the ready guests on the same level only **after** the host file is closed and its complete header and compressed bytes are reread and compared. The guest runs its own native ALife serializer, with its own actor and local world. It is not a copy of the host save or an exact lockstep snapshot. Resume both game windows; closed, dead, paused or disconnected clients cannot be counted as successful. The host sees the verified count, e.g. 1/2.
* **Local choice:** In Cooperative, **Save with host** is on by default for co-op. Guests may switch it off (or set `OXRMP_SHARED_CHECKPOINTS=0` before launch). Solo remains unchanged. Guest files are separate `oxrmp_cp_*.scop` slots under each game's `$game_saves$`; ordinary quicksave, autosave and the guest's last-save selection are preserved. No file paths or data are received from another PC. To restore, use the normal Load dialog on each machine; a campaign rollback is not an atomic multi-PC operation.
* **Travel:** The host confirms a stock exit or guide. Each guest sees the target level and must select **the same native route in their own game** within 90 seconds; going there together in advance is easiest. A prior local confirmation within that window can count. A guest cannot make the host move, and no peer supplies spawn coordinates, scripts or graph IDs. Route comparison includes source and destination, local graph GUIDs and the exact stock target/spawn arguments. A guide that selects different dynamic landings will not match. Eligibility, payment, quest restrictions and any guide script side effects remain local; they are not rolled back.
* After everyone accepts, each instance uses its own approved stock change-level path and writes a new verified `oxrmp_tr_*.scop` arrival save instead of replacing its regular autosave. The host first verifies **its own** immutable arrival save. Only then does it commit the route and authorize guests to write theirs; a failed host save leaves everyone on the source level. Once a guest verifies its own arrival save, it keeps the old connection alive and waits for an application-level host receipt before reloading. The host services reliable retransmissions while guests leave, for up to 15 seconds; a staged guest waits up to 8 seconds for its receipt. A disconnect or missing receipt never cancels a committed local arrival. Only explicit guest save confirmations count: the host reports verified, failed and unconfirmed separately, **not** that players have finished loading. Persistent loss can still separate the group. On a guest that never received the commit there is no new arrival save: select the same route again after disconnecting from the old session, then rejoin the host at the destination. On a guest that staged successfully, use its own matching party arrival slot if necessary. After each native reload the previous transport/entities are discarded; the saved role/address are reused. The guest retries a temporary profile mismatch for up to three minutes after a confirmed departure, without ignoring compatibility checks. Reaching the agreed level is verified locally, not by assuming an old player ID survived reconnection.
* No file is silently overwritten or deleted. New slots are capped at 128 files / 1 GiB per save directory, reserve 32 MiB free, with 128 MiB maximum compressed payload per checkpoint. If a directory is full, archive unused party slots yourself. Disk-full, opt-out, stale/mismatched routes and timed-out/disconnected guests must not be reported as successes. Same PC tests should use independent writable game profiles.

## Shared Campaign: одна локация на группу

Штатный переход запускает хост. Гости выбирают тот же выход или того же
проводника у себя; другой маршрут не считается согласием. Если кто-то только
подключается, хост ждёт, пока у него появится участник, и снова выбирает выход.
Пока идёт голосование или хост завершает переход, новый клиент не может
войти на прежнюю локацию. Уход участника до сохранения прибытия отменяет
переход. Гость без соединения не уходит через штатный выход самостоятельно;
чтобы играть отдельно, нужно явно выбрать Solo. Для обычной одиночной игры и
Free Play эти новые блокировки не включаются.

**Проверка на двух копиях CoP:** подключить гостя на Затоне; попробовать у
гостя другой выход; затем выбрать один маршрут у обоих. До решения хоста
оба должны остаться на Затоне. Повторить с обрывом связи до подтверждения:
у хоста не должно быть перехода, гость не должен уйти через выход во время
переподключения. Отдельно проверить обычный одиночный переход.

Это не перенос сохранения на новый компьютер и не автоматическая телепортация
позднего игрока. При обрыве связи **после** подтверждённого сохранения прибытия
игрокам может понадобиться загрузить свои проверенные сохранения прибытия и
заново подключиться на общей локации. У модовых скриптов, загружающих
произвольное сохранение в обход штатного перехода, другой путь исполнения.

**0.15, хост без подключённых гостей:** Shared Campaign больше не пропускает
непроверенный штатный переход только из-за пустого состава. Хост проверяет тот
же локальный маршрут до и после `on_before_change_level`, замораживает приём
новых игроков и использует отдельное проверенное `oxrmp_tr_*.scop` сохранение
прибытия. При отказе записи сохраняется исходная локация; при успехе прежняя
локация остаётся закрытой для подключений до штатного завершения перехода.
Обычная одиночная игра и Free Play не меняются.

`checkpoint_native_alone_route` проверяет фактические функции перехода с
явными подстановками движка, в том числе изменение маршрута скриптом, отказ
сохранения, повторный вход в native-обработчик и смену состава. Это не запуск
штатного игрового сохранения; требуется отдельный тест на установленной CoP.

### Authenticated native party travel (launcherless host)

The original host's stock guide/exit now has an independent active-member
preflight. It reads the exact current marked campaign source even during an
ordinary NPC dialogue (new admission and ordinary save still require the
normal safe-save owner). It audits all physical returning guest bags and all
previously detached same-reader Handoffs, preserving every absent member in
the previous immutable group. A pending initial member, incomplete role,
unsettled inventory/combat/effect, unconsumed fresh starter, or dirty
native world custody vetoes the transition before the stock writer.
Only after actual private native body/role retirement and detached state
readback may the original stock route proceed.

The original post-guide script and the exclusive stock arrival writer,
including the actual target actor graph/node and canonical registry witness,
determine the new destination bytes. The local personal store atomically
seals exactly those merged independent rows under the distinct destination
level and key; no prior save or individual record is rewritten. The
existing pinned stock arrival reader and subsequent newly verified common
writer are still required. Automatic authenticated host/guest continuation
uses new sockets and the strictly newer same-campaign destination offer,
not any old role or stock save supplied by a guest. If a valid departure
fails, the previous immutable group and audited detached source bags remain;
a manual fresh common save on the original level may be required before
reopening admission. Source guards and fixture cases cover this lane; the
user's manual Windows x64 paired campaign/travel test remains required.

### First shared snapshot after Create Game

The native Cooperative → Create Game entry retains the original stock
difficulty/new-game page. It now issues a single local Create intent. Only
the actual original stock `new_only` path may consume it, and only the
successful genuine new-game completion on that native scene/load birth
permits an automatic initial writer. Selecting Continue, another role,
or processing an unrelated stock reader discards it; a failed stock load
that falls back to a new game cannot use it.

After the actual actor 0, server, ALife story graph, native owner and
complete world remain stable and all mutation/condition/custody gates
permit a stock save, an owner-frame writer attempts one unique exclusive
private checkpoint (no ordinary save basename is overwritten). The exact
entered writer alone may seed the new local campaign identity. Canonical
stock registry, journal, disk bytes and marker still undergo the ordinary
common snapshot verification before the invite pane becomes ready. A
failed attempt does not create a Ready role or retry indefinitely; the
user can perform a normal original save later. The source guards and
menu intent fixture are not Windows/game-runtime validation.

### Original manual and scripted autosaves

The original CoP scripted scenario autosave and the ordinary/quick-save
console all enter the native local stock single-player packet writer. The
authenticated host now validates the actual local stock actor/server sender
and exact original basename (localized bytes retained; no paths or
reserved recovery slots), and may serialize an original normal-dialogue
stock save after exact private Handoff retirement. New role admission still
requires the ordinary safe owner; no unsettled quest, inventory, emission,
sleep, or other typed effect is bypassed. A transient pre-writer refusal
can defer the exact local request (coalesced by basename, bounded to four
and 20 seconds) after the owner visitor unwinds. This does not claim
success, issue another save after a writer already entered, extend its
retry lifetime, or replay on another actual stock reader/location. The
stock saved HUD and thumbnail are emitted only after actual verified
common publication; an actual successful deferred replay generates the
matching stock thumbnail at the current original scene.

If a real common writer fails after retiring the actual native guests,
the immutable prior stock export and the independently audited detached
private group are retained as a **writer-only** recovery anchor, not a
public stale join offer. The next true original local stock writer can
recover this anchor only in the same actual world/scene/load, with the
same verified prior immutable export, complete saved profile roster and
exact retained bags, including absent members. A strictly later transport
generation alone may rebind those same values; it never resets them.
Actual stock load/new-game supersedes the anchor. Success consumes the
anchor only after the actual common group, new stock export and old
physical custody retirement are verified.

An ordinary private common writer also emits its own small non-executable
edition chunk only after exact packet-owner entry. This distinguishes
two genuine stock writers even when only a guest's private inventory
changed and all original ALife bytes were identical, so neither the
earlier independent player state nor its immutable checkpoint key needs
to be overwritten. Normal original stock basename semantics remain
unchanged; no extra duplicate local save is fabricated on failure. The
source regressions and packet fixture have not been compiled or run
against the user's Windows game.

For a party with saved personal profiles, a map arrival must be the next
actual CLevel birth **and** the next completed stock load after its retained
source reader. Matching the original arrival bytes and graph/node alone is
not enough. This applies when all guests already had profiles, not only
while an unused first-admission receipt is carried. A skipped or reused
reader cannot open the next writer or publish a stale party for reconnect.

On a marked native menu host the original `M_CHANGE_LEVEL` must also come
from the actual connected local stock client owning actor zero, before any
group capture or retirement. The check uses the server's real client/actor
registries and current session, not a hard-coded numeric player ID. It
does not replace Zulus' cutscene or issue a change-level packet itself.
Ordinary single-player and the existing local legacy path are unchanged.

An enrolled native party's voted restore now requires the exact next
successful stock load. QuickLoad must retain its scene birth; a cross-map
M_LOAD_GAME reconnect must have the immediate next CLevel birth. A matching
old save image at a skipped or repeated stock reader cannot authorize a
fresh common writer, even after consent was obtained.

Automatic whole-party recovery after a confirmed death shares the native
pre-unload input fence with voted common loads. Authorization and borrowing
the original compressed image are not consumption. A rejected or repeated
image read returns before ALife unload and keeps recovery fenced; it cannot
be promoted into ordinary read setup or a new campaign.

Historical restore validates any existing independent SHA-256 common-save
receipt and exact personal-group digest even while the old transfer cache
still contains that save. A genuinely pre-archive legacy snapshot can use
its already-verified cached identity and complete native group; a malformed,
foreign, contradictory or removed-during-vote receipt may not silently take
that path. Original save and receipt files remain untouched.

After an interrupted personal-profile write, the existing closed group can
still be restored if the only additional file is the exact unpublished
`profile.pending` staging basename, ordinary single-link and within the
profile size limit. Its data is neither read nor changed by the group census;
all committed independent profile revisions and the entire immutable group
must still match. A real extra/missing committed profile, directory, symlink,
hard link, oversized stage or unexpected filename is not treated as recovery.

Windows personal-profile and immutable group writers now explicitly flush the
staging file through an exclusive Win32 handle before publishing it. The
ordinary single-link file, exact serialized length and bytes are checked on
that same handle, then `FlushFileBuffers` and handle close must succeed
before the existing atomic `MoveFileExW` operation. Group publications remain
no-clobber and interrupted stages are still not committed profiles. This
changes the private sidecar durability path, not the stock game's save format
or its own I/O guarantees; actual Windows crash acceptance remains manual.

A process interruption while writing the mutable host transfer pointer
`candidate.bin` no longer blocks every subsequent verified checkpoint
publication. Under the original exclusive publication lock, the next writer
may use another of the 16 precise candidate staging names when prior stages
are ordinary private directories containing only an optional bounded,
single-link payload. Old staged bytes are not read, promoted, removed or
overwritten. The actual current candidate and complete new stock image and
baseline are still independently verified; unknown staged files or a corrupt
committed candidate refuse the operation. Immutable image, profile, receipt
and host epoch naming rules are unchanged.

### Original guide and Zulus departure-save order

The marked native menu-host path now guards eleven actual original guide/Zulus
member utterances across the installed Zaton, Jupiter and Pripyat dialogue
sources. The actual original `CPhraseDialog::SayPhrase` still invokes the
original mounted `dialogs.save_*travel*` callback once. The loaded graph,
original callback and `xr_effects.scenario_autosave` closure, canonical local
actor zero, actual contacted guide, map/profile, and the original registered
`IsImportantSave` binding must agree. For an enabled important-save setting,
the exact localized original save basename must have a new accepted stock
local save packet serial and that same writer's successful verified common
publication feedback during the call. A prior file or unrelated save cannot
satisfy this condition. The disabled original important-save setting remains
unchanged and does not manufacture a new save.

If the original required save fails or would defer, the stock dialogue remains
at the previous phrase and speaker, before the stock NPC action/fee, travel
info portions or Zulus cutscene. The refused choice's writer is not retained
as an ordinary deferred save; select the same route again after custody is
ready. The ordinary original manual/autosave queues are unchanged. The guard
never sends a level-change packet, adds travel flags, invokes invented Lua or
substitutes personal money. This specifically closes an unsafe original host
travel precondition.

The free original Pripyat → Jupiter guide (`jup_b43_stalker_assistant_pri`)
now also accepts the authenticated guest’s actual original spoken choice.
The host must already have met the guide, the original important autosave
must be enabled, the original surge predicate must permit departure, and the
actual guide/guest/campaign roles must still agree. The guest sees the exact
original question and yes/no choices; saying no performs no operation.
The selected route is consumed once after the native owner visitor unwinds.
The original player-phrase helper runs the actual original scenario-autosave.
Only the initiating member’s captured native Handoff, confirmed retirement,
and that same writer’s verified new common save authorize the original silent
NPC reply (its authored flag and stock close). The actual guide script,
existing stock transition and group arrival writer remain responsible for
travel; no network-triggered new level packet or synthetic quest flag.
The assistant’s paid return (Jupiter → Pripyat) uses the same original
pre-departure save but retains the actual chosen member's exact pre-fee wallet.
The old role necessarily retires. Only a new authenticated role of the same
member on that exact newly published checkpoint can resume the selected
route, while the actual original guide, stock reader, current conditions and
independent wallet still agree. The guest must approach the guide again within
two minutes. During the original terminal helper, only the exact original
5000-ruble `pay_cost_to_guide_to_pripyat` action is adapted to the conserved
native member/NPC wallet transfer. The host actor0 wallet is untouched; the
original info transfer and stock close retain their authored order, and the
original restrictor remains responsible for time advance and travel. The
stock diagnostic/news callback addressing `db.actor` is not replayed for a
foreign player; actual personal balance is authoritative. A failed preflight
performs no debit or travel effect. Any uncertain terminal mutation freezes
the common campaign for verified rollback to the actual pre-fee common save.
Both original Zulus autosaves are NPC-side phrases (not player
utterances). The host guard now correctly verifies the reversed speaker
order. The remote original incomplete expedition (one or two recruited
members, canonical story actor owns the original scientific suit, finished
intro, no surge, actual active Pripyat-group task) also follows the real
stock conversation: the member first speaks phrase 0; Zulus's actual phrase
1 invokes the original scenario-autosave. After exact common publication
and retirement, only the same member's newly admitted role with that exact
checkpoint may approach Zulus again (within two minutes). The retained
NPC answer is displayed as the first line and only its original 11/12
choices are offered. Declining changes no flag. Confirming invokes actual
stock member phrase 11, including the authored group-completion info and
stock dialogue close. The mounted original cutscene and group arrival
logic remain responsible for entering the underground. The full three-NPC
expedition's original immediate disable-UI action still needs independent
binding proof for remote guests; its original host path remains intact.
All six original directed guide routes now use this checkpoint boundary
in the native guest source adapter. Pilot must already have been met, and
his original information about available routes must already be known in
the common campaign. The later route to Pripyat also requires the original
complete evacuation information and the Pripyat guide meeting. The map
flag, not a received price, selects the actual original terms:

| Guide and route | Without maps (wallet / charge) | With maps (wallet / charge) |
| --- | ---: | ---: |
| Pilot, Zaton → Jupiter / Jupiter → Zaton | 3000 / 3000 | 1000 / 1000 |
| Pilot, Zaton → Pripyat | 6000 / 6000 | 4000 / 4000 |
| Garik, Jupiter → Pripyat | 5000 / 5000 | 5000 / 5000 |
| Garik, Pripyat → Jupiter | free | free |
| Garik, Pripyat → Zaton | 5000 / 3000 | 3000 / 1000 |

The original Pripyat-to-Zaton wallet predicate's identifier misleadingly
mentions 10000; the values above are the actual mounted script semantics,
including the difference between eligibility and debit. Pilot's Pripyat
terminal closes the dialogue *before* payment, unlike the other paid
routes. The scoped native adapter preserves those authored action orders.
Only an adequately funded requester is offered an executable paid route;
no insufficient-funds reply grants a trip. A refusal does not save,
charge or move anyone. If the maps or wallet change between confirmation,
checkpoint and the same player's new admitted role, that old offer cannot
be consumed. All paid routes conserve the requesting player's private
wallet and the NPC's purse; actor0's inventory and cash remain unchanged.
The original guide departure/arrival LTX and the native group route gate
remain responsible for scene transition, postprocessing, and checkpoints.

The original host conversation remains unchanged. The two original X8
physical elevator buttons now have a host-only checkpoint barrier in the
native source adapter: with ImportantSave enabled, only the genuine
canonical physical button and exact original mounted/loaded ph_idle
on_use row may cross it. The generator and access-card conditions remain
mandatory. The exact stock save must synchronously publish a newer common
checkpoint before the actual use callback executes. Its original
scenario_autosave acknowledges that same-frame verified write exactly
once rather than writing or retiring the group a second time. The
original flag, UI/fade timers, and levelchanger remain the actual travel
owner; no guest-driven button or substitute teleport is introduced. With
ImportantSave disabled, or outside native shared host mode, the original
stock use is unchanged. Zulus's complete immediate-disable-UI branch
still needs separate cutscene integration. All remote routes and the
four-player end-to-end scripted journey require actual Windows campaign
testing; the source regressions are not gameplay acceptance.
