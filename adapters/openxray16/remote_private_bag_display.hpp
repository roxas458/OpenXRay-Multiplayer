#pragma once
#include "oxrmp/remote_native_bag.hpp"
#include "observer_action_display.hpp"
#include "ui/UIInventoryUtilities.h"
#include "xrUICore/Static/UIStatic.h"
#include "xrEngine/StringTable/StringTable.h"
#include "xrEngine/xr_level_controller.h"

// Presentation-only first native private bag reader. The prepared remote
// scene does not run CUIActorMenu with a live stock inventory owner. Do NOT
// copy actor0 inventory or give UI a fabricated CInventoryItem pointer.
// Draw original installed equipment atlas icons and names, not altered
// icons/assets/stats. Stock CUIActorMenu mutation remains untouched.
namespace oxrmp::remote_bag_display {
inline const char* section(personal::Kind kind)noexcept{
    switch(kind){
    case personal::Kind::medkit:return "medkit";case personal::Kind::bandage:return "bandage";
    case personal::Kind::antirad:return "antirad";case personal::Kind::bread:return "bread";
    case personal::Kind::sausage:return "kolbasa";case personal::Kind::tin:return "conserva";
    case personal::Kind::pm:return "wpn_pm";case personal::Kind::ammo9x18:return "ammo_9x18_fmj";
    case personal::Kind::jacket:return "novice_outfit";case personal::Kind::echo:return "detector_simple";
    case personal::Kind::medusa:return "af_medusa";
    }
    return nullptr;
}
inline std::optional<Frect> icon_rect(const char* sect){
    if(!pSettings||!sect||!pSettings->section_exist(sect))return {};
    for(const auto* key:{"inv_grid_x","inv_grid_y","inv_grid_width","inv_grid_height"})
        if(!pSettings->line_exist(sect,key))return {};
    const auto x=pSettings->r_u32(sect,"inv_grid_x"),y=pSettings->r_u32(sect,"inv_grid_y"),
        w=pSettings->r_u32(sect,"inv_grid_width"),h=pSettings->r_u32(sect,"inv_grid_height");
    if(x>=128||y>=128||!w||!h||w>16||h>16||x+w>128||y+h>128)return {};
    Frect rect;rect.set(50.f*x,50.f*y,50.f*(x+w),50.f*(y+h));return rect; // stock atlas cell size
}
class Page final{
    bool shown_{};
    std::size_t page_{};
    std::optional<remote_native_bag::View> view_;
    static constexpr std::size_t page_size=8;
public:
    bool visible()const noexcept{return shown_;}
    void close()noexcept{shown_=false;page_=0;view_.reset();}
    void suspend()noexcept{view_.reset();} // retain page index across a normal fresh readback
    void update(std::optional<remote_native_bag::View> view){
        if(!shown_){view_.reset();return;}
        if(!view||!remote_native_bag::valid(view->image)){view_.reset();page_=0;return;}
        view_=std::move(view);
        const auto count=(view_->image.rows.size()+page_size-1)/page_size;
        if(!count||page_>=count)page_=count?count-1:0;
    }
    bool key(int key){
        if(IsBinded(kINVENTORY,key)){if(shown_)close();else{shown_=true;page_=0;}return true;}
        if(!shown_)return false;
        if(key==SDL_SCANCODE_ESCAPE){close();return true;}
        if(key==SDL_SCANCODE_LEFT&&page_)--page_;
        if(key==SDL_SCANCODE_RIGHT&&view_&&(page_+1)*page_size<view_->image.rows.size())++page_;
        return true;
    }
    void draw(CGameFont* font)const{
        if(!shown_||!font||Device.dwWidth<640||Device.dwHeight<480)return;
        const bool ru=observer_action_display::russian(),multi=font->IsMultibyte();
        const auto old=font->GetColor();font->SetColor(0xffe6d9ba);
        auto line=[&](float x,float y,const std::string& value){
            const auto bytes=journal_view::font_bytes(value,multi,ru);font->Out(x,y,"%s",bytes.c_str());
        };
        // Original UI uses 1024x768 virtual coordinates for atlas widgets;
        // CGameFont takes the actual screen coordinates.
        const float sx=float(Device.dwWidth)/UI_BASE_WIDTH,sy=float(Device.dwHeight)/UI_BASE_HEIGHT;
        line(150.f*sx,75.f*sy,journal_view::tr(ru,"Personal inventory (host readback, read-only)",u8"Личный инвентарь (данные хоста, только просмотр)"));
        if(!view_){line(150.f*sx,112.f*sy,journal_view::tr(ru,"Waiting for a complete inventory edition",u8"Ожидаем полный снимок инвентаря"));font->SetColor(old);return;}
        const auto& image=view_->image;const float weight=managed_wound::value(image.weight_bits);
        const auto money=std::to_string(image.money)+journal_view::tr(ru," RU  |  ",u8" руб.  |  ")+
            std::to_string(std::uint32_t(weight*100.f+.5f)/100u)+"."+std::to_string(std::uint32_t(weight*100.f+.5f)%100u/10u)+
            journal_view::tr(ru," kg",u8" кг");
        line(150.f*sx,108.f*sy,money);
        const auto total=(image.rows.size()+page_size-1)/page_size;
        CUIStatic icon("OXRMP native inventory icon");icon.SetShader(InventoryUtilities::GetEquipmentIconsShader());icon.SetStretchTexture(true);icon.TextureOn();
        for(std::size_t n=page_*page_size,j=0;n<image.rows.size()&&j<page_size;++n,++j){
            const auto& row=image.rows[n];const auto* sect=section(row.kind);const float y=155.f+65.f*j;
            const auto rect=icon_rect(sect);
            if(rect){
                const float scale=(std::min)(104.f/rect->width(),48.f/rect->height());
                icon.SetTextureRect(*rect);icon.SetWndPos(Fvector2().set(150.f,y));
                icon.SetWndSize(Fvector2().set(rect->width()*scale,rect->height()*scale));icon.DrawTexture();
            }
            // Native installed localized inv_name; no script or native item
            // object constructed, no fake weight, cost, upgrade or tooltip.
            if(sect&&pSettings&&pSettings->section_exist(sect)&&pSettings->line_exist(sect,"inv_name")){
                const auto name=StringTable().translate(pSettings->r_string(sect,"inv_name"));
                if(name.c_str())font->Out(272.f*sx,(y+2.f)*sy,"%s",name.c_str());
            }else if(sect)font->Out(272.f*sx,(y+2.f)*sy,"%s",sect);
            std::string details="x"+std::to_string(row.count);
            if(row.kind==personal::Kind::pm)details+=" | "+std::to_string(row.rounds)+"/8";
            if(row.condition_bits)details+=" | "+std::to_string((row.condition+5u)/10u)+"%";
            if(row.id==image.hand||row.id==image.outfit||row.id==image.detector)
                details+=" | "+std::string(journal_view::tr(ru,"equipped",u8"экипировано"));
            line(272.f*sx,(y+29.f)*sy,details);
        }
        if(image.rows.empty())line(150.f*sx,165.f*sy,journal_view::tr(ru,"Backpack empty",u8"Рюкзак пуст"));
        line(150.f*sx,695.f*sy,std::to_string(page_+1)+"/"+std::to_string(total?total:1)+
            journal_view::tr(ru,"  |  Left / Right: page   Esc: close",u8"  |  Влево / вправо: страница   Esc: закрыть"));
        font->SetColor(old);
    }
};
}
