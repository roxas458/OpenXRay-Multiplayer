#pragma once
#include "managed_action_panel.hpp"
#include "observer_action_display.hpp"
#include "xrEngine/xr_level_controller.h"
namespace oxrmp::managed_action_display {
// P is the original CoP active-jobs/PDA default. Preserve it and any
// rebound stock action; use an unbound fallback for this explicit pickup.
inline int native_weapon_pickup_key()noexcept{
    for(int key:{SDL_SCANCODE_P,SDL_SCANCODE_HOME,SDL_SCANCODE_KP_MULTIPLY})
        if(GetBindedAction(key)==kNOTBINDED)return key;
    return -1;
}
inline const char* native_weapon_pickup_hint(bool ru){
    switch(native_weapon_pickup_key()){
    case SDL_SCANCODE_P:return journal_view::tr(ru,"P: pick up visible supported weapon",u8"P: подобрать видимое оружие");
    case SDL_SCANCODE_HOME:return journal_view::tr(ru,"Home: pick up visible supported weapon",u8"Home: подобрать видимое оружие");
    case SDL_SCANCODE_KP_MULTIPLY:return journal_view::tr(ru,"Num *: pick up visible supported weapon",u8"Num *: подобрать видимое оружие");
    default:return journal_view::tr(ru,"Free P, Home or Num * binding for weapon pickup",u8"Освободите P, Home или Num * для подбора оружия");
    }
}

// tr() supplies a non-owning C string. Append on the std::string itself;
// a literal + tr() subexpression would be invalid pointer arithmetic.
inline std::string& append_field(std::string& text,const char* value){
    return text.append(" | ").append(value);
}
inline std::string extended_label(bool ru,unsigned index){
    switch(index){
    case 0:return journal_view::tr(ru,"Antirad",u8"Антирад");
    case 1:return journal_view::tr(ru,"Bread",u8"Хлеб");
    case 2:return journal_view::tr(ru,"Sausage",u8"Колбаса");
    case 3:return journal_view::tr(ru,"Canned food",u8"Консервы");
    default:return {};
    }
}
inline void draw(const static_surface::ManagedActionPanel& panel,CGameFont* font,float journal_bottom=139.f,bool remote_native=false){
    namespace na=native_guest_action;
    const auto& view=panel.view();if(!font||!view||Device.dwWidth<320||Device.dwHeight<240)return;
    const bool ru=observer_action_display::russian(),multi=font->IsMultibyte();
    const auto old=font->GetColor();font->SetColor(0xffe6d9ba);
    // Native census owns y=115; inventory begins on a distinct HUD row.
    const float top=std::max(145.f,journal_bottom+6.f);
    auto line=[&](std::string value,float y){if(y+font->CurrentHeight_()>float(Device.dwHeight))return;const auto bytes=journal_view::font_bytes(value,multi,ru);font->Out(20,y,"%s",bytes.c_str());};
    std::string text;
    const auto verb=panel.last();const bool combat_last=verb&&na::combat_verb(*verb);
    if(combat_last&&view->status==na::Status::applied&&view->native_discharge)text=view->native_discharge_flight?
        journal_view::tr(ru,"Shot confirmed (hit unconfirmed)",u8"Выстрел подтверждён (попадание не подтверждено)"):
        journal_view::tr(ru,"Confirmed stock weapon hit",u8"Попадание оружия подтверждено");
    else if(combat_last&&(view->status==na::Status::denied||view->status==na::Status::stale))text=journal_view::tr(ru,"Shot refused (no confirmed effect)",u8"Выстрел отклонён (эффект не подтверждён)");
    else if(view->status==na::Status::waiting)text=journal_view::tr(ru,"Supply action: waiting for host",u8"Предмет: ожидание ответа хоста");
    else if(view->status==na::Status::recovery)text=journal_view::tr(ru,"Supply action unresolved; do not repeat",u8"Действие не подтверждено; не повторяйте");
    else if(view->status==na::Status::denied||view->status==na::Status::stale)text=journal_view::tr(ru,"Supply action refused",u8"Действие с предметом отклонено");
    else if(verb==na::Verb::cycle_weapon&&view->status==na::Status::applied&&view->native_weapon_cycle)
        text=journal_view::tr(ru,"Weapon switched (actual native slot)",u8"Оружие сменено (штатный слот)");
    else if(verb==na::Verb::cycle_weapon_mode&&view->status==na::Status::applied&&view->native_weapon_mode)
        text=journal_view::tr(ru,"Original weapon mode selected (host confirmed)",u8"Режим оружия выбран (подтверждён хостом)");
    else if((verb==na::Verb::pickup_ammo||verb==na::Verb::take_box_ammo)&&view->status==na::Status::applied&&view->native_ammo_pickup!=native_weapon::Ammo::none)
        text=journal_view::tr(ru,"Ammunition acquired",u8"Боеприпасы получены");
    else if((verb==na::Verb::pickup_weapon||verb==na::Verb::take_box_weapon)&&view->status==na::Status::applied&&view->native_weapon_pickup)
        text=journal_view::tr(ru,"Weapon picked up (actual private custody)",u8"Оружие подобрано (личный рюкзак подтверждён)");
    else if(verb==na::Verb::activate_jacket&&view->status==na::Status::applied&&view->native_jacket_activate)
        text=journal_view::tr(ru,"Novice outfit equipped",u8"Куртка новичка надета");
    else if(verb==na::Verb::deactivate_jacket&&view->status==na::Status::applied&&view->native_jacket_deactivate)
        text=journal_view::tr(ru,"Novice outfit removed",u8"Куртка новичка снята");
    else if(verb==na::Verb::activate_echo&&view->status==na::Status::applied&&view->native_echo_activate)
        text=journal_view::tr(ru,"Echo activated (host native detector)",u8"Отклик активирован (нативный детектор хоста)");
    else if(verb==na::Verb::deactivate_echo&&view->status==na::Status::applied&&view->native_echo_deactivate)
        text=journal_view::tr(ru,"Echo put away (carried)",u8"Отклик убран в рюкзак");
    else if(verb==na::Verb::belt_medusa&&view->status==na::Status::applied&&view->native_medusa_belt)
        text=journal_view::tr(ru,"Jellyfish placed on actual native belt",u8"Медуза закреплена на поясе");
    else if(verb==na::Verb::unbelt_medusa&&view->status==na::Status::applied&&view->native_medusa_unbelt)
        text=journal_view::tr(ru,"Jellyfish returned to backpack",u8"Медуза возвращена в рюкзак");
    else if(verb==na::Verb::pickup_shared_quest&&view->status==na::Status::applied&&view->native_shared_quest_pickup)
        text=journal_view::tr(ru,"Quest item acquired (shared campaign inventory)",u8"Квестовый предмет подобран (общая кампания)");
    else if(verb==na::Verb::pickup_medusa&&view->status==na::Status::applied&&view->native_medusa_pickup)
        text=journal_view::tr(ru,"Jellyfish picked up (actual private custody)",u8"Медуза подобрана (личный рюкзак подтверждён)");
    else if(verb==na::Verb::drop_echo&&view->status==na::Status::applied&&view->native_echo_drop)
        text=journal_view::tr(ru,"Echo detector dropped (actual world confirmed)",u8"Отклик выброшен (мир подтверждён)");
    else if(verb==na::Verb::pickup_echo&&view->status==na::Status::applied&&view->native_echo_pickup)
        text=journal_view::tr(ru,"Echo picked up (carried, not active)",u8"Отклик подобран (в рюкзаке, не активен)");
    else if(verb==na::Verb::drop_jacket&&view->status==na::Status::applied&&view->native_jacket_drop)
        text=journal_view::tr(ru,"Novice outfit dropped (actual world confirmed)",u8"Куртка новичка выброшена (мир подтверждён)");
    else if(verb==na::Verb::pickup_jacket&&view->status==na::Status::applied&&view->native_jacket_pickup)
        text=journal_view::tr(ru,"Outfit picked up (carried)",u8"Костюм подобран (в рюкзаке)");
    else if(verb&&na::consume_verb(*verb)&&view->status==na::Status::applied&&view->native_consumed_code==na::consume_code(*verb))
        text=extended_label(ru,na::consume_index(*verb))+" | "+journal_view::tr(ru,"Used (native effect confirmed)",u8"Использовано (штатный эффект подтверждён)");
    else if(verb&&na::expanded_box_verb(*verb)&&view->status==na::Status::applied&&view->native_box_code==na::expanded_box_code(*verb))
        text=extended_label(ru,na::expanded_box_index(*verb))+" | "+journal_view::tr(ru,"Taken from box",u8"Взято из ящика");
    else if(verb&&na::extended_verb(*verb)&&view->status==na::Status::applied&&view->native_extended_code==na::extended_code(*verb))
        text=extended_label(ru,na::extended_index(*verb))+" | "+(na::extended_drop(*verb)?
            journal_view::tr(ru,"Dropped",u8"Выброшено"):journal_view::tr(ru,"Picked up",u8"Подобрано"));
    else if(view->status==na::Status::applied)text=panel.last()==na::Verb::drop_medkit?
        journal_view::tr(ru,"Medkit dropped",u8"Аптечка выброшена"):panel.last()==na::Verb::pickup_medkit?
        journal_view::tr(ru,"Medkit picked up",u8"Аптечка подобрана"):panel.last()==na::Verb::drop_bandage?
        journal_view::tr(ru,"Bandage dropped",u8"Бинт выброшен"):panel.last()==na::Verb::pickup_bandage?
        journal_view::tr(ru,"Bandage picked up",u8"Бинт подобран"):panel.last()==na::Verb::take_box_medkit?
        journal_view::tr(ru,"Box medkit taken",u8"Аптечка взята из ящика"):panel.last()==na::Verb::take_box_bandage?
        journal_view::tr(ru,"Box bandage taken",u8"Бинт взят из ящика"):panel.last()==na::Verb::reload_pm?
        journal_view::tr(ru,"PM magazine refilled",u8"Магазин ПМ пополнен"):panel.last()==na::Verb::equip_pm?
        journal_view::tr(ru,"PM in hand",u8"ПМ в руке"):panel.last()==na::Verb::holster_pm?
        journal_view::tr(ru,"PM holstered",u8"ПМ убран"):panel.last()==na::Verb::refresh_weapon?
        journal_view::tr(ru,"Personal inventory refreshed",u8"Личный инвентарь обновлён"):panel.last()==na::Verb::use_medkit?
        journal_view::tr(ru,"Medkit used",u8"Аптечка использована"):panel.last()==na::Verb::use_bandage?
        journal_view::tr(ru,"Bandage used",u8"Бинт использован"):journal_view::tr(ru,"Personal inventory updated",u8"Личный инвентарь изменён");
    else text=journal_view::tr(ru,"Personal inventory",u8"Личный инвентарь");
    if(view->inventory_known)text+=" | "+std::to_string(view->medkits)+journal_view::tr(ru," medkits (last receipt)",u8" аптечек (ответ хоста)");
    if(view->bandages_known)text+=" | "+std::to_string(view->bandages)+journal_view::tr(ru," bandages",u8" бинтов");
    line(std::move(text),top);
    std::string help;
    if(view->capabilities&na::use_medkit_cap)help=journal_view::tr(ru,"H: use medkit",u8"H: использовать аптечку");
    if(view->capabilities&na::drop_medkit_cap){if(!help.empty())help+=" | ";help+=remote_native?journal_view::tr(ru,"Del: drop medkit",u8"Del: выбросить аптечку"):journal_view::tr(ru,"G: drop medkit",u8"G: выбросить аптечку");}
    if(view->shared_quest_pickup_available){if(!help.empty())help+=" | ";help+=journal_view::tr(ru,"F: take shared quest item",u8"F: подобрать общий квестовый предмет");}
    else if(view->capabilities&na::pickup_medkit_cap){if(!help.empty())help+=" | ";help+=journal_view::tr(ru,"F: pick up nearby medkit",u8"F: подобрать аптечку рядом");}
    if(view->ammo_pickup_available){if(!help.empty())help+=" | ";help+=journal_view::tr(ru,"G: pick up visible ammo box",u8"G: подобрать видимую коробку патронов");}
    if(view->weapon_pickup_available){if(!help.empty())help+=" | ";help+=remote_native?native_weapon_pickup_hint(ru):journal_view::tr(ru,"P: pick up visible supported weapon",u8"P: подобрать видимое оружие");}
    const auto spacing=std::max(14.f,font->CurrentHeight_()+3.f);
    if(!help.empty())line(std::move(help),top+spacing);
    std::string supplies;
    if(view->capabilities&na::drop_bandage_cap)supplies=remote_native?journal_view::tr(ru,"Ins: drop bandage",u8"Ins: выбросить бинт"):journal_view::tr(ru,"B: drop bandage",u8"B: выбросить бинт");
    if(view->capabilities&na::pickup_bandage_cap){if(!supplies.empty())supplies+=" | ";supplies+=journal_view::tr(ru,"N: pick up nearby bandage",u8"N: подобрать бинт рядом");}
    if((view->capabilities&na::use_bandage_cap)&&na::bandage_available(na::Verb::use_bandage,*view)){if(!supplies.empty())supplies+=" | ";supplies+=journal_view::tr(ru,"K: treat wounds",u8"K: перевязать раны");}
    if(!supplies.empty())line(std::move(supplies),top+2.f*spacing);
    std::string boxes;
    if(view->capabilities&na::take_box_medkit_cap)boxes=journal_view::tr(ru,"V: take nearby box medkit",u8"V: взять аптечку из ящика рядом");
    if(view->capabilities&na::take_box_bandage_cap){if(!boxes.empty())boxes+=" | ";boxes+=journal_view::tr(ru,"M: take nearby box bandage",u8"M: взять бинт из ящика рядом");}
    if(!boxes.empty()||view->box_mask||view->box_weapon_available||view->box_ammo_available){
        if(!boxes.empty())boxes+=" | ";boxes+=journal_view::tr(ru,"Use: inspect container",u8"Действие: обыск контейнера");
        line(std::move(boxes),top+3.f*spacing);
    }
    if(view->weapon.known&&view->weapon.present){
        const bool fort=view->weapon.section==native_weapon::Section::fort;
        std::string weapon=fort?journal_view::tr(ru,view->weapon.hand?"Fort in hand: ":"Fort carried: ",view->weapon.hand?u8"Форт в руке: ":u8"Форт в рюкзаке: "):
            journal_view::tr(ru,view->weapon.hand?"PM in hand: ":"PM carried: ",view->weapon.hand?u8"ПМ в руке: ":u8"ПМ в рюкзаке: ");
        const auto* spec=native_weapon::private_spec(view->weapon.section);
        if(spec&&spec->section!=native_weapon::Section::pm&&spec->section!=native_weapon::Section::fort){
            const auto* stock=native_weapon::find(spec->section);
            weapon=stock?std::string(stock->name+4):std::string("Weapon");
            weapon+=journal_view::tr(ru,view->weapon.hand?" in hand: ":" carried: ",view->weapon.hand?u8" в руке: ":u8" в рюкзаке: ");
        }
        weapon+=std::to_string(view->weapon.rounds)+"/"+std::to_string(na::magazine_capacity(view->weapon))+" | "+std::to_string(view->weapon.reserve)+
            (!view->weapon.reserves_known&&spec&&spec->ammo!=native_weapon::Ammo::fmj9x18?journal_view::tr(ru," 9x18 reserve (different ammo)",u8" запас 9x18 (не подходит)"):
            journal_view::tr(ru," reserve (last receipt)",u8" запас (ответ хоста)"));
        if(view->weapon.owned)append_field(weapon,journal_view::tr(ru,"carried: ",u8"в рюкзаке: ")).append(std::to_string(view->weapon.owned));
        if(spec&&spec->mode_count>1&&view->weapon.fire_mode<spec->mode_count){
            const auto mode=spec->modes[view->weapon.fire_mode];
            append_field(weapon,journal_view::tr(ru,"selected mode: ",u8"режим: ")).append(mode==1?journal_view::tr(ru,"single",u8"одиночный"):
                mode<0?journal_view::tr(ru,"auto",u8"авто"):journal_view::tr(ru,"burst",u8"очередь"));
        }
        line(std::move(weapon),top+4.f*spacing);
        std::string keys;
        if((view->capabilities&na::reload_pm_cap)&&na::weapon_available(na::Verb::reload_pm,*view))keys=journal_view::tr(ru,"R: refill magazine",u8"R: пополнить магазин");
        if((view->capabilities&na::equip_pm_cap)&&na::weapon_available(na::Verb::equip_pm,*view)){if(!keys.empty())keys+=" | ";keys+=journal_view::tr(ru,"T: equip weapon",u8"T: взять оружие в руки");}
        if((view->capabilities&na::holster_pm_cap)&&na::weapon_available(na::Verb::holster_pm,*view)){if(!keys.empty())keys+=" | ";keys+=journal_view::tr(ru,"Y: holster weapon",u8"Y: убрать оружие");}
        if(view->weapon_cycle_available){if(!keys.empty())keys+=" | ";keys+=journal_view::tr(ru,"F11: switch carried weapon",u8"F11: сменить оружие");}
        if(view->weapon_mode_available){if(!keys.empty())keys+=" | ";keys+=journal_view::tr(ru,"B: select mode",u8"B: выбрать режим");}
        if(!keys.empty())line(std::move(keys),top+5.f*spacing);
    }
    if(view->capabilities&na::refresh_weapon_cap)line(journal_view::tr(ru,"U: refresh personal inventory",u8"U: обновить личный инвентарь"),top+6.f*spacing);
    if((view->capabilities&na::flight_pm_cap)&&na::weapon_available(na::Verb::fire_pm_flight,*view))line(journal_view::tr(ru,"LMB: one native shot (hit may be unconfirmed)",u8"ЛКМ: одиночный выстрел (попадание может быть не подтверждено)"),top+7.f*spacing);
    else if((view->capabilities&na::fire_pm_cap)&&na::weapon_available(na::Verb::fire_pm,*view))line(journal_view::tr(ru,"LMB: one native shot (supported mutant hit)",u8"ЛКМ: одиночный выстрел (проверенное попадание в мутанта)"),top+7.f*spacing);
    if(view->extended.known&&((view->capabilities&na::extended_direction_caps)||view->consume_mask||view->box_mask)&&(view->extended_mask|view->consume_mask|view->box_mask)){
        const auto selected=panel.selected_extended();const auto drop=na::extended_action(selected,true),pick=na::extended_action(selected,false);
        if(selected<view->extended.counts.size()&&((view->extended_mask|view->consume_mask|view->box_mask)&na::extended_bit(drop))){
            auto extra=extended_label(ru,selected)+": "+std::to_string(view->extended.counts[selected])+" | "+journal_view::tr(ru,"C: select supply",u8"C: выбрать предмет");
            if((view->capabilities&na::drop_extended_cap)&&na::extended_available(drop,*view))append_field(extra,journal_view::tr(ru,"Z: drop",u8"Z: выбросить"));
            if((view->capabilities&na::pickup_extended_cap)&&na::extended_available(pick,*view))append_field(extra,journal_view::tr(ru,"L: pick up nearby",u8"L: подобрать рядом"));
            if(na::consume_available(na::consume_action(selected),*view))append_field(extra,journal_view::tr(ru,"O: use",u8"O: использовать"));
            if(na::expanded_box_available(na::expanded_box_action(selected),*view))append_field(extra,journal_view::tr(ru,"Q: take from nearby box",u8"Q: взять из ящика рядом"));
            line(std::move(extra),top+8.f*spacing);
        }
    }
    if(view->metabolism){
        const auto& m=*view->metabolism;auto perc=[](std::uint32_t word){return std::to_string(int(managed_wound::value(word)*100.f+.5f));};
        line(journal_view::tr(ru,"Last native receipt: satiety ",u8"Ответ хоста: сытость ")+perc(m.satiety_bits)+"% | "+
            journal_view::tr(ru,"radiation ",u8"радиация ")+perc(m.radiation_bits)+"% | "+
            journal_view::tr(ru,"power ",u8"выносливость ")+perc(m.power_bits)+"% | "+journal_view::tr(ru,"HP ",u8"здоровье ")+std::to_string((view->metabolic_health+5u)/10u)+"%",top+9.f*spacing);
    }
    if(view->jacket_known){
        std::string jacket=view->jacket_active?journal_view::tr(ru,"Outfit: worn on host",u8"Костюм: надета на хосте"):
            view->jacket_carried?journal_view::tr(ru,"Outfit: carried, not worn",u8"Костюм: в рюкзаке, не надета"):
            journal_view::tr(ru,"Outfit: none",u8"Костюм: нет");
        if(na::jacket_available(na::Verb::pickup_jacket,*view))append_field(jacket,journal_view::tr(ru,"0: pick up supported nearby outfit",u8"0: подобрать подходящий костюм рядом"));
        if(na::jacket_drop_available(na::Verb::drop_jacket,*view))append_field(jacket,journal_view::tr(ru,"9: drop carried outfit",u8"9: выбросить куртку из рюкзака"));
        if(na::jacket_active_available(view->jacket_active?na::Verb::deactivate_jacket:na::Verb::activate_jacket,*view))
            append_field(jacket,view->jacket_active?journal_view::tr(ru,"Apostrophe: remove",u8"Апостроф: снять"):journal_view::tr(ru,"Apostrophe: wear",u8"Апостроф: надеть"));
        line(std::move(jacket),top+10.f*spacing);
    }
    if(view->echo_known){
        std::string echo=view->echo_active?journal_view::tr(ru,"Echo detector: active on host",u8"Детектор Отклик: активен на хосте"):
            view->echo_carried?journal_view::tr(ru,"Echo detector: carried, not active",u8"Детектор Отклик: в рюкзаке, не активен"):
            journal_view::tr(ru,"Echo detector: none",u8"Детектор Отклик: нет");
        if(na::echo_available(na::Verb::pickup_echo,*view))append_field(echo,journal_view::tr(ru,"]: pick up nearby Echo",u8"]: подобрать Отклик рядом"));
        if(na::echo_drop_available(na::Verb::drop_echo,*view))append_field(echo,journal_view::tr(ru,"[: drop carried Echo",u8"[: выбросить Отклик из рюкзака"));
        if(na::echo_active_available(view->echo_active?na::Verb::deactivate_echo:na::Verb::activate_echo,*view))
            append_field(echo,view->echo_active?journal_view::tr(ru,"Backslash: put away",u8"Обратная косая: убрать"):journal_view::tr(ru,"Backslash: activate",u8"Обратная косая: включить"));
        line(std::move(echo),top+11.f*spacing);
    }
    if(view->medusa_known){
        std::string medusa=view->medusa_belt_active?journal_view::tr(ru,"Jellyfish: on host native belt",u8"Медуза: на поясе игрока"):
            view->medusa_carried?journal_view::tr(ru,"Jellyfish: 1 (carried only)",u8"Медуза: 1 (только в рюкзаке)"):
            journal_view::tr(ru,"Jellyfish: 0",u8"Медуза: 0");
        if(na::medusa_available(na::Verb::pickup_medusa,*view))append_field(medusa,journal_view::tr(ru,";: pick up visible nearby Jellyfish",u8";: подобрать видимую Медузу рядом"));
        if(na::medusa_belt_available(view->medusa_belt_active?na::Verb::unbelt_medusa:na::Verb::belt_medusa,*view))
            append_field(medusa,view->medusa_belt_active?journal_view::tr(ru,"[: return to backpack",u8"[: убрать в рюкзак"):journal_view::tr(ru,"[: put on belt",u8"[: закрепить на поясе"));
        line(std::move(medusa),top+12.f*spacing);
    }
    font->SetColor(old);
}
}
