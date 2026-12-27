#pragma once
#include "managed_dialogue_panel.hpp"
#include "observer_action_display.hpp"
#include <chrono>
namespace oxrmp::managed_dialogue_display {
inline dialogue_input::Frame input_frame(){
    return {Device.dwFrame,Device.dwWidth,Device.dwHeight,std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count())};
}
inline void draw(managed_dialogue_panel::Panel& panel,bool speech_only=false){
    panel.painted(0,0,{});
    auto* font=UI().Font().pFontLetterica18Russian;
    if(!font||(!panel.ready()&&!panel.has_speech())||Device.dwWidth<320||Device.dwHeight<240)return;
    const bool ru=observer_action_display::russian(),multi=font->IsMultibyte();const auto old=font->GetColor();
    const float w=std::min(550.f,float(Device.dwWidth)*.55f),x=float(Device.dwWidth)-w-20.f,h=std::max(14.f,font->CurrentHeight_()+3.f);
    auto width=[&](std::string_view t){const auto bytes=journal_view::font_bytes(t,multi,ru);return font->SizeOf_(bytes.c_str());};
    auto line=[&](std::string_view text,float& y,float end,std::size_t rows=2){
        for(const auto& part:dialogue_view::wrap(text,w,rows,width)){
            if(y+h>end)return;
            const auto bytes=journal_view::font_bytes(part,multi,ru);font->Out(x,y,"%s",bytes.c_str());y+=h;
        }
    };
    float y=20.f;const auto top=float(Device.dwHeight)*.42f;
    font->SetColor(0xffe6d9ba);
    // Verified accepted speech only, never local optimistic button text.
    for(auto it=panel.lines().rbegin();it!=panel.lines().rend();++it){
        const auto& e=it->event;
        const auto speaker=e.speaker==1?std::string(journal_view::tr(ru,"Host",u8"Хост")):e.speaker==e.ack.scope.token.peer?
            std::string(journal_view::tr(ru,"You",u8"Вы")):"P"+std::to_string(e.speaker);
        line(speaker+" > "+e.contact.npc+": "+e.selected,y,top);
        if(!e.npc_reply.empty())line(e.contact.npc+": "+e.npc_reply,y,top);
    }
    // Actual own committed wallet delta (including before stock close), signed only to the requesting
    // role. Preserve public accepted speech exactly as in original dialogue.
    if(panel.ready()&&panel.view()->wallet){const auto& money=*panel.view()->wallet;
        font->SetColor(0xfff0b765);
        line(std::string(money.paid?journal_view::tr(ru,"Paid: ",u8"Отдано: "):journal_view::tr(ru,"Received: ",u8"Получено: "))+
            std::to_string(money.amount)+journal_view::tr(ru," RUB",u8" руб."),y,top,1);
    }
    if(speech_only){font->SetColor(old);return;} // a voluntary watcher has no reply input
    if(!panel.ready()){font->SetColor(old);return;} // speech-only frame never admits reply keys
    y=std::max(top,float(Device.dwHeight)*.45f);const auto bottom=float(Device.dwHeight)-12.f;
    if(panel.active()){
        const auto& current=*panel.view();font->SetColor(0xfff0dfab);
        y=std::max(8.f,std::min(y,bottom-h*float(current.options.size()+2)));
        line(current.contact.npc,y,bottom,1);
        std::size_t visible=0;for(std::size_t i=0;i<current.options.size()&&y+h<=bottom;++i){
            const auto prior=y;line(std::to_string(i+1)+". "+current.options[i],y,bottom,1);if(y==prior)break;++visible;
        }
        panel.painted(current.token,visible,input_frame());
        line(journal_view::tr(ru,"Esc: end conversation",u8"Esc: завершить разговор"),y,bottom,1);
    }else{
        const auto status=panel.view()->status;
        if(status==native_guest_dialogue::Status::recovery)
            line(journal_view::tr(ru,"Shared recovery required. Do not retry the dialogue.",u8"Требуется общее восстановление. Не повторяйте диалог."),y,bottom);
        else{
            if(status==native_guest_dialogue::Status::denied||status==native_guest_dialogue::Status::stale)
                line(journal_view::tr(ru,"Dialogue unavailable. Wait for inventory actions or move closer and try again.",u8"Диалог недоступен. Дождитесь ответа на действие с предметом или подойдите ближе."),y,bottom);
            line(journal_view::tr(ru,"E: talk to nearby NPC",u8"E: поговорить с NPC рядом"),y,bottom);
        }
    }
    font->SetColor(old);
}
}
