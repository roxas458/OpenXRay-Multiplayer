#pragma once
#include "managed_action_panel.hpp"
#include "observer_action_display.hpp"
namespace oxrmp::managed_action_display {
inline void draw(const static_surface::ManagedActionPanel& panel,CGameFont* font){
    namespace na=native_guest_action;
    const auto& view=panel.view();if(!font||!view||Device.dwWidth<320||Device.dwHeight<240)return;
    const bool ru=observer_action_display::russian(),multi=font->IsMultibyte();
    const auto old=font->GetColor();font->SetColor(0xffe6d9ba);
    auto line=[&](std::string value,float y){const auto bytes=journal_view::font_bytes(value,multi,ru);font->Out(20,y,"%s",bytes.c_str());};
    std::string text;
    if(view->status==na::Status::waiting)text=journal_view::tr(ru,"Medkit action: waiting for host",u8"Аптечка: ожидание ответа хоста");
    else if(view->status==na::Status::recovery)text=journal_view::tr(ru,"Medkit action unresolved; do not repeat",u8"Действие не подтверждено; не повторяйте");
    else if(view->status==na::Status::denied||view->status==na::Status::stale)text=journal_view::tr(ru,"Medkit action refused",u8"Действие с аптечкой отклонено");
    else if(view->status==na::Status::applied)text=panel.last()==na::Verb::drop_medkit?
        journal_view::tr(ru,"Medkit dropped",u8"Аптечка выброшена"):panel.last()==na::Verb::pickup_medkit?
        journal_view::tr(ru,"Medkit picked up",u8"Аптечка подобрана"):journal_view::tr(ru,"Medkit used",u8"Аптечка использована");
    else text=journal_view::tr(ru,"Personal inventory",u8"Личный инвентарь");
    if(view->inventory_known)text+=" | "+std::to_string(view->medkits)+journal_view::tr(ru," medkits (last receipt)",u8" аптечек (ответ хоста)");
    line(std::move(text),115.f);
    std::string help;
    if(view->capabilities&na::use_medkit_cap)help=journal_view::tr(ru,"H: use medkit",u8"H: использовать аптечку");
    if(view->capabilities&na::drop_medkit_cap){if(!help.empty())help+=" | ";help+=journal_view::tr(ru,"G: drop medkit",u8"G: выбросить аптечку");}
    if(view->capabilities&na::pickup_medkit_cap){if(!help.empty())help+=" | ";help+=journal_view::tr(ru,"F: pick up nearby medkit",u8"F: подобрать аптечку рядом");}
    if(!help.empty())line(std::move(help),115.f+std::max(14.f,font->CurrentHeight_()+3.f));
    font->SetColor(old);
}
}
