#pragma once
#include "observer_action_panel.hpp"
#include "journal_view.hpp"
#include "dialogue_view.hpp"
#include "xrEngine/GameFont.h"
#include "xrEngine/StringTable/StringTable.h"
#include "xrUICore/ui_base.h"
#include "xrUICore/FontManager/FontManager.h"
namespace oxrmp::observer_action_display {
inline bool russian(){
    auto lang=StringTable().GetCurrentLanguage();const char* l=lang.c_str();
    if(!l)return false;
    const std::string_view s(l);
    return s=="ru"||s=="rus"||s=="russian"||s=="Russian";
}
inline void draw(const static_surface::ActionPanel& panel,bool read_only=false,float reserve_right=0.f){
    auto* font=UI().Font().pFontLetterica18Russian;
    if(!font||Device.dwWidth<320||Device.dwHeight<240)return;
    const bool ru=russian();const auto lines=panel.lines(ru,read_only);
    if(lines.empty())return;
    // Leave the canonical journal its existing left/top space (60% height).
    // Only bounded enum-derived text, no stock game HUD or inventory widgets.
    const float available=float(Device.dwWidth)-reserve_right-40.f;
    if(available<160.f)return;
    const float w=std::min(570.f,std::min(float(Device.dwWidth)*.88f,available));
    const float x=float(Device.dwWidth)-reserve_right-w-20.f;
    const float h=std::max(14.f,font->CurrentHeight_()+3.f);
    float y=std::max(float(Device.dwHeight)*.64f,float(Device.dwHeight)-h*8.f-12.f);
    const bool multi=font->IsMultibyte();const auto old=font->GetColor();font->SetColor(0xffe6d9ba);
    auto width=[&](std::string_view t){const auto bytes=journal_view::font_bytes(t,multi,ru);return font->SizeOf_(bytes.c_str());};
    for(const auto& row:lines)for(const auto& part:dialogue_view::wrap(row,w,2,width)){
        if(y+h>Device.dwHeight-8.f)break;
        const auto bytes=journal_view::font_bytes(part,multi,ru);
        font->Out(x,y,"%s",bytes.c_str());y+=h;
    }
    font->SetColor(old);
}
}
