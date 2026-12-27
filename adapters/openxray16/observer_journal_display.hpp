#pragma once
#include "observer_journal_view.hpp"
#include <cstdio>
#include "oxrmp/endpoint.hpp"
#include "xrEngine/GameFont.h"
#include "xrEngine/xr_input.h"
#include "xrEngine/StringTable/StringTable.h"
#include "xrUICore/ui_base.h"
#include "xrUICore/FontManager/FontManager.h"

namespace oxrmp::observer_journal_display {
// Owned by the verified serverless Viewer. Owner thread updates before render;
// no game HUD, task manager, stock actor, input handler or Lua is accessed.
class View {
    JournalPtr book_;Lines lines_;Paged paged_;bool ru_{};
    native_quest_markers::View markers_;
    std::optional<native_guest_actor::View> position_;
    static bool russian(){auto lang=StringTable().GetCurrentLanguage();const char* l=lang.c_str();if(!l)return false;
        const std::string_view s(l);return s=="ru"||s=="rus"||s=="russian"||s=="Russian";}
public:
    void clear(){book_.reset();markers_.reset();position_.reset();lines_.clear();paged_.clear();}
    bool visible()const noexcept{return paged_.visible();}
    bool key(int key){
        using A=journal_view::Action;A action=A::none;
        switch(key){
        case SDL_SCANCODE_J:action=A::toggle;break;
        case SDL_SCANCODE_ESCAPE:action=A::back;break;
        case SDL_SCANCODE_UP:action=A::previous;break;
        case SDL_SCANCODE_DOWN:action=A::next;break;
        case SDL_SCANCODE_PAGEUP:action=A::page_up;break;
        case SDL_SCANCODE_PAGEDOWN:action=A::page_down;break;
        case SDL_SCANCODE_HOME:action=A::first;break;
        case SDL_SCANCODE_END:action=A::last;break;
        case SDL_SCANCODE_RETURN:case SDL_SCANCODE_KP_ENTER:action=A::details;break;
        }
        return paged_.press(action);
    }
    void update(const Endpoint& peer,const bootstrap::Offer& verified){update(peer.dropin_journal_view(verified));}
    // Shared presentation for the same verified complete host edition over
    // either legacy observer or authenticated active native LAN role.
    void update(JournalPtr next){
        if(!observer_journal_display::live(next))next.reset();const bool ru=russian();
        if(next==book_&&!lines_.empty()&&ru==ru_)return;
        if(next!=book_)markers_.reset();
        if(next!=book_)position_.reset();
        book_=next;ru_=ru;lines_=lines(book_,ru_);paged_.update(next);
    }
    void update_markers(native_quest_markers::View next,
                        const std::optional<native_guest_actor::View>& position={},
                        const std::optional<native_guest_role::Frame>& role={}){
        position_.reset();
        markers_=next&&native_quest_markers::edition_header(*next,book_)?std::move(next):native_quest_markers::View{};
        if(!markers_||!position||!role||!native_guest_actor::valid(*position)||!native_guest_role::valid(*role)||
           role->op!=native_guest_role::Op::grant||!native_quest_markers::follows(markers_->ack,*role)||
           !(role->scope.token==position->offer)||role->scope.grant!=position->grant||role->scope.world!=position->world||
           !(role->scope.identity==native_guest_actor::game_identity(*position))||role->scope.actor_sequence>position->sequence)return;
        position_=position;
    }
    float draw(float compact_top=54.f,unsigned compact_limit=UINT32_MAX){
        auto* font=UI().Font().pFontLetterica18Russian;
        if(!font||Device.dwWidth<160||Device.dwHeight<120)return compact_top;
        const auto old=font->GetColor();font->SetColor(0xffe6d9ba);
        const float h=std::max(14.f,font->CurrentHeight_()+3.f);float y=paged_.visible()?54.f:compact_top;
        const bool multi=font->IsMultibyte();
        auto width=[&](std::string_view t){const auto bytes=journal_view::font_bytes(t,multi,ru_);return font->SizeOf_(bytes.c_str());};
        if(paged_.visible()){
            const auto slots=std::size_t(std::max(1.f,(float(Device.dwHeight)-y-18.f)/h));
            std::string target;
            if(slots>=3)if(const auto* chosen=paged_.selected())
                if(const auto* marker=native_quest_markers::selected(markers_,book_,*chosen)){
                    // Coordinates of the stock host map point in metres, not
                    // a local task, navigable path or safe arrival assertion.
                    char coords[96]{};
                    std::snprintf(coords,sizeof(coords)," X %.1f / Z %.1f",double(marker->x_cm)/100.,double(marker->z_cm)/100.);
                    target=std::string(journal_view::tr(ru_,"Host map target",u8"Цель на карте хоста"))+coords+
                        journal_view::tr(ru_," m",u8" м");
                    if(position_){
                        const auto& body=position_->body;
                        const auto g=map_guidance(body.position[0],body.position[2],body.yaw,marker->x_cm,marker->z_cm);
                        constexpr const char* en[]={"ahead","ahead-right","right","behind-right","behind","behind-left","left","ahead-left","nearby"};
                        constexpr std::array ru{u8"впереди",u8"впереди справа",u8"справа",u8"сзади справа",u8"сзади",u8"сзади слева",u8"слева",u8"впереди слева",u8"рядом"};
                        char distance[32]{};
                        std::snprintf(distance,sizeof(distance)," | %.0f",g.metres);
                        target=std::string(journal_view::tr(ru_,"Host map target",u8"Цель хоста"))+distance+
                            journal_view::tr(ru_," m straight, ",u8" м по прямой, ")+journal_view::tr(ru_,en[g.sector],ru[g.sector])+coords;
                    }
                }
            const auto page=paged_.page(ru_,float(Device.dwWidth)*.85f,slots-(target.empty()?0:1),width);
            for(const auto& row:page.lines){
                font->SetColor(row.ink==journal_view::Ink::heading?0xfff0d7a1:
                    row.ink==journal_view::Ink::focus?0xfff9f4dc:0xffe6d9ba);
                const auto bytes=journal_view::font_bytes(row.text,multi,ru_);font->Out(20,y,"%s",bytes.c_str());y+=h;
            }
            if(!target.empty()){
                font->SetColor(0xfff0d7a1);
                const auto fitted=journal_view::fit(target,float(Device.dwWidth)*.85f,width);
                const auto bytes=journal_view::font_bytes(fitted,multi,ru_);font->Out(20,y,"%s",bytes.c_str());
            }
            font->SetColor(old);return y;
        }
        unsigned drawn=0;
        for(const auto& row:lines_){
            if(drawn>=compact_limit||y+h>Device.dwHeight*.6f)break;
            const auto part=dialogue_view::wrap(row,float(Device.dwWidth)*.85f,1,width);if(part.empty())continue;
            const auto bytes=journal_view::font_bytes(part[0],multi,ru_);font->Out(20,y,"%s",bytes.c_str());y+=h;++drawn;
        }
        if(y+h<=Device.dwHeight*.65f){
            const auto hint=journal_view::fit(journal_view::tr(ru_,"J: complete host quest journal",u8"J: полный журнал заданий хоста"),float(Device.dwWidth)*.85f,width);
            const auto bytes=journal_view::font_bytes(hint,multi,ru_);font->Out(20,y,"%s",bytes.c_str());y+=h;
        }
        font->SetColor(old);return y;
    }
};
}
