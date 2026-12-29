#pragma once
#include "menu_text.hpp"
#include <cstdint>
#include <string>
#include <string_view>

namespace oxrmp::remote_ip_menu {
// This short displayed value is a comparison fingerprint, NOT a secret
// invitation or proof of the guest's identity. No input/paste of this code.
#define OXRMP_IP_TEXT(fn,r,e) inline const char* fn(bool ru){static constexpr auto msg=menu_text::russian(u##r);return ru?msg.data():e;}
OXRMP_IP_TEXT(optional_invite,"Можно войти по IP. Код приглашения необязателен.","Join by IP. An invitation is optional.")
OXRMP_IP_TEXT(clear_invite,"Убрать код","Clear invitation")
OXRMP_IP_TEXT(connect_ip,"Запросить вход по IP","Request IP join")
OXRMP_IP_TEXT(connect_invite,"Войти по приглашению","Join with invitation")
OXRMP_IP_TEXT(no_secret_entry,"Если хост попросит, сверьте код. Вводить его не нужно.","If the host asks, compare the code. No entry needed.")
OXRMP_IP_TEXT(confirm_on,"Подтверждать подключения: Да","Confirm joins: Yes")
OXRMP_IP_TEXT(confirm_off,"Подтверждать подключения: Нет","Confirm joins: No")
OXRMP_IP_TEXT(arm_auto,"Разрешить вход без подтверждения?","Allow joins without confirmation?")
OXRMP_IP_TEXT(auto_warning,"Без подтверждения вход разрешён всем в доверенной LAN/VPN. Нажми ещё раз.","Only use this on a trusted LAN/VPN. Anyone on it may request admission. Press again.")
OXRMP_IP_TEXT(auto_on,"Автовход в доверенной LAN/VPN включён.","Trusted LAN/VPN automatic admission enabled.")
OXRMP_IP_TEXT(auto_off,"Для новых гостей снова нужно подтверждение.","New guests require confirmation again.")
OXRMP_IP_TEXT(auto_failed,"Режим не изменён: проверь текущую сессию.","Mode unchanged. Check the current host session.")
OXRMP_IP_TEXT(automatic_slots,"Автовход, мест гостей зарезервировано: ","Automatic admission, reserved guest slots: ")
OXRMP_IP_TEXT(waiting,"Ожидаем подтверждение хоста...","Waiting for host approval...")
OXRMP_IP_TEXT(request_sent,"Запрос входа по IP отправляется...","Requesting IP admission...")
OXRMP_IP_TEXT(code_prefix,"Код сверки: ","Compare code: ")
OXRMP_IP_TEXT(accept,"Подтвердить гостя","Approve guest")
OXRMP_IP_TEXT(decline,"Отклонить","Decline")
OXRMP_IP_TEXT(unknown,"Непроверенный запрос ","Unverified request ")
OXRMP_IP_TEXT(host_hint,"Гость может запросить вход по IP или получить приглашение.","Guests can request IP admission or use an invitation.")
OXRMP_IP_TEXT(compare,"Сверь код с гостем, затем подтверди запрос.","Compare the code with your guest, then approve.")
OXRMP_IP_TEXT(stale,"Запрос изменился или истёк. Проверь новый запрос.","Request changed or expired. Check the current request.")
OXRMP_IP_TEXT(approved,"Запрос подтверждён. Идёт проверка входа.","Request approved. Authentication still in progress.")
OXRMP_IP_TEXT(declined,"Запрос отклонён.","Request declined.")
OXRMP_IP_TEXT(approval_failed,"Запрос не принят: нет свободной ячейки или он истёк.","Request not accepted: capacity unavailable or request expired.")
OXRMP_IP_TEXT(join_failed,"Запрос не подтверждён. Проверь хост и свободную ячейку.","IP join not confirmed. Check host and guest capacity.")
OXRMP_IP_TEXT(join_timeout,"Время ожидания истекло. Отправь новый запрос.","Admission wait expired. Send another request.")
OXRMP_IP_TEXT(assigned_slots,"Зарезервировано мест гостей: ","Reserved guest slots: ")
#undef OXRMP_IP_TEXT
inline bool fingerprint(std::string_view code)noexcept{
    if(code.size()!=16)return false;
    for(char c:code)if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')))return false;
    return true;
}
inline std::string display_code(std::string_view code){
    if(!fingerprint(code))return {};
    std::string out;out.reserve(19);for(std::size_t n=0;n<code.size();++n){if(n&&n%4==0)out+=' ';out+=code[n];}return out;
}
inline bool ipv4_label(std::string_view address)noexcept{
    if(address.size()<7||address.size()>15)return false;
    unsigned parts=0,digits=0,value=0;
    for(char c:address){
        if(c=='.'){if(!digits||value>255||++parts>3)return false;digits=value=0;continue;}
        if(c<'0'||c>'9'||++digits>3)return false;
        value=value*10+unsigned(c-'0');
    }
    return parts==3&&digits&&value<=255;
}
struct Presented {
    std::uint64_t id{};std::string address,code;
    bool valid()const noexcept{return id&&ipv4_label(address)&&fingerprint(code);}
    bool operator==(const Presented& other)const noexcept{return id==other.id&&address==other.address&&code==other.code;}
};
inline std::string host_line(bool ru,const Presented& row,unsigned count){
    if(!row.valid()||!count)return {};
    return std::string(unknown(ru))+"("+std::to_string(count)+")  IP: "+row.address+"\n"+code_prefix(ru)+display_code(row.code);
}
}
