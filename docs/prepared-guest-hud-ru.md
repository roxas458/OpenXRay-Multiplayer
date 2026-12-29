# Подготовленный гостевой HUD: offline/null, без stock Game/PDA

**Дополнительная защита только matched full-kit `--prepared-guest-game-context`.**
Не графический интерфейс готового гостя. Не активирует Game, CActor, Level,
GameID, PDA, подключение, скрипты или оригинальные задания. Обычный overlay,
Free Play и хостовая stock UI ветка не меняются.

## Реальный stock lifecycle

`CLevel` всегда создаёт свой `CHUDManager` после `CGameTaskManager`, затем
`g_player_hud` и ресурсы. HUD принадлежит конкретному Level, удаляется в его
деструкторе до task manager; при полностью завершённом уничтожении старого
Level старый `pUIGame` не сохраняется. Однако **в пределах того же Level**
обычный `CHUDManager::Load` либо вызывает `Game().createGameUI()`, либо
переиспользует существующий `pUIGame` через `SetClGame(&Game())`.
`OnConnected` устанавливает `b_online` и регистрирует stock UI в
`Device.seqFrame`; `OnUIReset` без проверки null вызывает
`HideShownDialogs`, `UnLoad`, `Load`, `OnConnected`. В самом
`CUIGameCustom::Load()` создаются stock ActorMenu, PDA и UIMain, а base
OnFrame/Render предполагают эти ресурсы. Даже `CUIPdaWnd::Init` может
создать UITaskWnd и вызвать singleton `CGameTaskManager`. Подготовленный
`game_cl_Single` subclass без контекста не должен попасть в stock путь
`net_start_client6` (`pHUD->Load/OnConnected`, затем `Game::OnConnected`).

## Узкий optional guard

Точный role выбирается один раз при штатном создании `pHUD`: проверяется
**уже созданный inert guest task manager** этого Level, не меню, пакет,
`Server==nullptr` или глобальная эвристика. Только тогда используется
дополнительный `CHUDManager(PreparedFrontendTag)`, который оставляет обычный
низкоуровневый CHUDTarget, но не Game UI. Immutable role хранится в самом
HUD; render/teardown не ищут роль через потенциально удаляемые глобальные
Level/manager. В обычной ветке сохраняется исходный конструктор и поведение
stock lifecycle.

В Prepared разрешены только `b_online=false` и `pUIGame==nullptr`. При этом
`GetGameUI()` возвращает nullptr, Load/OnConnected/OnDisconnected/OnUIReset,
OnFrame и render/active-item UI пути возвращаются **до** любого stock
Game/PDA/UI/scheduler вызова. Любой старый `pUIGame` или online flag в этой
роли намеренно fail-closed (abort), не переиспользуется и не превращается в
«допущенный» HUD. Это предотвращает случайное включение stock UI из
подготовленного Game/Level context; не реализует настоящий гостевой HUD.

## Прежде чем подключать реального игрового гостя

- Нужны actual native Game/actor/owner/transport admission и отдельный
  безопасный guest HUD lifecycle. Не менять эту immutable Prepared роль
  простым флагом или вызовом createGameUI. OV2 пока даёт exact Game clock
  после загрузки static scene; ранее Level factory не имеет этого receipt.
  Не превращать уже созданный stock actor-0 manager в prepared после факта:
  требуется явный pre-Level restrictive seed либо новый согласованный Level.
- Stock `CLevel::net_Stop` при существующем UI вызывает
  `CurrentGameUI()->GetPdaMenu().Reset()`; будущий минимальный guest UI без
  PDA не может использовать эту ветку без соответствующего role-aware
  teardown. Сначала снять UI/frame callbacks, очистить guest diary и
  **реальный current entity/view/control** перед уничтожением игрового
  актёра. Stock `CActor::net_Destroy` при current view==this обращается к
  `CurrentGameUI()->UIMainIngameWnd`. Prepared не имеет такого актёра; здесь
  не изменяется настоящий native actor destruction.
- Только host actor-0 реестр остаётся story journal. Гостевой UI использует
  read-only complete admitted host JournalReceiver с текущими epoch,
  profile/level/world generation, очищенный от pending/solo предыдущих
  снимков. Не создавать `CGameTask` для показа. Stock PDA actions, quest
  script bindings, AddGameTask/TransferInfo на гостевом актёре и retail Lua
  требуют явного participant context и реального независимого owner/backpack.
  Не подменять глобальный `Actor()`/`db.actor`.

## Проверка

- `prepared_guest_hud_policy`: до explicit role stock lifecycle безусловен
  (RED); теперь только Prepared offline/null suppress, три неверных
  online/UI сочетания refuse, все четыре обычных сочетания stock. C++17
  strict + C++20 UBSan portable.
- `tests/check_prepared_guest_hud_overlay.py --engine <pin> --mode pinned`:
  проверяет исходный pinned stock и composed optional source в temp,
  explicit immutable manager-derived роль, native ctor без UI, порядок
  guard до всех stock lifecycle/draw paths и сохранение стандартной ветки.
  Проверка действительного default patched source в `--mode default` и
  композиции поверх него выполняется без изменений исходного engine checkout.
- На pinned OpenXRay с composed optional task/HUD role поверх штатного
  overlay нативные `HUDManager.cpp` и `Level.cpp` с matched optional
  Actor/Game headers (C++20, Linux, `-g0`, последовательная компиляция)
  скомпилированы в отдельные объектные файлы. `nm -C` подтвердил
  `CLevel::OXRMP_PreparedGuestFrontend()` и ссылки из Level на оба
  конструктора HUD; в HUD определены tag-конструктор и offline guard.
  Это проверки source/signatures, без линковки полного matched full-kit,
  без живого рендера, допуска гостя или Windows/retail playtest.

## Нативная панель состояния удалённого участника (source-stage)

Режим `RemoteScene` использует отдельно созданные UI-элементы из установленного
оригинального `hud_states` (`maingame.xml` / `maingame_16.xml`): фон, красная
полоса здоровья, синяя полоса выносливости и штатное число патронов в текущем
магазине. Точный исходный XML и три текстурных алиаса проверяются по локальным
ресурсам, без распространения игровых текстур или создания stock Game UI.
Здоровье берётся из подтверждённого реально установленного собственного тела,
выносливость и патроны — из отдельной актуальной подписанной личной квитанции
инвентаря не старше 1,5 с. Ожидающее изменение или смена роли отзывает показ;
неизвестное состояние не считается нулём. Показ патронов скрыт, если предмет
не в руке. Панель не влияет на состояние или сетевые разрешения. Маркеры
группы сдвигаются выше панели, а штатный прицел, журнал и диалоги сохраняют
приоритет. При reset/выходе уничтожаются локальные UI-дети.

Ручная проверка Windows: для трёх гостей отдельно изменить здоровье,
выносливость, количество патронов и убрать предмет из руки; сравнить с
авторитетным состоянием хоста по каждому гостю. Проверить 4:3/16:9, открытие
диалога, КПК, прицела, смену уровня, UI reset и обрыв соединения. Другой
сталкер не должен менять чужую панель. При отсутствии точного оригинального
ресурса или актуальной личной квитанции панель не рисуется. Не считать
source-проверку подтверждением видимой игры.

### Оригинальная мини-карта удалённого гостя (source-stage)

Вместо отдельного нижнего кольца для доступной исходной карты `RemoteScene`
может рисовать штатный круглый `CUIMiniMap` с установленными оригинальными
рамкой, компасом, центром и часами из `zone_map.xml`. Он явно отмечен как
локальное отключённое от общего MapManager представление: оригинальный
`UpdateSpots()` и обычные сетевые отметки хоста в этом экземпляре не вызываются.
Положение центра и поворот берутся из текущего подтверждённого тела гостя и
его фактической камеры; время — из свежего совпадающего нативного GameClock,
координаты товарищей — из подписанных источников текущего личного участника.
Отметки и краткий список имён и расстояний не создают объектов или игровых
разрешений. При отсутствии оригинального XML/текстуры/валидных границ либо
при субуровневой секторной карте сохраняется прежний безопасный радар, а не
рисуется ошибочная карта. При открытии окна, потере owner frame, reset и выходе
представление скрывается/очищается. Требуется ручная проверка в оригинальных
Затоне, Юпитере и Припяти, с разным разрешением, поворотами, переходами,
поздним присоединением и потерей данных. Не полноценная замена КПК.
