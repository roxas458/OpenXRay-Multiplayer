#pragma once
#include "oxrmp/remote_native_bag.hpp"
#include "oxrmp/remote_native_gift.hpp"
#include "oxrmp/remote_native_party.hpp"
#include "xrEngine/xr_input.h"
#include "observer_action_display.hpp"
#include "ui/UIInventoryUtilities.h"
#include "xrUICore/Static/UIStatic.h"
#include "xrEngine/StringTable/StringTable.h"
#include "xrEngine/xr_level_controller.h"

// Presentation-only first native private bag reader. The prepared remote
// scene does not run CUIActorMenu with a live stock inventory owner. Do NOT
// copy actor0 inventory or give UI a fabricated CInventoryItem pointer.
// Draw original installed equipment atlas icons and names, not altered
// icons/assets/stats. The exact medkit context action now submits a typed
// owner request. Stock CUIActorMenu mutation remains untouched.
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
    std::vector<remote_native_gift::Target> targets_,offered_;
    std::optional<remote_native_gift::Choice> intent_;
    std::uint64_t context_edition_{};
    std::uint16_t logical_{};
    float cursor_x_=220.f,cursor_y_=185.f;
    bool waiting_{},local_refused_{};
    remote_native_gift::Status result_{};
    void clear_context()noexcept{offered_.clear();logical_=0;context_edition_=0;}

public:
    bool visible()const noexcept{return shown_;}
    void close()noexcept{shown_=false;page_=0;view_.reset();clear_context();targets_.clear();intent_.reset();waiting_=local_refused_=false;result_={};}
    void suspend()noexcept{view_.reset();} // retain page index across a normal fresh readback
    void update(std::optional<remote_native_bag::View> view){
        if(!shown_){view_.reset();return;}
        if(!view||!remote_native_bag::valid(view->image)){view_.reset();page_=0;clear_context();return;}
        if(context_edition_&&context_edition_!=view->edition)clear_context();
        view_=std::move(view);
        const auto count=(view_->image.rows.size()+page_size-1)/page_size;
        if(!count||page_>=count)page_=count?count-1:0;
    }
    void update_targets(const std::shared_ptr<const remote_live_scene::PartyProjection>& party,const corpse_pose::Position& own){
        targets_.clear();if(!shown_||!party||!party->poses)return;
        // Already signed complete actual native other-role pose census. Only
        // display nearby rows; authoritative host repeats native reach.
        for(const auto& row:party->poses->frame.rows){
            const auto stamp=party->stamps.find(row.visual);if(stamp==party->stamps.end()||corpse_pose::distance_cm2(own,row.cm)>40000u)continue;
            const auto& t=stamp->second;remote_native_gift::Target target{t.slot,t.birth,t.role};
            if(remote_native_gift::valid(target))targets_.push_back(target);
        }
        std::sort(targets_.begin(),targets_.end(),[](const auto& a,const auto& b){return a.slot<b.slot;});
    }
    void move(int x,int y)noexcept{
        if(!shown_||!Device.dwWidth||!Device.dwHeight)return;
        cursor_x_=std::clamp(cursor_x_+float(x)*UI_BASE_WIDTH/Device.dwWidth,0.f,UI_BASE_WIDTH-1.f);
        cursor_y_=std::clamp(cursor_y_+float(y)*UI_BASE_HEIGHT/Device.dwHeight,0.f,UI_BASE_HEIGHT-1.f);
    }
    void mouse(int key){
        if(!shown_)return;
        if(key==MOUSE_2){
            clear_context();
            if(waiting_||intent_||!view_||targets_.empty()||cursor_x_<150.f||cursor_x_>650.f||cursor_y_<155.f||cursor_y_>=675.f)return;
            const auto selected=page_*page_size+std::size_t((cursor_y_-155.f)/65.f);
            if(selected>=view_->image.rows.size())return;
            const auto& row=view_->image.rows[selected];
            if(!remote_native_gift::selectable(view_->image,row.id))return;
            logical_=row.id;context_edition_=view_->edition;offered_=targets_;return;
        }
        if(key!=MOUSE_1||!logical_||!view_||waiting_||intent_)return;
        if(cursor_x_<675.f||cursor_x_>1000.f||cursor_y_<175.f){clear_context();return;}
        const auto n=std::size_t((cursor_y_-175.f)/38.f);
        if(n>=offered_.size()||context_edition_!=view_->edition||
           std::find(targets_.begin(),targets_.end(),offered_[n])==targets_.end()||
           !remote_native_gift::selectable(view_->image,logical_)){clear_context();return;}
        intent_=remote_native_gift::Choice{view_->serial,view_->edition,logical_,offered_[n]};clear_context();
    }
    std::optional<remote_native_gift::Choice> take(){
        auto one=intent_;intent_.reset();return one;
    }
    void submitted(bool sent)noexcept{waiting_=sent;local_refused_=!sent;result_={};}
    void response(std::optional<remote_native_gift::Status> status)noexcept{
        if(waiting_&&status&&*status!=remote_native_gift::Status::none){waiting_=false;result_=*status;local_refused_=false;}
    }
    bool key(int key){
        if(IsBinded(kINVENTORY,key)){if(shown_)close();else{shown_=true;page_=0;}return true;}
        if(!shown_)return false;
        if(key==SDL_SCANCODE_ESCAPE){if(logical_){clear_context();return true;}close();return true;}
        if(key==SDL_SCANCODE_LEFT&&page_){--page_;clear_context();}
        if(key==SDL_SCANCODE_RIGHT&&view_&&(page_+1)*page_size<view_->image.rows.size()){++page_;clear_context();}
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
        line(150.f*sx,75.f*sy,journal_view::tr(ru,"Personal inventory (host readback)",u8"Личный инвентарь (данные хоста)"));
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
        using S=remote_native_gift::Status;
        if(waiting_)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Waiting for host transfer receipt",u8"Ожидаем подтверждение передачи от хоста"));
        else if(result_==S::applied)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Medkit transferred",u8"Медкомплект передан"));
        else if(result_==S::recovery)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Transfer unresolved. Restore shared checkpoint",u8"Передача не подтверждена. Восстановите общее сохранение"));
        else if(result_==S::denied)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Transfer refused; item not moved",u8"Передача отклонена; предмет не перемещён"));
        else if(local_refused_)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Transfer not sent",u8"Запрос передачи не отправлен"));
        else if(!targets_.empty())line(150.f*sx,729.f*sy,journal_view::tr(ru,"Right-click an ordinary medkit to transfer",u8"ПКМ по обычному медкомплекту: передать"));
        if(logical_&&view_&&view_->edition==context_edition_){
            font->SetColor(0xffb0e6cb);
            for(std::size_t n=0;n<offered_.size();++n){
                if(std::find(targets_.begin(),targets_.end(),offered_[n])==targets_.end())continue;
                const auto label=std::string(journal_view::tr(ru,"Transfer to player P",u8"Передать игроку P"))+std::to_string(offered_[n].slot);
                line(675.f*sx,(175.f+38.f*n)*sy,label);
            }
        }
        font->SetColor(0xffffffff);font->Out(cursor_x_*sx,cursor_y_*sy,"%s","+");
        font->SetColor(old);
    }
};
}
