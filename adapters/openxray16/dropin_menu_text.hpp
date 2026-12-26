#pragma once
#include "dropin_menu_flow.hpp"
#include "menu_text.hpp"
namespace oxrmp::dropin_menu {
inline const char* probe_label(bool ru){static constexpr auto r=menu_text::russian(u"Проверить хост [F2]");return ru?r.data():"Check host [F2]";}
inline const char* probe_keys(bool ru){static constexpr auto r=menu_text::russian(u"F2 / F4: проверить хост   |   Esc: назад");return ru?r.data():"F2 / F4: check host   |   Esc: back";}
inline const char* load_label(bool ru){static constexpr auto r=menu_text::russian(u"Загрузить мир");return ru?r.data():"Load host world";}
inline const char* control_label(bool ru){static constexpr auto r=menu_text::russian(u"Управление телом (тест)");return ru?r.data():"Control private body (test)";}
inline const char* managed_join_label(bool ru){static constexpr auto r=menu_text::russian(u"Подключиться (тестовый кооп)");return ru?r.data():"Join managed co-op (test)";}
inline const char* managed_join_hint(bool supported,bool ru){
    static constexpr auto yes=menu_text::russian(u"Профиль привязывается после проверки мира. Esc: выход.");
    static constexpr auto no=menu_text::russian(u"Нужен совпадающий тестовый рендерер управления.");
    return supported?(ru?yes.data():"Local profile pairs after world verification. Esc: leave."):
        (ru?no.data():"Control requires the matching experimental renderer.");
}
inline const char* managed_restart_hint(bool ru){
    static constexpr auto r=menu_text::russian(u"Хост перезапущен? F2: проверить, затем Подключиться.");
    return ru?r.data():"Host restarted? F2: check, then Join managed co-op.";
}
inline const char* renderer_unavailable(bool ru){
    static constexpr auto r=menu_text::russian(u"Совместимый рендерер управления недоступен.");
    return ru?r.data():"Matching control renderer unavailable.";
}
inline const char* managed_join_refused(bool ru){
    static constexpr auto r=menu_text::russian(u"Профиль или общая точка не подтверждены. Проверь хост.");
    return ru?r.data():"Profile or common checkpoint not verified. Check host again.";
}
inline const char* control_hint(bool supported,bool ru){
    static constexpr auto yes=menu_text::russian(u"Тест движения у хоста. WASD, мышь; Esc: выход.");
    static constexpr auto no=menu_text::russian(u"Нужен совпадающий тестовый рендерер управления.");
    return supported?(ru?yes.data():"Host-controlled private body test. WASD, mouse; Esc to leave."):
        (ru?no.data():"Control requires the matching experimental renderer.");
}
inline const char* control_result(bool frames,bool ru){
    static constexpr auto yes=menu_text::russian(u"Тест тела завершён. Игрок в кампанию не входил.");
    static constexpr auto no=menu_text::russian(u"Нет подтверждённого тела от хоста. Повтори проверку.");
    return frames?(ru?yes.data():"Private body test ended. No player joined."):
        (ru?no.data():"No verified host body. Check host and opt-in again.");
}
inline const char* spectator_label(bool ru){static constexpr auto r=menu_text::russian(u"Камера хоста (наблюдение)");return ru?r.data():"Watch host camera";}
inline const char* spectator_hint(bool supported,bool ru){
    static constexpr auto yes=menu_text::russian(u"Наблюдение без участия в игре. Esc: вернуться в меню.");
    static constexpr auto no=menu_text::russian(u"Наблюдение требует совпадающий тестовый рендерер.");
    return supported?(ru?yes.data():"Read-only viewing. Esc: return to menu."):(ru?no.data():"Viewing requires the matching experimental renderer.");
}
inline const char* spectator_result(bool frames,bool ru){
    static constexpr auto yes=menu_text::russian(u"Наблюдение завершено. Игрок в кампанию не входил.");
    static constexpr auto no=menu_text::russian(u"Нет подтверждённой камеры хоста. Повтори проверку.");
    return frames?(ru?yes.data():"Viewing ended. No player joined."):(ru?no.data():"No verified host camera. Check the host again.");
}
inline const char* surface_label(bool ru){static constexpr auto r=menu_text::russian(u"Проверить загрузку карты");return ru?r.data():"Check map loading";}
inline const char* surface_hint(bool ru){static constexpr auto r=menu_text::russian(u"Проверка загрузит карту и вернёт в меню, без входа в игру.");return ru?r.data():"Loads local map resources and returns to the menu. Does not join.";}
inline const char* surface_result(bool ok,bool ru){
    static constexpr auto yes=menu_text::russian(u"Карта загружена и выгружена. Игрок в кампанию не входил.");
    static constexpr auto no=menu_text::russian(u"Загрузка карты не подтверждена. Повтори проверку хоста.");
    return ok?(ru?yes.data():"Map loaded and unloaded. No player joined."):(ru?no.data():"Map check did not complete. Check the host again.");
}
inline const char* disabled_reason(bool ru){
    static constexpr auto r=menu_text::russian(u"Загрузка мира закрыта: рюкзак гостя пока нельзя отделить от рюкзака хоста.");
    return ru?r.data():"World load is disabled: a guest cannot yet keep a separate inventory.";
}
inline const char* message(Result result,bool ru){
#define OXRMP_MENU_LINE(code,russian_text,english) case Result::code:{static constexpr auto r=menu_text::russian(u##russian_text);return ru?r.data():english;}
    switch(result){
    OXRMP_MENU_LINE(idle,"Проверка хоста не подключает игрока.","Checking the host does not join the game.")
    OXRMP_MENU_LINE(off,"Локальная проверка не включена.","Local preflight is not enabled.")
    OXRMP_MENU_LINE(front_only,"Открой главное меню до загрузки уровня.","Open the main menu before loading a level.")
    OXRMP_MENU_LINE(shared_only,"Выбери режим общей кампании.","Select Shared Campaign mode first.")
    OXRMP_MENU_LINE(guest_only,"Запусти проверку в клиентской копии игры.","Use the client instance to check the host.")
    OXRMP_MENU_LINE(loopback_only,"Для проверки на одном ПК нужен адрес 127.0.0.1.","Same-PC preflight requires 127.0.0.1.")
    OXRMP_MENU_LINE(bad_port,"Укажи корректный порт хоста.","Enter the host's valid UDP port.")
    OXRMP_MENU_LINE(no_candidate,"Нет описания сохранения. Хосту нужно сохранить игру.","No local export found. Save the game on the host first.")
    OXRMP_MENU_LINE(connecting,"Ожидание предложения от хоста...","Waiting for a live offer from the host...")
    OXRMP_MENU_LINE(receiving,"Принимаем снимок уровня от хоста...","Receiving the host's level snapshot...")
    OXRMP_MENU_LINE(checking_file,"Сверяем экспорт хоста. Файлы клиента не меняются.","Checking the host export. Client files are unchanged.")
    OXRMP_MENU_LINE(offline,"Хост недоступен. Проверь порт и версию сборки.","Host unavailable. Check port and build.")
    OXRMP_MENU_LINE(changed,"Хост сменил снимок. Повтори проверку.","Host offer changed. Check again.")
    OXRMP_MENU_LINE(file_busy,"Предыдущая проверка ещё читает файл. Повтори позже.","Previous file check is finishing. Try again.")
    OXRMP_MENU_LINE(bad_package,"Файл не совпадает с текущим снимком хоста.","Local export does not match the live host offer.")
    OXRMP_MENU_LINE(timeout,"Хост не подтвердил снимок вовремя. Повтори проверку.","Host snapshot timed out. Check again.")
    OXRMP_MENU_LINE(verified_locked,"Последняя проверка: снимок и файл совпали. Карта: ","Last check: snapshot and file matched. Map: ")
    }
#undef OXRMP_MENU_LINE
    return "";
}
}
