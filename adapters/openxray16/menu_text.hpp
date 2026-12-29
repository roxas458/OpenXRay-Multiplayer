#pragma once
// The retail Russian font reads Windows-1251 bytes. Keep readable UTF-16
// literals in UTF-8 BOM-marked source files so MSVC cannot interpret them
// using the machine's ANSI code page. Do not change upstream source charset.
#include <array>
#include <cstddef>
namespace oxrmp::menu_text {
constexpr bool russian_letter(char16_t c) noexcept {
    return (c>=0x410&&c<=0x44f)||c==0x401||c==0x451;
}
constexpr char russian_glyph(char16_t c) {
    if(c<128)return static_cast<char>(c);
    if(c>=0x410&&c<=0x44f)return static_cast<char>(0xc0+c-0x410);
    if(c==0x401)return static_cast<char>(0xa8);
    if(c==0x451)return static_cast<char>(0xb8);
    // Ordinary CP1251 punctuation in localized menus.
    switch(c){
    case 0x00ab:return static_cast<char>(0xab); // left guillemet
    case 0x00bb:return static_cast<char>(0xbb);
    case 0x2013:return static_cast<char>(0x96); // en dash
    case 0x2014:return static_cast<char>(0x97);
    case 0x2026:return static_cast<char>(0x85); // ellipsis
    case 0x2116:return static_cast<char>(0xb9); // number sign
    default:break;
    }
    // All callers initialize constexpr labels. A misdecoded or unsupported
    // source literal is now a compile-time error rather than rows of '?'.
    throw "OXRMP Russian menu literal must be UTF-8 BOM and use supported Cyrillic glyphs";
}
template<std::size_t N> constexpr std::array<char,N> russian(const char16_t (&s)[N]) {
    std::array<char,N> out{};bool has_russian=false;
    for(std::size_t i=0;i<N;++i) {
        has_russian=has_russian||russian_letter(s[i]);
        out[i]=russian_glyph(s[i]);
    }
    if(!has_russian)throw "OXRMP Russian menu literal contains no Cyrillic";
    return out;
}
inline const char* mode(bool ru,bool shared) {
    static constexpr auto f=russian(u"Режим: свободная игра"); static constexpr auto c=russian(u"Режим: общая кампания");
    return shared?(ru?c.data():"Mode: Shared Campaign"):(ru?f.data():"Mode: Free Play");
}
inline const char* title(bool ru) { static constexpr auto r=russian(u"Кооператив"); return ru?r.data():"Cooperative"; }
inline const char* coop_entry(bool ru,unsigned index) {
    static constexpr auto create=russian(u"Создать игру");
    static constexpr auto join=russian(u"Подключиться к игре");
    static constexpr auto resume=russian(u"Продолжить кампанию");
    static constexpr auto settings=russian(u"Настройки кооператива");
    static constexpr auto back=russian(u"Назад");
    switch(index){case 0:return ru?create.data():"Create game";
    case 1:return ru?join.data():"Join game";
    case 2:return ru?resume.data():"Continue campaign";
    case 3:return ru?settings.data():"Co-op settings";
    default:return ru?back.data():"Back";}
}
inline const char* select_save(bool ru){static constexpr auto r=russian(u"Выбрать сохранение");return ru?r.data():"Choose save";}
inline const char* apply_settings(bool ru){static constexpr auto r=russian(u"Сохранить настройки");return ru?r.data():"Save settings";}
inline const char* settings_saved(bool ru){static constexpr auto r=russian(u"Настройки сохранены для следующего подключения.");return ru?r.data():"Settings saved for the next connection.";}
inline const char* settings_failed(bool ru){static constexpr auto r=russian(u"Не удалось сохранить настройки. Проверь доступ к папке.");return ru?r.data():"Could not save settings. Check profile folder permissions.";}
inline const char* menu_keys(bool ru){static constexpr auto r=russian(u"Tab: адрес / порт / имя     |     Esc: назад");return ru?r.data():"Tab: address / port / nickname   |   Esc: back";}
inline const char* menu_network_hint(bool ru){static constexpr auto r=russian(u"На одном ПК: 127.0.0.1. Для других ПК: IP хоста.");return ru?r.data():"Same PC: 127.0.0.1. Other PCs: host LAN/VPN IP.";}
inline const char* menu_create_hint(bool ru){static constexpr auto r=russian(u"Начни игру, сохранись, открой кооператив в меню.");return ru?r.data():"Start the game, save, then open co-op in the menu.";}
inline const char* menu_join_hint(bool ru){static constexpr auto r=russian(u"Введи адрес и порт хоста. Код необязателен.");return ru?r.data():"Enter host address and port. Invitation is optional.";}
inline const char* menu_continue_hint(bool ru){static constexpr auto r=russian(u"Хост выбирает сохранение, гость подключается к нему.");return ru?r.data():"Host selects a save; guests reconnect to the host.";}
inline const char* campaign_settings_hint(bool ru){static constexpr auto r=russian(u"Настройки отряда: имя, адрес, порт и режим.");return ru?r.data():"Party settings: name, address, port and mode.";}
inline const char* subtitle(bool ru) { static constexpr auto r=russian(u"OXRMP  /  ЛОКАЛЬНАЯ СЕТЬ"); return ru?r.data():"OXRMP  /  PRIVATE NETWORK"; }
inline const char* ip(bool ru) { static constexpr auto r=russian(u"IPv4-адрес хоста"); return ru?r.data():"Host IPv4 address"; }
inline const char* port(bool ru) { static constexpr auto r=russian(u"Порт UDP"); return ru?r.data():"UDP port"; }
inline const char* localhost(bool ru) { static constexpr auto r=russian(u"Два окна на одном ПК: в обоих укажи 127.0.0.1."); return ru?r.data():"Two windows on one PC: use 127.0.0.1 in both."; }
inline const char* lan(bool ru) { static constexpr auto r=russian(u"Два ПК: в обоих окнах укажи локальный IP хоста."); return ru?r.data():"Two PCs: enter the host PC's LAN address on both."; }
inline const char* world(bool ru) { static constexpr auto r=russian(u"Затем продолжи или загрузи одну локацию в обоих окнах."); return ru?r.data():"Then resume, start or load the same level on both PCs."; }
inline const char* host(bool ru) { static constexpr auto r=russian(u"Создать игру"); return ru?r.data():"Host"; }
inline const char* client(bool ru) { static constexpr auto r=russian(u"Подключиться"); return ru?r.data():"Join"; }
inline const char* solo(bool ru) { static constexpr auto r=russian(u"Одиночная игра"); return ru?r.data():"Single player"; }
inline const char* back(bool ru) { static constexpr auto r=russian(u"Назад [Esc]"); return ru?r.data():"Back [Esc]"; }
inline const char* keys(bool ru) { static constexpr auto r=russian(u"Tab: адрес / порт / ник   |   F1: создать   F2: войти   F3: одному"); return ru?r.data():"Tab: address / port / name   |   F1: host   F2: join   F3: solo"; }
inline const char* bad_ip(bool ru) { static constexpr auto r=russian(u"Введи локальный IPv4-адрес или адрес 127.0.0.1."); return ru?r.data():"Enter a private LAN or loopback IPv4 address."; }
inline const char* bad_port(bool ru) { static constexpr auto r=russian(u"Введи номер порта UDP от 1 до 65535."); return ru?r.data():"Enter a UDP port from 1 to 65535."; }
inline const char* off(bool ru) { static constexpr auto r=russian(u"Одиночная игра: кооператив выключен."); return ru?r.data():"Single player: co-op is off."; }
inline const char* host_wait(bool ru) { static constexpr auto r=russian(u"Режим хоста выбран. Вернись в игру или загрузи локацию."); return ru?r.data():"Host selected. Return to the game or load a level."; }
inline const char* client_wait(bool ru) { static constexpr auto r=russian(u"Вход выбран. Вернись в игру или загрузи локацию."); return ru?r.data():"Join selected. Return to the game or load a level."; }
inline const char* connecting(bool ru) { static constexpr auto r=russian(u"Подключение к хосту..."); return ru?r.data():"Connecting to host..."; }
inline const char* listening(bool ru) { static constexpr auto r=russian(u"Хост запущен и ждёт игроков."); return ru?r.data():"Host is listening for players."; }
inline const char* connected(bool ru) { static constexpr auto r=russian(u"Соединение с хостом установлено."); return ru?r.data():"Connected to host."; }
inline const char* retrying(bool ru) { static constexpr auto r=russian(u"Нет связи. Проверь хост, адрес и порт. Повторяем попытку."); return ru?r.data():"Network unavailable. Check the host, address and port; retrying."; }
inline const char* rejected(bool ru) { static constexpr auto r=russian(u"Вход отклонён. Проверь версию и локацию и повтори вход."); return ru?r.data():"Session rejected. Match builds and level, then select Join again."; }
inline const char* local_load(bool ru) { static constexpr auto r=russian(u"Загружена личная игра. Для возврата выбери подключение."); return ru?r.data():"Local save loaded. Select Join to reconnect."; }
inline const char* failed(bool ru) { static constexpr auto r=russian(u"Ошибка сети. Проверь настройки и выбери режим ещё раз."); return ru?r.data():"Network stopped. Check settings, then select the role again."; }
inline const char* checkpoints_on(bool ru) { static constexpr auto r=russian(u"Копии при сохранении: вкл."); return ru?r.data():"Save with host: ON"; }
inline const char* checkpoints_off(bool ru) { static constexpr auto r=russian(u"Копии при сохранении: выкл."); return ru?r.data():"Save with host: OFF"; }
inline const char* nickname(bool ru) { static constexpr auto r=russian(u"Имя в отряде"); return ru?r.data():"Party nickname"; }
inline const char* apply_name(bool ru) { static constexpr auto r=russian(u"Сохранить имя"); return ru?r.data():"Save nickname"; }
inline const char* nick_hint(bool ru) { static constexpr auto r=russian(u"До 24 знаков. Пустое имя: P1, P2..."); return ru?r.data():"Up to 24 characters. Empty uses P1, P2..."; }
inline const char* nick_bad(bool ru) { static constexpr auto r=russian(u"Нужны буквы, цифры, пробел, дефис или _. Ники P1, P2... заняты."); return ru?r.data():"Use letters, digits, space, - or _. P1, P2... are reserved."; }
inline const char* nick_saved(bool ru) { static constexpr auto r=russian(u"Имя сохранено. Вернись в игру, чтобы отряд увидел изменение."); return ru?r.data():"Nickname saved. Resume the game to update your party."; }
inline const char* nick_failed(bool ru) { static constexpr auto r=russian(u"Не удалось сохранить имя в профиле. Проверь доступ к папке."); return ru?r.data():"Could not save your nickname. Check profile folder permissions."; }
inline const char* latency(bool ru,bool host) {
    static constexpr auto r=russian(u"Пинг / разброс (мс): ");
    static constexpr auto h=russian(u"Макс. пинг / разброс (мс): ");
    return host?(ru?h.data():"Max RTT / jitter (ms): "):(ru?r.data():"RTT / jitter (ms): ");
}
}
