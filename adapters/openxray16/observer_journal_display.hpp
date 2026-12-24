#pragma once
#include "observer_journal_view.hpp"
#include "oxrmp/endpoint.hpp"
#include "xrEngine/GameFont.h"
#include "xrEngine/StringTable/StringTable.h"
#include "xrUICore/ui_base.h"
#include "xrUICore/FontManager/FontManager.h"

namespace oxrmp::observer_journal_display {
// Owned by the verified serverless Viewer. Owner thread updates before render;
// no game HUD, task manager, stock actor, input handler or Lua is accessed.
class View {
    JournalPtr book_;Lines lines_;bool ru_{};
    static bool russian(){auto lang=StringTable().GetCurrentLanguage();const char* l=lang.c_str();if(!l)return false;
        const std::string_view s(l);return s=="ru"||s=="rus"||s=="russian"||s=="Russian";}
public:
    void clear(){book_.reset();lines_.clear();}
    void update(const Endpoint& peer,const bootstrap::Offer& verified){
        const auto next=peer.dropin_journal_view(verified);const bool ru=russian();
        if(next==book_&&!lines_.empty()&&ru==ru_)return;
        book_=next;ru_=ru;lines_=lines(book_,ru_);
    }
    void draw()const{
        auto* font=UI().Font().pFontLetterica18Russian;
        if(!font||lines_.empty()||Device.dwWidth<160||Device.dwHeight<120)return;
        const auto old=font->GetColor();font->SetColor(0xffe6d9ba);
        const float h=std::max(14.f,font->CurrentHeight_()+3.f);float y=54.f;
        const bool multi=font->IsMultibyte();
        auto width=[&](std::string_view t){const auto bytes=journal_view::font_bytes(t,multi,ru_);return font->SizeOf_(bytes.c_str());};
        for(const auto& row:lines_){
            if(y+h>Device.dwHeight*.6f)break;
            const auto part=dialogue_view::wrap(row,float(Device.dwWidth)*.85f,1,width);if(part.empty())continue;
            const auto bytes=journal_view::font_bytes(part[0],multi,ru_);font->Out(20,y,"%s",bytes.c_str());y+=h;
        }
        font->SetColor(old);
    }
};
}
