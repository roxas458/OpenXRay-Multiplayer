# Native guest: исключение stock storyline callback до реального допуска

**Дополнительная optional matched защита `--prepared-guest-game-context`.**
Стандартный overlay/Free Play/хост actor-0 остаются в исходном stock пути.
Здесь нет активации игрового гостя или реализации общего retail квеста.
Роль не устанавливается существующим wire Ready, pending OJ/NPSB, detached
CSE, Prepared Actor/Game/Body/World. В runtime пока НЕТ вызова `claim`.

## Что точно делает pinned stock

- `CActor::TransferInfo` унаследован из `CInventoryOwner::TransferInfo`.
  Он посылает `GE_INFO_TRANSFER`, загружает info portion и локально вызывает
  виртуальный `OnReceiveInfo`/`OnDisableInfo`. `CInventoryOwner::OnEvent`
  также приводит туда. `CInventoryOwner::OnReceiveInfo` пишет KNOWN_INFO
  registry конкретного owner, после чего выполняет `CInfoPortion::RunScriptActions`
  (произвольный Lua) и дополнительные DisableInfos. `CActor::OnReceiveInfo`
  сначала вызывает этот base, затем добавляет encyclopedia/tasks, запускает
  `eInventoryInfo` callback и обновляет TalkMenu. `CActor::AddGameTask` вызывает
  общий `Level().GameTaskManager().GiveGameTaskToActor`, игнорируя `this` для
  выбора владельца задачи. `OnDisableInfo` запускает отдельный callback.
  Поэтому поставить check только перед AddGameTask **недостаточно**.
- `CScriptGameObject::{GetGameTaskState,SetGameTaskState,GiveTaskToActor,
  GetTask,SetActiveTask,IsActiveTask}` напрямую используют singleton Level
  manager вне зависимости от `object()`. `GetTask` возвращает mutable
  `CGameTask*`. `GiveInfoPortion`/`DisableInfoPortion` возвращают true после
  void transfer, поэтому отказ нужно сообщить до вызова. `ClearGameNews`
  игнорирует receiver и вызывает `Actor()->ClearGameNews` напрямую.
- `CActor::ActorUse` может вызвать generic `CGameObject::use(this)` **до**
  talk. `RunTalkDialog` зовёт `OfferTalk` и StartTalk. Обе ветки
  `CDialogScriptHelper::Precondition`/`Action` и `GetScriptText` могут
  выполнить произвольный Lua; `CheckInfo`/`TransferInfo` используют global
  `Actor()` независимо от говорящего. Проверять обоих speakers, не только
  первого. Другие пути (например отдельный dynamic script_text в
  `CPhraseDialog::GetPhraseText`, direct CGameTask/Objectives, любые retail
  scripts с `db.actor`, global Lua functions) этим НЕ превращены в безопасный
  participant dispatcher. Нельзя запускать оригинальные guest scripts или
  выдавать им canonical mutable task pointers: обходить stock callback
  нужно до входа через проверенные typed host-owned interactions.

## Явная роль и точные native факты

`guest_story::Book` отделяет один текущий confirmed guest role от обычного
stock execution (пока one-owner контракт, не 7 одновременных native actors).
`Scope` содержит exact campaign binding/host story-player, world GUID и
manifest/location, odd generation, session, peer, native actor/client,
различные живые scene/actor/owner/admission lifetime marks. Типизированный
native `claim` в `actor_communication.cpp` проверяет через саму текущую
native регистрацию, а не для произвольного id или указателя из сети:

- actual `Level().Objects.net_Find(id)` — готовый независимый CActor, id !=0,
  тот же actor/CGameObject/CInventoryOwner, exact собственный CInventory с
  `GetOwner()==owner`, текущий Level/location;
- local guest frontend: нет native Server/ALife, exact `g_actor` и current
  control/view, real Game local_player + `GameID` + client ID + players map;
- host participant: native actor0 остаётся локальной story/control записью,
  game graph/ALife world совпадают; actual `xrServer::ID_to_entity` guest
  CSE_ALifeCreatureActor с отдельным connected native client/owner и его
  обратным registry lookup; НЕ actor0 и НЕ ALife simulation story object;
- отдельно будущий trusted gameplay owner синхронно доказывает текущую
  настоящую admission lease, exact campaign/session/world/member перед и
  после native проверки. В frontend no-ALife реальные spawn/graph GUID
  приходят только с этим verified native admission proof. Никакой новый
  wire Ready не является таким доказательством.

Scope существует **только** при действительном claim; не выводится по
одному ID, g_actor, detached role, потере Server или признаку меню. Local
frontend role закрывает все проверенные stock storyline entrypoints, в том
числе NPC receiver, поскольку там нет canonical actor0. Host participant
role блокирует точный guest object/info owner, а обычные host story/NPC
вызовы сохраняет. Явный синхронный participant-context дополнительно
закрывает singleton APIs даже если receiver подменён на host/NPC; этот
контекст НЕ разрешение запускать скрипты. Foreign-thread checked entry
с активной ролью отвергается. При отзыве lease guest остаётся quarantined,
не превращается в stock actor: release только после смерти его lifetime
mark, удаления из CObjectList и очистки current view/control/g_actor или
проверенного завершения старой сцены. Новый ticket не сохраняет старую
authority. Настоящий admission owner обязан исключать pre-registration
spawn callbacks и закрыть role после безопасного native teardown.

## Что изменяет optional overlay

Ранние checks до NET_Packet, info registry, Lua, AddGameTask, guest generic
Use и talk/phrase callbacks; script info/task APIs возвращают отказ/пустой
результат (оба HasInfo и DontHasInfo false при отказе, а не fake absence).
Обычная stock host manager/dirty journal observation не меняется.

**Особенность `give_task`:** обе Lua регистрации имеют luabind `adopt<2>`;
`adopt_pointer::to_cpp` вызывает `object_rep::release()` до C++ функции.
Наивный return после конвертера теряет custody; удаление adopted указателя
может оставить Lua с dangling weak alias. В optional обе регистрации
используют `GuardedAdopt2`: при явной role проверка receiver и контекста
проходит ДО stock `adopt_pointer::to_cpp`; отказ — Lua error без передачи
владения. При отсутствии role используется точная базовая конверсия, как
раньше. C++ direct guard после неё не удаляет pointer и не заявляет grant.

## Доказательства

- `guest_story_scope_contract` C++17 strict + C++20 UBSan — stock role-off,
  actor0/owner/manifest/lease mismatch, explicit guest/context, чужой поток,
  stale lease не освобождает роль без actual actor retirement и witness,
  повторный ticket запрещён.
- Lightweight actual pinned `xrLuabind.so` + `xrLuaJIT.so` test
  `guest_story_adopt.cpp` проверяет обе реальные overload conversion paths
  на fixture Task/Receiver. Отклонённый вызов не relinquish Lua ownership,
  exact Lua task остаётся валиден/id читается, повтор accepted передаёт
  владение один раз, отказ с последующим GC освобождает один раз; stock
  role-off прежний. RED bypass проверки вызывает ошибку именно на ожидании
  запрета adopted guest task. Это тест настоящего luabind converter, НЕ
  retail CGameTask/quest execution.
- `check_guest_story_role.py` на оригинальном exact pin проверяет guards
  перед stock side effects, обе bindings, отсутствие активного claim caller,
  сохранение default patch. Все 14 валидных сочетаний default/optional
  `patch_openxray --check` прошли на чистом e973013 pin. **Новые stock TUs,
  полный matched link, реальный host/guest CActor и Windows playtest в этой
  задаче не компилировались/не запускались**. Не считать контракт доказанием
  полного sync оригинальных CoP заданий.
