# Свидетель реального stock exclusive arrival writer (без включения переноса)

**Актуализация:** точный маршрутный provider для явно выбранного приватного
наблюдателя подключён в исходном коде и описан в private-route-integration-ru.md.
Нативная сборка/реальный CoP-тест этого подключения пока не подтверждены.
Ниже — описание предыдущего исследовательского контракта/наблюдения.

Это следующий **наблюдательный** нативный шаг к переносу частной группы.
Не публикует новый снимок входа, не запечатывает личный checkpoint при переходе,
не изменяет Ready-состав, квест, инвентарь или результат штатного перехода.
Используется только в текущем явно выбранном host-only drop-in режиме
`-HostObserverWalk -PrivateInventory first|returning` без готовых сетевых гостей.

- В `begin_native_route` после существующей проверки локального выхода и
  **до** pre-change Lua/переноса CSE фиксируется реальный story actor 0,
  его stock server/local owner и ALife registry, исходная сцена, world/session/
  generation, проверенная уже помеченная кампания, точный changer/nonce/tx.
  Обычная привязка stock task manager должна совпадать с действительным
  actor-0 task registry (или оба отсутствуют). Читаются только точные native
  task/objective identities, IDs, фазы, активный objective и времена; никакой
  сетевой журнал HUD не используется как доказательство или публикация.
- `CALifeUpdateManager::change_level` штатно временно помещает story CSE на
  целевой graph/node/pose. Перед единственным `oxrmp_checkpoint` проверяется
  тот же владелец, тот же авторизованный локальный маршрут/slot и точные
  временные нативные поля CSE, без holder или отдельного гостевого CSE.
  `arrival_writer_scope` в реальном `CALifeStorageManager::oxrmp_write`
  перед штатной сериализацией включает уже существующий same-writer
  `save_world_witness::Writer`, теперь для целевого graph/story actor, а не
  живой исходной карты. Оригинальный `CGameTaskRegistry` сериализуется ровно
  один раз; его реальный диапазон байтов и object-roster digest входят в proof.
- Перед компрессией читаются **только** ограниченные поля фактического
  v128 `Spawn_Write` точного stock actor ID/section/ASPLAYER: position/angle,
  наследуемые `CSE_ALifeObject::STATE_Write` graph/node. Отдельно проверяется
  native creature UPDATE: после `Spawn_Read` он снова задаёт position, а
  штатный переход выставляет `o_torso.yaw/pitch/roll`. Прежние координаты в
  UPDATE при верном SPAWN не доказывают целевой сохранённый actor. Никакого
  чтения произвольных сериализованных объектов/скриптов или восстановления
  CSE из чужого файла. Проверяются точная stock lineage, GUID spawn, actual
  same-writer roster/journal witness и native owner/quest phases на границах.
- После настоящего успешного exclusive write, no-overwrite publication и
  проверки stock-файла сверяются exact header/compressed bytes и создаётся
  одна immutable native image. Сразу после возврата `oxrmp_checkpoint`,
  **до** восстановления исходных полей CSE, итоговый свидетель подтверждается
  только если native result успешен, те же actor/server/scene/task roots и
  фазы остались неизменны, временный destination CSE всё ещё соответствует
  маршруту, и точный локальный exclusive файл не изменился после записи.
  Если stock before/after-save callback меняет эти факты, результат
  не считается доказанным. Эти отказы **не меняют** старый игровой путь.
  Успешная запись сейчас только логирует target/graph/node/receipt/journal
  digest (`no private carry`), освобождает большую image и не переживает
  stock teardown. В этом exact callback будущий provider сможет проверять
  свою замороженную группу до авторизации необратимого перехода.

`ctest -R native_arrival_writer_contract` проверяет ограниченный парсер
пиннутой раскладки на синтетических stock writer bytes, тот же writer/owner,
phase continuity, ASPLAYER, несовпадение graph и независимой UPDATE position,
ошибочные compressed bytes, рекурсивную запись и изменённый native owner.
Скрипт `patch_openxray.py --check` также явно проверяет порядок insertion
hooks относительно stock compression, exclusive publish и восстановления
исходного story CSE. Это source/portable проверка, не native compile, не
запуск GOG CoP и не доказательство переноса трёх настоящих игроков.

Следующий этап — точный freeze/abort реального private provider, связывающий
этот фактический arrival proof с `personal_route_carry::Gate` и полным
составом. Только после этого его отказ должен влиять на stock `change_level`,
а продолжение новой сцены — подтверждаться фактически прочитанными байтами,
проверенным loaded actor/graph и новой живой owner-сессией. Сейчас такой
интеграции нет, и обычные игровые действия/переходы не объявлены исправленными.
