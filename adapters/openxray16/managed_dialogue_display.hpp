#pragma once
#include "managed_dialogue_panel.hpp"
#include "dialogue_pages.hpp"
#include "observer_action_display.hpp"
#include "dialogue_card_skin.hpp"
#include <chrono>
namespace oxrmp::managed_dialogue_display {
inline dialogue_input::Frame input_frame(){
    return {Device.dwFrame,Device.dwWidth,Device.dwHeight,std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count())};
}
inline void draw(managed_dialogue_panel::Panel& panel,bool speech_only=false){
    panel.painted(0,0,{});
    auto* font=UI().Font().pFontLetterica18Russian;
    if(!Device.b_is_Active||!font||!GEnv.UIRender||(!panel.ready()&&!panel.has_speech())||Device.dwWidth<320||Device.dwHeight<240)return;
    const bool ru=observer_action_display::russian();
    const auto regions=dialogue_hud_style::managed_regions(float(Device.dwWidth),float(Device.dwHeight),
        font->CurrentHeight_()+3.f,panel.active()&&!speech_only?panel.view()->options.size():0,speech_only);
    const auto& speech=regions.speech;const auto& lower=regions.lower;
    dialogue_card_skin::Skin skin;
    float y=speech.top;const auto now=input_frame().time;
    // Verified accepted speech only, never local optimistic button text.
    for(auto it=panel.lines().rbegin();it!=panel.lines().rend();++it){
        if(now<it->received||now-it->received>=9500)continue;
        if(speech.rows(y)<2)break;
        const auto age=now-it->received;
        const auto alpha=age<=8200?255u:unsigned(std::max<std::uint64_t>(1,255*(9500-age)/1300));
        const auto& e=it->event;
        const auto speaker=e.speaker==1?std::string(journal_view::tr(ru,"Host",u8"Хост")):e.speaker==e.ack.scope.token.peer?
            std::string(journal_view::tr(ru,"You",u8"Вы")):"P"+std::to_string(e.speaker);
        dialogue_card_skin::Card card(alpha);
        card.add(*font,ru,speaker+" > "+e.contact.npc,speech,y,0xffc97du,speech.rows(y)>2?2:1);
        card.heading();
        // A sender alone is not a displayed conversation.
        if(!card.headings()||!card.add(*font,ru,e.selected,speech,y,0xffe8d0u,4))continue;
        if(!e.npc_reply.empty())card.add(*font,ru,e.contact.npc+": "+e.npc_reply,speech,y,0xe3c7a6u,3);
        y=card.draw(skin,*font,speech,y);
    }
    // Actual own committed wallet delta, signed only to the requesting role.
    if(panel.ready()&&panel.view()->wallet){const auto& money=*panel.view()->wallet;
        dialogue_card_skin::Card card;
        card.add(*font,ru,std::string(money.paid?journal_view::tr(ru,"Paid: ",u8"Отдано: "):journal_view::tr(ru,"Received: ",u8"Получено: "))+
            std::to_string(money.amount)+journal_view::tr(ru," RUB",u8" руб."),speech,y,0xf0b765u,1);
        card.draw(skin,*font,speech,y);
    }
    if(speech_only)return; // a voluntary watcher has no reply input
    if(!panel.ready())return; // speech-only frame never admits reply keys
    dialogue_card_skin::Card menu(255,0xb3ad82u);
    if(panel.active()){
        const auto& current=*panel.view();
        auto layout=dialogue_pages::layout(lower.rows(lower.top),current.options.size());
        // NPC-first opening is a signed private offered response, not a
        // selected player phrase or an accepted public speech event.
        const bool opening=current.status==native_guest_dialogue::Status::offered&&
            current.selected.empty()&&!current.npc_reply.empty();
        std::size_t intro_first=0,intro_visible=0,intro_total=0;
        if(opening){
            const auto available=lower.rows(lower.top);
            const auto multi=font->IsMultibyte();
            auto width=[&](std::string_view text){const auto bytes=journal_view::font_bytes(text,multi,ru);return font->SizeOf_(bytes.c_str());};
            const auto lines=dialogue_view::wrap_opening(current.npc_reply,lower.text_width(),width);
            intro_total=lines.size();
            const auto speech=dialogue_pages::opening_window(available,current.options.size(),intro_total);
            if(speech.rows){
                if(speech.title)menu.add(*font,ru,current.contact.npc,lower,lower.top,0xffd69au,1);
                intro_first=panel.opening_first(intro_total,speech.rows);
                for(std::size_t i=intro_first;i<intro_total&&intro_visible<speech.rows;++i){
                    if(!menu.add_opening_line(*font,ru,lines[i],lower,lower.top,0xe3c7a6u))break;
                    ++intro_visible;
                }
                if(speech.pager&&intro_visible){
                    const auto range=std::to_string(intro_first+1)+"-"+std::to_string(intro_first+intro_visible)+"/"+std::to_string(intro_total);
                    const auto hint=std::string(journal_view::tr(ru,"Text ",u8"Текст "))+range+" | Up/Down";
                    menu.add(*font,ru,hint,lower,lower.top,0xbbab92u,1);
                }
                menu.heading(); // separator below original NPC speech, above selectable rows
                layout=dialogue_pages::after_opening(available-menu.size(),current.options.size());
            }
        }
        // Only the actual displayed, measured text fragment has a scroll
        // receipt; a failed/empty opening cannot authorize a phantom page.
        if(!intro_visible)intro_first=intro_total=0;
        const auto first=panel.first(layout.rows);
        if(layout.title){menu.add(*font,ru,current.contact.npc,lower,lower.top,0xffd69au,1);menu.heading();}
        if(layout.pager){
            const auto range=std::to_string(first+1)+"-"+std::to_string(std::min(first+layout.rows,current.options.size()))+"/"+std::to_string(current.options.size());
            menu.add(*font,ru,range+" | PgUp / PgDn",lower,lower.top,0xbbab92u,1);
        }
        std::size_t visible=0;
        for(std::size_t i=first;i<current.options.size()&&visible<layout.rows;++i){
            const auto prefix=std::to_string(i+1)+". ";
            if(!menu.add(*font,ru,prefix+current.options[i],lower,lower.top,0xffe8d0u,1,prefix))break;
            ++visible;
        }
        menu.add(*font,ru,journal_view::tr(ru,"Esc: end conversation",u8"Esc: завершить разговор"),lower,lower.top,0xbbab92u,1);
        menu.draw(skin,*font,lower,lower.top);
        panel.painted(current.token,visible,input_frame(),first,intro_first,intro_visible,intro_total);
    }else{
        const auto status=panel.view()->status;
        if(status==native_guest_dialogue::Status::recovery)
            menu.add(*font,ru,journal_view::tr(ru,"Shared recovery required. Do not retry the dialogue.",u8"Требуется общее восстановление. Не повторяйте диалог."),lower,lower.top,0xe2d6c6u,2);
        else{
            if(status==native_guest_dialogue::Status::denied||status==native_guest_dialogue::Status::stale)
                menu.add(*font,ru,journal_view::tr(ru,"Dialogue unavailable. Wait for inventory actions or move closer and try again.",u8"Диалог недоступен. Дождитесь ответа на действие с предметом или подойдите ближе."),lower,lower.top,0xe2d6c6u,2);
            menu.add(*font,ru,journal_view::tr(ru,"E: talk to nearby NPC",u8"E: поговорить с NPC рядом"),lower,lower.top,0xffd69au,1);
        }
        menu.draw(skin,*font,lower,lower.top);
    }
}
}
