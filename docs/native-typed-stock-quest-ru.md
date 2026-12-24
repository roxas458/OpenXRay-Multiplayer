# Первый ограниченный native путь оригинальных квестов: static info-only

**Не готовая кампания/Windows сборка и не замена оригинальным миссиям.**
Дополнительный source seam для настоящего admitted native host companion
(`--prepared-guest-game-context`). Без активного native admission owner
вызовы `typed_stock_quest::native::offer/commit` не установлены и pending
наблюдатели не допускаются. Не модифицирует обычный stock/Free Play.
Нет извлечённых retail ресурсов или выдуманных retail quest identifiers.
Поддерживаемые определения должны встретиться в реально загружённом
пользовательском CoP XML и canonical stock task manager хоста.

## Кто и с кем говорит

`offer` принимает только точный guest_story `Book::Ticket` + проверку
реального живого допуска; `verified_scope` подтверждает независимый
зарегистрированный CActor/CInventoryOwner/CSE и native client owner, session,
world/scene/admission lease. Дополнительно проверяется действительный
Shared Campaign host actor0, ALife registry, game graph, manager alias,
нормальный ready peer. Pending NPSB/OJ и просто wire Ready недостаточны.
Сервер выбирает **одного** реально достижимого story NPC из текущего native
CObjectList и собственного ALife/CSE/story registry. Он online, уникален,
не занят, жив, talk-enabled и не враждебен host/guest. Проверяются точная
грань локации, host roster incarnation, фактическое положение/направление
гостевого CActor, ≤2 м и зарегистрированная static/dynamic collision LOS.
Host actor не обязан находиться рядом или подтверждать в своём меню;
одновременно открытый native dialogue/modal/rollback блокирует попытку.
Адаптер отказывается при неоднозначном собеседнике/варианте, не принимает
произвольный NPC ID/координату/имя сценария/название задания из сети.

## Действительный stock вариант, а не новый условный квест

Первый поддерживаемый класс — NPC `CharacterInfo().ActorDialogs()`
с **одной static terminal root phrase `0`** из его оригинального
зарегистрированного stock dialogue XML. `CPhraseDialog::Load` у динамического
диалога **сам вызывает Lua init_func**. Поэтому до Load проверяется exact
indexed original XML с одной static `phrase_list`/phrase, без init_func,
script_text, next branches, Lua precondition/action/disable_info.
Затем действительно загружённый stock `CPhraseDialog`/CPhrase graph/helper
повторно сравнивается с source metadata. Разрешены только canonical
`has_info`/`dont_has_info` (не вызывается скриптовый Precondition) и ровно
один `give_info`. Перед commit сравниваются exact native root/title/text,
priority, actual static caption и passive dialog-unlocks metadata, а не
только хэш имени или локализованная строка. Нет `SayPhrase`/следующего
автоответа и нет подмены `Actor`/`db.actor`.

Далее actual loaded `CInfoPortion`:

1. **Получить stock задачу:** ровно один native `GameTasks` id, который не
   присутствует в canonical registry ранее. Других активных задач на этом
   ограниченном первом этапе нет. `CGameTaskManager::m_gameTaskXml` должен
   иметь ровно одну текущую definition этого id и один native root objective
   с единственным `infoportion_complete`, без fail flags/functions/side-effect
   infos, encyclopedia/map/icon и script callbacks. Completion info ещё не
   известен actor0. Изначальная задача окажется в состоянии active.
2. **Сдать info-only stock задачу:** `CInfoPortion` не создаёт ещё одну задачу,
   а exact единственный текущий native active root уже принят в canonical
   registry. Его actual loaded `CGameTask` (не только XML исходник) имеет
   именно этот completion info, один root objective и не содержит fail,
   timer, Lua/pending script helper или completion effect. Проверяется
   exact shared JournalKey и native root pointer. После получения info
   повторно проверяется актуальная metadata **перед** stock `UpdateState()`;
   только если реальный native predicate возвращает Completed, вызывается
   обычный `CGameTaskManager::SetTaskState` для этого actual root.

`CActor::TransferInfo` также запускает `eInventoryInfo`/`eTaskStateChange`,
даже если в XML не указаны function tags. Поэтому эти actual callback slots
обязаны не содержать связанного Lua callback. Проверка не создаёт запись
(`m_callbacks.find`, не `callback()[...]`). CInfoPortion helper, disable infos,
articles, дополнительные задачи запрещены. Passive DialogNames лишь
разблокирует stock каталоги в host knowledge; не запускаются новые диалоги.
Миссии с payment/reward, динамическими callbacks, несколькими ответами,
script-based completion/failure, item delivery, reputation/AI actions или
неизвестными семантиками сейчас **отвергаются явно**. Даже простая retail
задача может иметь общий actor binder callback; тогда этот adapter откажет.
Не выдавать отсутствие подходящего сценария за полное прохождение кампании.

## Однократная запись и общий журнал

Показывается один exact typed offer/token с текущим локализованным текстом
на 8 s. Команда не содержит произвольных native handles/task ids. Host
revalidate перед действием: exact registered admitted participant/nearby
native NPC, scope marks/generation, metadata, canonical task registry+journal,
actual guest/host CInventory identity, native children held in local Level
(parent, item owner, object/ID, condition, ModifyFrame, money). Это
read-only no-payment наблюдение двух рюкзаков, НЕ доказательство полного
CSE mirror или переводов всех личных предметов. Единственный поддерживаемый
side effect — canonical host actor0 `TransferInfo` в stock путь. Для info-only
turn-in – затем точный штатный UpdateState/SetTaskState. Старое предложение
погашено перед любым действием; repeat уже существующего host info/task
отклоняется также после переподключения/обычной загрузки. Проверяется одна
точная смена root: новый active или существующий active→completed, same
native root pointer для предыдущих задач, отсутствие других изменений
(кроме штатного active selection), unchanged local bag/money witness,
новая проверка native owner+contact после операции. Только после этого
обычный canonical host journal refresh; никакого synthetic quest card,
выдуманного guest payment или повторного stock вызова. Если postcondition
не доказан, typed path останавливается, закрывает публикацию входа и общий
action gate, новые common checkpoint baseline/arrival publication и переходы;
старый подтверждённый recovery group не заменяется. Обычная stock запись
файла сама по себе может оставаться возможной, не является новой co-op
контрольной точкой. Нужна подтверждённая общая точка восстановления, не
угадывать компенсацию. Автоматический reset этого quarantine не подключён;
explicit Solo/Free Play не становится запрещённым от старого shared poison.

## Следующие реальные расширения

Следующий typed adapter должен явно доказать настоящий native guest payer
и recipient (CInventory+CSE child ownership, exact actual registered actor
и lifecycle), real supported CoP payment/reward, единственную host story
commit, отсутствие дюпов, checkpoint/rollback одного полного состояния.
Расширять по установленным retail диалогам/action metadata с known typed
Lua replacements/canonical script context, не подавлять все callbacks или
устанавливать глобальный `db.actor`. Этот info-only subset не заменяет цель:
любой игрок принимает и сдаёт оригинальные квесты со своим инвентарём, у
всех одна история. Нужен авторизованный actual GOG playtest с host далеко,
гостем рядом, late join/shared diary и настоящей миссией; затем payment
при отсутствии предмета у одного игрока и наличии у другого, ровно одна
награда правильному участнику, rollback/reconnect/смерть/переходы по
согласованным контрольным точкам и вся кампания.

## Проверки

- `typed_stock_quest_contract`: portable C++17 strict + C++20 UBSan — exact
  canonical root transition/no duplicate/no stale lease, one-shot gate,
  mismatch raw metadata/selection, no payment/money mutation, corruption
  quarantine, grant/finish (синтетический контракт, не stock gameplay). RED-модификация без
  проверки bag equality закономерно пропустила бы изменение личных денег
  и провалила тест; оригинальный gate прошёл.
- `native_typed_stock_metadata` — exact pinned OpenXRay compiled/link/run one
  native fixture TU с настоящим `CUIXml::Set`, загруженным настоящим
  `CPhraseDialog` graph, `CInfoPortion` data, реальным `CGameTask::Load`,
  запретом script/init_func/next и живым task helper mutation. Fixture
  содержит authored minimal XML только для теста, не assets игры. Нет
  native actor spawn/registered payer, Lua execution или live stock commit.
- Все 14 валидных сочетаний optional/default `patch_openxray --check`
  на чистом e973013 pin; actual matched `Level.cpp -fsyntax-only` с native
  typed seam прошёл без ошибок. После этих native проверок усилено точное
  сравнение raw metadata/priority/unlocked dialogues и повторная проверка
  live root side effects перед `UpdateState`, отказ новых common checkpoint/route при quarantine и formatting. Последняя
  portable + source проверка прошла; дополнительный повтор native TU нужен
  при очередном серийном matched build. Полный native runtime link/playtest
  и retail квестовый проход пока НЕ выполнены.

Продолжение: [проверка точных загруженных Lua-предикатов и личных эффектов](native-stock-script-effects-ru.md).
