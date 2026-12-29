#pragma once
#include "coop_menu_layout.hpp"
#include "xrUICore/Static/UIStatic.h"
#include "xrUICore/Buttons/UI3tButton.h"
#include "xrUICore/EditBox/UIEditBox.h"
#include "xrUICore/ui_base.h"
#include "xrEngine/GameFont.h"
#include "Include/xrRender/UIShader.h"
#include "Include/xrRender/UIRender.h"
#include <string>

namespace oxrmp::coop_menu {
// CoP's UI text can exceed its window. Use native lines (word wrapping)
// and a true per-widget clipping region, including the stock font flush.
class ClipMenuCell final {
public:
    explicit ClipMenuCell(const CUIWindow& w){Frect r;w.GetAbsoluteRect(r);UI().PushScissor(r);}
    ~ClipMenuCell(){UI().PopScissor();}
    ClipMenuCell(const ClipMenuCell&)=delete;
    ClipMenuCell& operator=(const ClipMenuCell&)=delete;
};
class MenuTextFit final {
    std::string text_;float w_{},h_{};u32 screen_w_{},screen_h_{};bool prepared_{};
public:
    void fit(CUIStatic& cell,bool title){
        const auto* raw=cell.GetText();const std::string text=raw?raw:"";const auto size=cell.GetWndSize();
        if(prepared_&&text_==text&&w_==size.x&&h_==size.y&&screen_w_==Device.dwWidth&&screen_h_==Device.dwHeight)return;
        prepared_=true;text_=text;w_=size.x;h_=size.y;screen_w_=Device.dwWidth;screen_h_=Device.dwHeight;
        auto* lines=cell.TextItemControl();lines->m_wndSize=size;
        if(text.empty())return; // do not force the stock parser on an empty multibyte line
        auto& fonts=UI().Font();
        CGameFont* candidates[]={title?fonts.pFontGraffiti32Russian:fonts.pFontLetterica18Russian,
            title?fonts.pFontGraffiti22Russian:fonts.pFontLetterica16Russian,fonts.pFontLetterica16Russian};
        for(auto* font:candidates)if(font){
            lines->SetFont(font);lines->ParseText(true);
            if(lines->GetVisibleHeight()<=size.y-2.f)break;
        }
    }
};
class MenuLabel final:public CUIStatic {
    bool title_{};MenuTextFit fit_;
public:
    explicit MenuLabel(bool title):CUIStatic("OXRMP label"),title_(title){}
    void Draw() override {ClipMenuCell clip(*this);fit_.fit(*this,title_);CUIStatic::Draw();}
};
class MenuButton final:public CUI3tButton {
    MenuTextFit fit_;
public:
    void Draw() override {ClipMenuCell clip(*this);fit_.fit(*this,false);CUI3tButton::Draw();}
};
template<class Base> class MenuEdit final:public Base {
public:
    void Draw() override {ClipMenuCell clip(*this);Base::Draw();}
    void InitCustomEdit(Fvector2 pos,Fvector2 size) override {
        const auto old=this->GetWndSize();if(old.x!=size.x||old.y!=size.y)this->m_force_update=true;
        Base::InitCustomEdit(pos,size);
    }
};
// Stock metal artwork over an opaque charcoal backing from the existing
// stock solid UI shader. No replacement menu art, fonts or music assets.
class MenuFrame final:public CUIStatic {
    ui_shader flat_;
public:
    MenuFrame():CUIStatic("OXRMP frame"){}
    void DrawTexture() override {
        if(flat_&&!flat_->inited())flat_->create("hud" DELIMITER "crosshair");
        if(GEnv.UIRender&&flat_&&flat_->inited()){
            Frect r;GetAbsoluteRect(r);Fvector2 lt,rb;UI().ClientToScreenScaled(lt,r.x1,r.y1);UI().ClientToScreenScaled(rb,r.x2,r.y2);
            auto& render=*GEnv.UIRender;render.SetShader(*flat_);render.StartPrimitive(6,IUIRender::ptTriList,UI().m_currentPointType);
            const auto p=[&](float x,float y){render.PushPoint(x,y,0,0xff161710u,0,0);};
            p(lt.x,lt.y);p(rb.x,lt.y);p(lt.x,rb.y);p(rb.x,lt.y);p(rb.x,rb.y);p(lt.x,rb.y);render.FlushPrimitive();
        }
        CUIStatic::DrawTexture();
    }
};
}
