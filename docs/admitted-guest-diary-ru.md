# Гостевой журнал только при реальном допуске к игре

**Контракт будущего игрового HUD, не включён в текущий Prepared/observer
runtime.** Ни стандартное сетевое `Ready`, ни OJ/NPSB, ни detached native
Actor/Game/physics resources не являются достаточным игровым допуском.
Существующие Free Play, stock actor-0 PDA и pending viewer остаются как были.

## Источник и проверка

- Единственный источник текста для будущего игрового гостевого журнала:
  `Endpoint::campaign_quest_baseline(profile, generation)`. Это полностью
  собранная актуальная редакция *обычного* `JournalReceiver::complete_book`,
  без пропущенных заданий, с точным нечётным world generation. Не
  `Endpoint::journal()` (может удерживать старый том во время получения
  нового) и не `dropin_journal_view`/OJ pending observer.
- Новый read-only `admitted_journal_socket` возвращает слабую локальную
  identity mark только после обычного `connect`, при host-acknowledged
  roster, ненулевом guest peer > 1, exact game/protocol/map/manifest, открытом
  текущем world generation и недавнем фактическом приёме ENet. Хост, pending
  drop-in, Free Play, закрытый/устаревший сокет или другая локация не дают
  mark. `Endpoint::close` уничтожает её, включая повторное подключение тем
  же объектом Endpoint. Существующий wire protocol и stock API не меняются.
  Свежесть означает current complete *received* редакцию плюс живой local
  world/link, **не** доказательство текущей серверной Lua-фазы в момент
  рендера: обычный wire не сообщает каждую host dirty observation. Реальный
  admission должен закрывать owner/lease при смене или потере world proof;
  этот read-only API не даёт разрешения на изменение квеста.
- `guest_diary::Gate` создаётся одним настоящим guest UI owner. `Witness`
  должен каждый раз синхронно получить exact native *admitted* guest role,
  world GUID/manifest, campaign binding, независимого story/player, guest
  native actor/client IDs (actor != 0), свой native actor/owner/inventory и
  scene/control identity. Не строить `Scope` из пакета, имени, положения,
  наличия detached CSE, обычного `Ready`, OJ receipt или Prepared Game. Это
  переносимый контракт проверенных фактов, не сам native CActor proof.
  Актуальный игровой adapter ещё не существует; вызов оставлен отключённым.
- Все пять слабых lifetime marks (socket, Level, native actor, native owner,
  admission lease) должны быть живыми и различными. Сопоставляются exact
  registered local object identities (Level, actor, owner, personal inventory),
  полученные owner'ом из действительных native регистраций. Нельзя получать
  это из `Actor()`/`db.actor` по предположению или заимствовать story owner.
  При actual `CLevel` replacement, net_Stop, inventory/native owner change,
  хостовом rollback/travel, нового сокета, lease revocation или local actor
  loss уничтожить Gate (или `retire`) *до* удаления ресурсов и снятия
  view/control. Повторный scope должен создать новый Gate; старый не оживает.

## Представление

`Gate::begin` не синтезирует задачи. `visit`, `focus`, `press` каждый раз
проверяют owner thread, native witness и exact live socket/world. Если новый
том ещё неполон/omitted, не передают callback старый том и не принимают
навигацию. Внутренний локальный cursor может пережить partial revision в
той же identity; после полного тома найден по `JournalKey` (task, время
получения, occurrence) + objective, а не позиции, локальному CGameTask ID или
одному названию. Первая строка или локальный fallback при исчезновении цели
не изменяет выбранные/отмеченные хостом задачи. Mismatch/teardown полностью
очищают cursor. Локальный `journal_view::Model`/`page` переиспользует
существующий read-only HUD layout, без stock PDA, Lua, глобального task
manager, reward, give/turn-in/activate или изменения инвентаря. Не публиковать
старую глобальную Free Play HUD mailbox; будущий draw должен пользоваться
синхронной `visit` на owner thread, не кэшировать Model/engine pointers.
Если draw будет на другом потоке, понадобится отдельная revoke-safe
read-only presentation snapshot, а не доступ к native owner оттуда.

## Регрессионный тест

`admitted_guest_diary_contract`: actual ENet host, обычный peer и pending
observer с реально полученным OJ; отказ pending/host даже при полном
томе, отказ mismatched native role/actor/owner/world/socket, точный focus,
partial/omitted скрывают старый том, полный новый том сохраняет key cursor,
canonical host journal не изменён. Lease retirement, host rollback epoch и
повторное подключение старым Endpoint не сохраняют предыдущего scope.
Native actor/owner/inventory факты в этом тесте намеренно fixture-only.
Не доказывает настоящий guest CActor, допуск или оригинальное прохождение
CoP квестов на Windows.

Проверено на данном изменении: C++17 Release targeted 4/4
(`admitted_guest_diary_contract`, `journal_view_test`,
`ordinary_load_enet`, `verified_observer_journal`); C++20 UBSan для
точных core + Endpoint + нового fixture TU (ENet C library штатная).
Отдельная RED-проверка: замена getter на `Endpoint::journal()` в
изолированном тестовом include пропустила бы старый том в callback при
partial update; fixture закономерно завершился ошибкой. Исходный gate
прошёл. Также проверены owner-thread, disconnected/reused endpoint,
строгий транспортный TTL и неизменённый epoch-zero Free Play журнал.
Полный native matched build и Windows playtest не запускались.
