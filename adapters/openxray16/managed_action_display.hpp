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
    if(view->status==na::Status::waiting)text=journal_view::tr(ru,"Supply action: waiting for host",u8"Предмет: ожидание ответа хоста");
    else if(view->status==na::Status::recovery)text=journal_view::tr(ru,"Supply action unresolved; do not repeat",u8"Действие не подтверждено; не повторяйте");
    else if(view->status==na::Status::denied||view->status==na::Status::stale)text=journal_view::tr(ru,"Supply action refused",u8"Действие с предметом отклонено");
    else if(view->status==na::Status::applied)text=panel.last()==na::Verb::drop_medkit?
        journal_view::tr(ru,"Medkit dropped",u8"Аптечка выброшена"):panel.last()==na::Verb::pickup_medkit?
        journal_view::tr(ru,"Medkit picked up",u8"Аптечка подобрана"):panel.last()==na::Verb::drop_bandage?
        journal_view::tr(ru,"Bandage dropped",u8"Бинт выброшен"):panel.last()==na::Verb::pickup_bandage?
        journal_view::tr(ru,"Bandage picked up",u8"Бинт подобран"):panel.last()==na::Verb::take_box_medkit?
        journal_view::tr(ru,"Box medkit taken",u8"Аптечка взята из ящика"):panel.last()==na::Verb::take_box_bandage?
        journal_view::tr(ru,"Box bandage taken",u8"Бинт взят из ящика"):journal_view::tr(ru,"Medkit used",u8"Аптечка использована");
    else text=journal_view::tr(ru,"Personal inventory",u8"Личный инвентарь");
    if(view->inventory_known)text+=" | "+std::to_string(view->medkits)+journal_view::tr(ru," medkits (last receipt)",u8" аптечек (ответ хоста)");
    if(view->bandages_known)text+=" | "+std::to_string(view->bandages)+journal_view::tr(ru," bandages",u8" бинтов");
    line(std::move(text),115.f);
    std::string help;
    if(view->capabilities&na::use_medkit_cap)help=journal_view::tr(ru,"H: use medkit",u8"H: использовать аптечку");
    if(view->capabilities&na::drop_medkit_cap){if(!help.empty())help+=" | ";help+=journal_view::tr(ru,"G: drop medkit",u8"G: выбросить аптечку");}
    if(view->capabilities&na::pickup_medkit_cap){if(!help.empty())help+=" | ";help+=journal_view::tr(ru,"F: pick up nearby medkit",u8"F: подобрать аптечку рядом");}
    const auto spacing=std::max(14.f,font->CurrentHeight_()+3.f);
    if(!help.empty())line(std::move(help),115.f+spacing);
    std::string supplies;
    if(view->capabilities&na::drop_bandage_cap)supplies=journal_view::tr(ru,"B: drop bandage",u8"B: выбросить бинт");
    if(view->capabilities&na::pickup_bandage_cap){if(!supplies.empty())supplies+=" | ";supplies+=journal_view::tr(ru,"N: pick up nearby bandage",u8"N: подобрать бинт рядом");}
    if(!supplies.empty())line(std::move(supplies),115.f+2.f*spacing);
    std::string boxes;
    if(view->capabilities&na::take_box_medkit_cap)boxes=journal_view::tr(ru,"V: take nearby box medkit",u8"V: взять аптечку из ящика рядом");
    if(view->capabilities&na::take_box_bandage_cap){if(!boxes.empty())boxes+=" | ";boxes+=journal_view::tr(ru,"M: take nearby box bandage",u8"M: взять бинт из ящика рядом");}
    if(!boxes.empty())line(std::move(boxes),115.f+3.f*spacing);
    font->SetColor(old);
}
}
