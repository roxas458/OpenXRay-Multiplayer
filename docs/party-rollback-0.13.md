# Общая контрольная точка (экспериментальный Shared Campaign, протокол 16)

Включите режим **Shared Campaign** у хоста и всех клиентов, загрузите одну локацию,
дождитесь подключения и сохранитесь **через меню игры у хоста**. Не убивайте
персонажа, пока в уведомлении не появится «Общее сохранение подтверждено всеми
игроками». Режим Free Play не включает командный откат.

- В обычном файле остаётся исходное сохранение хоста. В отдельный неизменяемый
  слот хоста копируются его проверенные сжатые байты. Каждый клиент штатно
  записывает собственный слот CoP в свой каталог сохранений. Это **не** пересылка
  одного файла всем: инвентари и персонажи локальны. Протокол передаёт только
  идентификаторы поколения/локации/состава и персональные квитанции.
- Для одного ПК используйте две копии игры с отдельными профилями и настройками.
  Имена файлов также различают участников. Закрытый каталог, заполнение диска,
  конфликт имени и отключённые локальные контрольные точки означают отказ.
- Если не удалась замена ранее подтверждённой точки, хост запрашивает новые
  квитанции предыдущей точки у **того же состава**. Каждый сверяет её точный
  файл. Только после всех свежих квитанций точку можно снова использовать;
  если прежний слот тоже утрачен, нужно новое сохранение хоста.
- После смерти живого участника хост отсчитывает три секунды. Перед загрузкой
  каждый процесс сверяет свой файл побайтно с локально запечатанным образом.
  Хост ждёт всех, включая себя. Ранний выход, изменение состава или локации и
  отсутствие файла не должны считаться успешной загрузкой.
- После решения хоста каждый вызывает обычный Game:QuickLoad для **своего**
  локально вычисленного слота. После проверки файла движок читает
  закреплённые байты, а не заново открытый произвольный путь. Квитанция отправляется
  только после возврата штатного restart_simulator, подтверждённой загрузки
  ALife и появления живого персонажа. Очередь событий не является квитанцией.
- Согласованный переход на другую локацию снимает подтверждение точки до
  нового сохранения. Переход не запускается во время отката и наоборот:
  движок не должен одновременно исполнять смену уровня и QuickLoad.
- При частичном откате (например, отключение после разрешения загрузки) нет
  распределённой гарантии атомарности. Используйте свой слот, указанный в
  журнале OXRMP, затем переподключитесь к тому же миру; хост снова сохраняет
  игру, чтобы подтвердить новую общую точку. После смены состава, неудачной
  повторной проверки прежней точки, перезапуска процесса или перехода на другую локацию нужно
  заново подтвердить сохранение. Файлы старых слотов автоматически не удаляются.
  Удаляйте лишние только при закрытой игре, сохранив резервные копии.

Ограничение: проверены отдельные сценарии протокола и файлового слоя; это
не заменяет проверку штатного CoP 1.6.02 с двумя запущенными играми Windows.

### Authenticated native launcherless party

The actual canonical common stock writer retains its exact immutable image,
proof and complete independently approved personal group for recovery.
A genuinely first shared campaign can arm this same writer only after the
actual joined native cohort has created the complete first group and an
actual prior positive managed-body lifetime is observed; an ordinary
invitation, pose packet, or unconfirmed HP is insufficient. Every later
common writer arms its exact sealed group once. An original host
positive-to-dead edge or the locally observed death edge of any exact
enrolled native guest consumes this one-use authorization; absence of other
enrolled members is not a veto, and every saved private row is retained.
No manual-load vote or per-guest stock save is used for automatic death
rollback. The owner frame retires all old native bodies, confirms the exact
bytes and group, and schedules the existing exclusive pinned stock
QuickLoad. A verified replacement native actor/reader and complete group
are required before the new common writer and authenticated rejoin. A
failed inverse, mismatching group, missing stock reader or uncertain
native effect does not fabricate a death, restore or Ready result.
The launcherless common writer no longer starts the separate legacy Ready
peer's per-client-save quorum. Windows fixture cases are added but still
require an explicit manual compile and real paired campaign test.
