# Подготовленный гостевой TaskManager без локальной кампании

**Экспериментальная защита ресурса, не игровой допуск.** Оригинальные квесты
по-прежнему исполняются только каноническим story actor 0 хоста. Этот этап
не создаёт/не подключает настоящий Level, Game, CActor, HUD, транспорт, Lua
или CGameTask. Он устраняет один риск перед будущим нативным гостевым Level:
обычный конструктор `CLevel` всегда создаёт `CGameTaskManager`, чей stock
конструктор инициализирует wrapper владельца 0, загружает общий XML и читает
`g_active_task_id`, потенциально создавая устаревшие локальные записи задачи
до загрузки нужного мира.

## Явная роль до stock Level constructor

Изменение применяется **только** дополнительным флагом полного matched-kit
`tools/patch_openxray.py --prepared-guest-actor --prepared-guest-game-context`.
В стандартном single-DLL overlay ни эти поля/конструкторы менеджера, ни
ограничитель фабрики Level не добавляются. В дополнительной конфигурации без
явной подготовки обычный SP/хостовый Level продолжает создавать исходный
stock `CGameTaskManager()`.

Будущий собственник локального гостевого ресурса обязан до вызова stock
Level factory создать `guest_task::PreparedLevelRole` с **точным**
`guest_game::Prepared` и его `guest_game::Seed`. Native wrapper проверяет
отсутствие уже созданного Level/актёра, не-dedicated режим и actual detached
`Prepared::matches(seed)`; seed также должен иметь отдельный ненулевой actor
ID и корректный native Game/clock input. Никакого сетевого допуска этот
локальный token не выдаёт. Сейчас ни один игровой маршрут его не создаёт.

RAII reservation привязан к owner thread и допускает ровно один `CLevel`.
Неверный seed/контекст, повторное потребление, вложенный или чужой поток
отказываются от подготовки вместо тихого отката к actor-0 менеджеру. В
`CLevel` base `IGame_Level` уже установил `g_pGameLevel=this`; отказ на
этом этапе намеренно fail-closed до stock manager allocation. Так как
stock Level factory не принимает аргументы, будущий loader обязан проверить
`ready()` до фабрики и `consumed()` после неё, не передавать RAII scope другому
потоку и обеспечить корректную Level lifecycle. Никакой `Server==nullptr`,
переменная окружения или сетевой пакет не выбирает роль.

## Inert resource вместо второй истории

Дополнительный `CGameTaskManager(PreparedFrontendTag)` не конструирует
wrapper/не загружает или очищает общий `m_gameTaskXml`/не читает и не записывает
`g_active_task_id`; деструктор не исполняет stock story cleanup. Роль immutable.
`OXRMP_TaskRows()` в этом режиме возвращает только адрес отдельного const
пустого вектора экземпляра, не actor-0 ALife vector и не mutable fallback.
Запросы возвращают `nullptr`/0, `ActualFrame()==0`. `GiveGameTaskToActor`
(оба overload), `SetTaskState`, `SetActiveTask`, `UpdateTasks`,
`UpdateActiveTask`, `MapLocationRelcase`, `CleanupTasks`, `AllowMultipleTask`,
`ResetStorage` и `DumpTasks` не переходят к оригинальному коду, а переданный
borrowed `CGameTask*` не усыновляется, не освобождается и не изменяется.
Оригинальный `GetGameTasks()` возвращает **изменяемую** ссылку; дать её даже
на пустой локальный контейнер было бы недопустимым обходом роли. При
неожиданном вызове в prepared frontend эта функция fail-closed (abort);
для чтения доступен только const inert view. Поэтому сначала необходимо
адаптировать stock UI/скриптовые пути, а не включать их поверх этой заготовки.

Это не замена всех проверок контекста: вызов stock `CActor::AddGameTask`
на будущем гостевом актёре, который находится **в хостовом** Level, всё ещё
имеет доступ к story host manager, потому отдельная доказанная participant
execution boundary обязательна. Подготовленный гостевой локальный Level
не может использовать этот менеджер для восстановления/симуляции actor-0
кампании. Гостевой HUD в будущем читает только host JournalReceiver, после
реального verified admission, с точным текущим epoch/level/profile, очищает
старую pending/solo редакцию на переходах; никакого создания `CGameTask`
для отображения, stock PDA или глобального `Actor()`/`db.actor` spoof.

## Проверки и невыполненные ворота

- `prepared_guest_task_role`: portable RED (до seam всегда stock) → GREEN,
  explicit local one-shot, недопустимый actor/seed/context, повтор/вложенность,
  другой поток, освобождение reservation, отсутствие ложного stock fallback.
- `tests/check_prepared_guest_task_overlay.py --engine <pinned-engine> --mode pinned`:
  из exact Git blobs применяет обычный stock observation patch + optional role
  in-memory/temp only, сверяет неотличимый обычный ctor, все guarded методы,
  сохранение старых stock postcommit hints и optional Level hook. `--mode
  default`/`--mode fixture` проверяют фактический подготовленный engine source.
- Дополнительный native `oxrmp_check_prepared_guest_task_manager`: actual stock
  manager fixture без Level/Game/HUD/ALife, distinct пустые const rows,
  null/0 queries/mutations, explicit invalid/reused pre-Level scope refusal и
  сохранение sentinel global story selection до/после ctor/dtor.
  **Нативный isolated fixture проверен**: точные patched `GametaskManager.cpp`
  и `tests/native_prepared_guest_task_manager.cpp` скомпилированы по одному TU
  с `-g0`, затем слинкованы с существующими pinned Linux stock engine
  libraries. В исполняемом файле подтверждены собственные patched ctor,
  GetGameTasks и stock global active ID symbols; программа вернула
  `NATIVE_PREPARED_GUEST_TASK_MANAGER_OK`. Это не полная сборка matched-kit:
  никакой `Level`/Game/HUD не установлены, native wrapper role-before-Level
  проверен source audit, а Local Scope refusal — внутри native fixture.
  Полный optional build/Windows прохождение остаются отдельным этапом.

Настоящий guest Game/Level attach, local actor, native player/inventory и
управляемый HUD требуют отдельных нативных проверок. Этот commit не меняет
работающий Shared Campaign/Free Play, не допускает клиента и не закрывает
пользовательский критерий «любой игрок выполняет оригинальные квесты».
