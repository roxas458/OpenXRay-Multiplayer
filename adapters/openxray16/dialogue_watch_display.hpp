#pragma once
#include "oxrmp/remote_dialogue_watch.hpp"
#include "oxrmp/snapshot_slot.hpp"
#include "dialogue_view.hpp"
#include "journal_view.hpp"
#include "xrEngine/GameFont.h"
#include "xrEngine/xr_input.h"
#include "xrUICore/ui_base.h"
#include "xrUICore/FontManager/FontManager.h"
#include "xrEngine/StringTable/StringTable.h"

namespace oxrmp::dialogue_watch_display {
namespace cw=remote_dialogue_watch;
struct Frame {bool joined{};std::size_t first{};std::optional<cw::Conversation> value;std::chrono::steady_clock::time_point at{};};
class View {
    Frame state_;std::optional<cw::Key> key_;SnapshotSlot<Frame> display_;bool toggle_down_{},previous_down_{},next_down_{};
    void publish(){state_.at=std::chrono::steady_clock::now();display_.store(std::make_shared<Frame>(state_));}
public:
    bool joined()const noexcept{return state_.joined;}
    std::optional<cw::Key> key()const{return key_;}
    void leave(){state_={};key_.reset();display_.store({});}
    void clear(){leave();toggle_down_=previous_down_=next_down_=false;}
    // These are display controls only; never numbered replies, stock UI
    // actions, votes, or a request to cancel the leader's conversation.
    bool input(int key,bool down,bool eligible){
        if(key==SDL_SCANCODE_F10){const bool edge=down&&!toggle_down_;toggle_down_=down;
            if(edge&&eligible){if(joined())leave();else{state_.joined=true;publish();}}return true;}
        if(key!=SDL_SCANCODE_PAGEUP&&key!=SDL_SCANCODE_PAGEDOWN)return false;
        auto& held=key==SDL_SCANCODE_PAGEUP?previous_down_:next_down_;const bool edge=down&&!held;held=down;
        if(!joined())return false;
        if(edge&&state_.value){const auto size=state_.value->options.size();
            // Single-row scrolling makes every original offered caption
            // accessible, even at small resolutions or with long labels.
            if(key==SDL_SCANCODE_PAGEUP&&state_.first)--state_.first;
            else if(key==SDL_SCANCODE_PAGEDOWN&&state_.first+1<size)++state_.first;
            publish();}
        return true;
    }
    void update(std::optional<cw::Conversation> value){
        if(!joined())return;
        if(value&&key_&&!key_->matches(*value))value.reset();
        if(value&&!key_)key_=cw::Key{value->leader,value->agent,value->visit};
        if((!value&&!state_.value)||(value&&state_.value&&*value==*state_.value)){
            if(value&&std::chrono::steady_clock::now()-state_.at>=std::chrono::milliseconds(300))publish();return;
        }
        if(value&&(!state_.value||value->edition!=state_.value->edition))state_.first=0;
        state_.value=std::move(value);publish();
    }
    bool draw(CGameFont* font,bool ru)const{
        const auto frame=display_.load();if(!font||!frame||!frame->joined||Device.dwWidth<320||Device.dwHeight<240)return false;
        const auto old=font->GetColor();const bool multi=font->IsMultibyte();
        const float width=std::min(550.f,float(Device.dwWidth)*.55f),x=float(Device.dwWidth)-width-20.f;
        const float h=std::max(14.f,font->CurrentHeight_()+3.f),bottom=float(Device.dwHeight)-12.f;
        float y=float(Device.dwHeight)*.46f;
        auto measure=[&](std::string_view t){const auto bytes=journal_view::font_bytes(t,multi,ru);return font->SizeOf_(bytes.c_str());};
        auto line=[&](std::string_view text,std::size_t cap=2){
            for(const auto& part:dialogue_view::wrap(text,width,cap,measure)){
                if(y+h>bottom)return;
                const auto bytes=journal_view::font_bytes(part,multi,ru);font->Out(x,y,"%s",bytes.c_str());y+=h;
            }
        };
        font->SetColor(0xfff0dfab);line(journal_view::tr(ru,"WATCH ONLY | F10 leave",u8"НАБЛЮДЕНИЕ | F10 выйти"),1);
        if(!frame->value||std::chrono::steady_clock::now()-frame->at>=cw::view_ttl){line(journal_view::tr(ru,"No current nearby conversation. Leave and rejoin to find another.",u8"Нет текущего разговора рядом. Выйдите и подключитесь снова."));font->SetColor(old);return true;}
        const auto& v=*frame->value;
        line(v.name+" > "+v.npc,1);
        if(!v.selected.empty()){font->SetColor(0xfff0b765);line(journal_view::tr(ru,"Last accepted: ",u8"Выбрано: ")+v.selected);}
        if(!v.reply.empty())line(v.npc+": "+v.reply);
        font->SetColor(0xffe6d9ba);
        line(std::to_string(frame->first+1)+" / "+std::to_string(v.options.size())+" | PgUp / PgDn",1);
        for(std::size_t i=frame->first;i<v.options.size()&&y+h<=bottom;++i)line(std::to_string(i+1)+". "+v.options[i],4);
        font->SetColor(old);return true;
    }
};
}
