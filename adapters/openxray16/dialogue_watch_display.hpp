#pragma once
#include "oxrmp/remote_dialogue_watch.hpp"
#include "oxrmp/snapshot_slot.hpp"
#include "dialogue_view.hpp"
#include "dialogue_card_skin.hpp"
#include "journal_view.hpp"
#include "xrEngine/GameFont.h"
#include "xrEngine/xr_input.h"
#include "xrUICore/ui_base.h"
#include "xrUICore/FontManager/FontManager.h"
#include "xrEngine/StringTable/StringTable.h"

namespace oxrmp::dialogue_watch_display {
namespace cw=remote_dialogue_watch;
struct Frame {bool joined{};std::size_t first{};std::optional<cw::Conversation> value;std::chrono::steady_clock::time_point at{};
    bool fresh(std::chrono::steady_clock::time_point now)const noexcept{
        return value&&now>=at&&now-at<cw::view_ttl;
    }
};
class View {
    Frame state_;std::optional<cw::Key> key_;SnapshotSlot<Frame> display_;bool toggle_down_{},previous_down_{},next_down_{};
    // Publishing a local scroll position is not a new conversation observation.
    void publish(){display_.store(std::make_shared<Frame>(state_));}
public:
    bool joined()const noexcept{return state_.joined;}
    std::optional<cw::Key> key()const{return key_;}
    void leave(){state_={};key_.reset();display_.store({});}
    void clear(){leave();toggle_down_=previous_down_=next_down_=false;}
    // These are display controls only; never numbered replies, stock UI
    // actions, votes, or a request to cancel the leader's conversation.
    bool input(int key,bool down,bool eligible){
        if(key==SDL_SCANCODE_F10){const bool edge=down&&!toggle_down_;toggle_down_=down;
            if(edge){if(joined())leave();else if(eligible){state_.joined=true;publish();}}return true;}
        if(key!=SDL_SCANCODE_PAGEUP&&key!=SDL_SCANCODE_PAGEDOWN)return false;
        auto& held=key==SDL_SCANCODE_PAGEUP?previous_down_:next_down_;const bool edge=down&&!held;held=down;
        if(!joined())return false;
        if(edge&&state_.fresh(std::chrono::steady_clock::now())){const auto size=state_.value->options.size();const auto old_first=state_.first;
            // Single-row scrolling makes every original offered caption
            // accessible, even at small resolutions or with long labels.
            if(key==SDL_SCANCODE_PAGEUP&&state_.first)--state_.first;
            else if(key==SDL_SCANCODE_PAGEDOWN&&state_.first+1<size)++state_.first;
            if(old_first!=state_.first)publish();}
        return true;
    }
    void update(std::optional<cw::Conversation> value){
        if(!joined())return;
        if(value&&key_&&!key_->matches(*value))value.reset();
        if(value&&!key_)key_=cw::Key{value->leader,value->agent,value->visit};
        const auto now=std::chrono::steady_clock::now();
        if((!value&&!state_.value)||(value&&state_.value&&*value==*state_.value)){
            if(value&&(now<state_.at||now-state_.at>=std::chrono::milliseconds(300))){state_.at=now;publish();}
            return;
        }
        if(value&&(!state_.value||value->edition!=state_.value->edition))state_.first=0;
        state_.value=std::move(value);state_.at=now;publish();
    }
    bool draw(CGameFont* font,bool ru,IUIShader* flat=nullptr)const{
        const auto frame=display_.load();if(!font||!GEnv.UIRender||!frame||!frame->joined||Device.dwWidth<320||Device.dwHeight<240)return false;
        const auto regions=dialogue_hud_style::managed_regions(float(Device.dwWidth),float(Device.dwHeight),
            font->CurrentHeight_()+3.f,0,true);
        const auto& g=regions.lower;
        const auto capacity=g.rows(g.top);if(!capacity)return false;
        dialogue_card_skin::Skin skin(flat);
        dialogue_card_skin::Card card(255,0xb3ad82u);
        auto line=[&](std::string_view text,unsigned rgb,std::size_t rows=1){
            return card.add(*font,ru,text,g,g.top,rgb,rows);
        };
        line(journal_view::tr(ru,"WATCH ONLY | F10 leave",u8"НАБЛЮДЕНИЕ | F10 выйти"),0xffd69au);
        card.heading();
        if(!frame->fresh(std::chrono::steady_clock::now())){
            line(journal_view::tr(ru,"No current nearby conversation. Leave and rejoin to find another.",u8"Нет текущего разговора рядом. Выйдите и подключитесь снова."),0xe2d6c6u,3);
            card.draw(skin,*font,g,g.top);return true;
        }
        const auto& v=*frame->value;
        const auto first=v.options.empty()?std::size_t(0):std::min(frame->first,v.options.size()-1);
        line(v.name+" > "+v.npc,0xffc97du);
        // Keep a visible offered caption and its scroll hint even when a
        // response is long. Page keys remain observation controls only.
        const auto reserved=v.options.empty()?0u:2u;
        auto budget=[&](unsigned cap){return capacity>card.size()+reserved?std::min<std::size_t>(cap,capacity-card.size()-reserved):0;};
        if(!v.selected.empty())line(journal_view::tr(ru,"Last accepted: ",u8"Выбрано: ")+v.selected,0xffe8d0u,budget(3));
        if(!v.reply.empty())line(v.npc+": "+v.reply,0xe3c7a6u,budget(3));
        if(!v.options.empty()){
            line(std::to_string(first+1)+" / "+std::to_string(v.options.size())+" | PgUp / PgDn",0xbbab92u);
            for(std::size_t i=first;i<v.options.size();++i)
                if(!line(std::to_string(i+1)+". "+v.options[i],0xffe8d0u,4))break;
        }
        card.draw(skin,*font,g,g.top);return true;
    }
};
}
