#pragma once
#include "menu_text.hpp"
#include "remote_join_flow.hpp"
#include "remote_checkpoint_host.hpp"
namespace oxrmp::remote_join_menu {
#define OXRMP_REMOTE_TEXT(fn,r,e) inline const char* fn(bool ru){static constexpr auto msg=menu_text::russian(u##r);return ru?msg.data():e;}
OXRMP_REMOTE_TEXT(check_label,"Подключиться к хосту","Connect to host")
OXRMP_REMOTE_TEXT(paste_label,"Вставить приглашение","Paste invitation")
OXRMP_REMOTE_TEXT(copy_base,"Копир. код","Copy code")
OXRMP_REMOTE_TEXT(remember_label,"Сохранить профиль","Remember member")
OXRMP_REMOTE_TEXT(host_label,"Открыть кооператив до 4 игроков","Open co-op for up to 4 players")
OXRMP_REMOTE_TEXT(cancel_label,"Отменить проверку","Cancel preflight")
OXRMP_REMOTE_TEXT(cancel_join_label,"Отменить вход","Cancel join")
OXRMP_REMOTE_TEXT(cancel_setup_label,"Отменить открытие игры","Cancel host setup")
OXRMP_REMOTE_TEXT(cancel_resume_label,"Отменить переподключение","Cancel reconnect")
OXRMP_REMOTE_TEXT(close_session_label,"Закрыть кооператив","Close co-op session")
OXRMP_REMOTE_TEXT(confirm_close_label,"Подтвердить закрытие","Confirm close")
OXRMP_REMOTE_TEXT(close_hint,"Нажми ещё раз: все гости будут отключены.","Press again to close the session and disconnect all guests.")
OXRMP_REMOTE_TEXT(host_controls_hint,"Для каждого гостя нужен отдельный код приглашения.","Give each guest a separate invitation code.")
OXRMP_REMOTE_TEXT(open_map_label,"Открыть проверенную карту","Open verified map")
OXRMP_REMOTE_TEXT(open_map_short,"Открыть карту","Open map")
OXRMP_REMOTE_TEXT(saved_label,"Мой сохранённый профиль","My saved member")
OXRMP_REMOTE_TEXT(choose_saved_label,"Выбери свой сохранённый профиль.","Choose your saved member.")
OXRMP_REMOTE_TEXT(choose_saved_hint,"На этом ПК сохранены разные игроки. ID указан на кнопке.","This PC has different saved players. Match the ID on the button.")
OXRMP_REMOTE_TEXT(choose_saved_confirmed,"Проверяем выбранный профиль...","Authenticating the selected member...")
OXRMP_REMOTE_TEXT(map_renderer_needed,"Для входа нужен рендерер из той же сборки движка.","Joining requires the renderer from the matching engine build.")
OXRMP_REMOTE_TEXT(map_reserving,"Запрашиваем защищённую загрузку карты...","Requesting authenticated map loading...")
OXRMP_REMOTE_TEXT(map_queued,"Открываем карту. Ожидаем подтверждение персонажа.","Opening map; waiting for native character confirmation.")
OXRMP_REMOTE_TEXT(map_refused,"Не удалось открыть карту. Повтори проверку.","Map admission refused. Repeat preflight.")
OXRMP_REMOTE_TEXT(invite_empty,"Вставь код приглашения от хоста.","Paste the host invitation.")
OXRMP_REMOTE_TEXT(invite_valid,"Код принят локально.","Invitation entered locally.")
OXRMP_REMOTE_TEXT(invite_bad,"Нужно 96 символов кода приглашения.","Expected the 96-character invitation.")
OXRMP_REMOTE_TEXT(guest_hint,"Введи адрес и порт хоста. Нажми подключиться.","Enter the host address and port, then Connect.")
OXRMP_REMOTE_TEXT(guest_busy_hint,"Не закрывай меню до завершения входа.","Keep this menu open while joining.")
OXRMP_REMOTE_TEXT(guest_verified_hint,"Мир проверен. Нажми открыть карту.","World verified. Select Open map.")
OXRMP_REMOTE_TEXT(guest_retry_hint,"Проверь адрес, порт и открыта ли игра хоста.","Check the address, port and that the host room is open.")
OXRMP_REMOTE_TEXT(listener_endpoint,"Адрес открытой игры: ","Open game address: ")
OXRMP_REMOTE_TEXT(host_opening_hint,"Подготавливаем общую кампанию.","Preparing shared campaign.")
OXRMP_REMOTE_TEXT(connected_guests,"Подключено гостей: ","Connected guests: ")
OXRMP_REMOTE_TEXT(preparing_guests,"; входят: ","; joining: ")
OXRMP_REMOTE_TEXT(host_hint,"Укажи IP своего ПК и порт. На одном ПК: 127.0.0.1.","Use your PC's IP and port. Same PC: 127.0.0.1.")
OXRMP_REMOTE_TEXT(maps_waiting,"Карты: ","Maps: ")
OXRMP_REMOTE_TEXT(profiles_prepared,"; профили: ","; profiles: ")
OXRMP_REMOTE_TEXT(host_save_required,"Ожидаем общую точку. При необходимости сохрани игру.","Waiting for a shared checkpoint. Save the game if needed.")
OXRMP_REMOTE_TEXT(copied,"Код скопирован. Один отдельный код на игрока.","Code copied. One distinct invitation per player.")
OXRMP_REMOTE_TEXT(copy_failed,"Код ещё недоступен.","Invitation not available yet.")
OXRMP_REMOTE_TEXT(new_invitation,"Новое приглашение","New invitation")
OXRMP_REMOTE_TEXT(new_invitation_refused,"Нет свободной подтверждённой ячейки или операция ещё идёт.","No verified free slot, or a party operation is still pending.")

OXRMP_REMOTE_TEXT(remembered,"Профиль сохранён для этого хоста.","Member saved for this host.")
OXRMP_REMOTE_TEXT(remember_failed,"Профиль не сохранён. Проверь подтверждение.","Member not saved. Check the current proof.")
#undef OXRMP_REMOTE_TEXT
inline std::string copy_label(bool ru,unsigned n,unsigned count){return count?std::string(copy_base(ru))+" "+std::to_string(n+1)+"/"+std::to_string(count):std::string(copy_base(ru));}
inline const char* text(Result r,bool ru){
#define OXRMP_REMOTE_LINE(code,rus,en) case Result::code:{static constexpr auto msg=menu_text::russian(u##rus);return ru?msg.data():en;}
    switch(r){
    OXRMP_REMOTE_LINE(idle,"Готово к подключению.","Ready to connect.")
    OXRMP_REMOTE_LINE(off,"Проверка только в главном меню.","Preflight requires the cold title menu.")
    OXRMP_REMOTE_LINE(invalid_endpoint,"Нужен LAN или проверенный VPN IPv4 хоста и корректный порт.","Enter the host LAN or verified VPN IPv4 and a valid port.")
    OXRMP_REMOTE_LINE(invalid_invite,"Код приглашения неверный.","Invalid invitation.")
    OXRMP_REMOTE_LINE(connecting,"Проверяем локальный мир и связь...","Checking local world and connection...")
    OXRMP_REMOTE_LINE(authenticating,"Проверяем приглашение и подлинность хоста...","Authenticating the invitation and host...")
    OXRMP_REMOTE_LINE(checking_content,"Сравниваем установленные ресурсы карты...","Checking installed map resources...")
    OXRMP_REMOTE_LINE(transferring,"Получаем проверяемое сохранение хоста...","Receiving the verified host checkpoint...")
    OXRMP_REMOTE_LINE(staging,"Проверяем и сохраняем изолированный снимок...","Verifying and staging the private checkpoint...")
    OXRMP_REMOTE_LINE(verified_only,"Снимок проверен. Открой карту для входа.","Checkpoint verified. Open map; native role confirmation still pending.")
    OXRMP_REMOTE_LINE(offline,"Вход не удался. Проверь адрес и порт.","Join failed. Check the address and port.")
    OXRMP_REMOTE_LINE(changed,"Мир или подтверждение изменились.","World or authorization changed.")
    OXRMP_REMOTE_LINE(auth_failed,"Код или профиль не подтверждён. Выбери другой профиль или проверь код.","Invitation or saved profile not confirmed. Choose another profile or check the invitation.")
    OXRMP_REMOTE_LINE(content_mismatch,"Ресурсы карты или версии игры различаются.","Map resources or game versions differ.")
    OXRMP_REMOTE_LINE(transfer_failed,"Передача снимка не подтверждена.","Checkpoint transfer not confirmed.")
    OXRMP_REMOTE_LINE(import_failed,"Не удалось безопасно подготовить сохранение.","Could not stage checkpoint safely.")
    OXRMP_REMOTE_LINE(timeout,"Проверка прервана по времени.","Preflight timed out.")
    }
#undef OXRMP_REMOTE_LINE
    return "";
}
inline const char* text(HostState s,bool ru){
#define OXRMP_HOST_LINE(code,rus,en) case HostState::code:{static constexpr auto msg=menu_text::russian(u##rus);return ru?msg.data():en;}
    switch(s){
    OXRMP_HOST_LINE(off,"Проверка для команды не открыта.","Party preflight not open.")
    OXRMP_HOST_LINE(checking,"Проверяем сохранение и ресурсы хоста...","Checking host checkpoint and resources...")
    OXRMP_HOST_LINE(offering,"Игра открыта для подключения.","Game open for joining.")
    OXRMP_HOST_LINE(waiting_resume,"Ждём новое общее сохранение для переподключения.","Waiting for a new common checkpoint to reconnect.")
    OXRMP_HOST_LINE(refused,"Нет точного общего снимка или адрес недоступен.","No exact shared checkpoint or address unavailable.")
    }
#undef OXRMP_HOST_LINE
    return "";
}
}
