#pragma once
#include "remote_native_scope_mask.hpp"
#include "xrEngine/StringTable/StringTable.h"

namespace oxrmp::remote_native_pda {
using remote_native_optic::XmlWitness;
using remote_native_optic::parse_original;
using remote_native_optic::installed_atlas;
using remote_native_optic::same_rect;
// Exact original installed CoP PDA layout and background aliases, without
// creating a stock task manager or a synthetic local story object.
inline constexpr XmlWitness pda_normal{"ui" DELIMITER "pda.xml",2861,
    "ff384511d146be4fb9211c6a3f7cde1a903ef7c5db136afe6bd8036b7c70246c"};
inline constexpr XmlWitness pda_wide{"ui" DELIMITER "pda_16.xml",3271,
    "b0b15a0d348049f23203a3b6681ff14fd894b98c484cf1ef002d5507624f9ec7"};
inline constexpr XmlWitness pda_atlas{"ui" DELIMITER "textures_descr" DELIMITER "ui_actor_pda.xml",16422,
    "9a825b4beec0330a756e52f6835b5a424357f855885ee005a1ef016933b7058b"};
inline constexpr XmlWitness widescreen_atlas{"ui" DELIMITER "textures_descr" DELIMITER "ui_actor_menu.xml",4106,
    "2bef83bc4f7c9ef04974e645b01bcf4bc2f6a76ffebb3c55a864ede1c629112c"};
inline constexpr std::array<const char*,3> ids{{"ui_inGame2_pda_texture","ui_inGame2_widescreen_sidepanels_right","ui_inGame2_widescreen_sidepanels_left"}};
inline constexpr std::array<const char*,3> atlases{{R"(ui\ui_actor_pda)",R"(ui\ui_actor_widescreen_sidepanels)",R"(ui\ui_actor_widescreen_sidepanels)"}};
class Frame final:public pureUIReset{
    using Clock=std::chrono::steady_clock;
    struct Delete {void operator()(CUIWindow* root)const noexcept{if(root)xr_delete(root);}};
    std::unique_ptr<CUIWindow,Delete> root_;
    CUIStatic* background_{};CUIStatic* caption_{};CUIStatic* clock_{};
    std::array<Frect,3> crops_{};Frect content_{};
    std::optional<u32> frame_;Clock::time_point retry_after_{};
    unsigned width_{},height_{},count_{};bool registered_{};
    static bool default_ui()noexcept{return UI_PATH&&UI_PATH_WITH_DELIMITER&&std::string_view(UI_PATH)==UI_PATH_DEFAULT&&
        std::string_view(UI_PATH_WITH_DELIMITER)==UI_PATH_DEFAULT_WITH_DELIMITER;}
    void forget()noexcept{frame_.reset();root_.reset();background_=caption_=clock_=nullptr;width_=height_=count_=0;retry_after_={};}
    bool sprites_current(CUIStatic& background,unsigned count,const std::array<Frect,3>& crops){
        if(count!=1&&count!=3)return false;
        if(background.GetChildNum()!=count-1)return false;
        const auto check=[&](CUIStatic& item,unsigned i){TEX_INFO live;return item.GetShader()&&item.GetShader()->inited()&&
            CUITextureMaster::FindItem(shared_str(ids[i]),live)&&live.file.c_str()&&std::string_view(live.file.c_str())==atlases[i]&&
            same_rect(crops[i],live.rect)&&same_rect(item.GetTextureRect(),crops[i]);};
        if(!check(background,0))return false;
        unsigned n=1;for(auto* child:background.GetChildWndList()){
            auto* item=smart_cast<CUIStatic*>(child);if(!item||n>=count||!check(*item,n++))return false;
        }
        return n==count;
    }
    bool current(){
        if(!root_||!background_||!caption_||!clock_||root_->GetChildNum()!=3||!default_ui()||!GEnv.UI||!g_statHint||!GEnv.UIRender||!Device.b_is_Ready||
           width_!=Device.dwWidth||height_!=Device.dwHeight||!UI().Font().pFontLetterica16Russian||caption_->GetFont()!=UI().Font().pFontLetterica16Russian||!UI().Font().pFontLetterica18Russian||clock_->GetFont()!=UI().Font().pFontLetterica18Russian)return false;
        return sprites_current(*background_,count_,crops_);
    }
    bool build(){
        if(!default_ui()||!GEnv.UI||!g_statHint||!GEnv.UIRender||!Device.b_is_Ready||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||
           !Device.dwWidth||!Device.dwHeight||!UI().Font().pFontLetterica16Russian)return false;
        CUIXml xml,atlas,side;
        const auto selected=xml.correct_file_name(UI_PATH_DEFAULT,"pda.xml");
        const bool wide=selected.c_str()&&std::string_view(selected.c_str())=="pda_16.xml";
        if(!wide&&(!selected.c_str()||std::string_view(selected.c_str())!="pda.xml"))return false;
        if(!parse_original(xml,wide?pda_wide:pda_normal)||!parse_original(atlas,pda_atlas)||(wide&&!parse_original(side,widescreen_atlas)))return false;
        const unsigned count=wide?3u:1u;std::array<Frect,3> rects{};
        for(unsigned i=0;i<count;++i)if(!installed_atlas(i?side:atlas,ids[i],atlases[i],rects[i]))return false;
        std::unique_ptr<CUIWindow,Delete> candidate(xr_new<CUIWindow>("OXRMP original PDA"));
        if(!candidate||!CUIXmlInit::InitWindow(xml,"main",0,candidate.get(),false))return false;
        // Construct only the original PDA background and caption. The real
        // task list below is signed host data; no inactive fake tabs/buttons.
        const auto attach=[&](const char* path){auto* child=xr_new<CUIStatic>(path);child->SetAutoDelete(true);candidate->AttachChild(child);
            return CUIXmlInit::InitStatic(xml,path,0,child,false)?child:nullptr;};
        auto* background=attach("background_static");auto* caption=attach("caption_static");auto* clock=attach("clock_wnd");
        if(!background||!caption||!clock||caption->GetFont()!=UI().Font().pFontLetterica16Russian||!UI().Font().pFontLetterica18Russian||clock->GetFont()!=UI().Font().pFontLetterica18Russian||candidate->GetChildNum()!=3||!sprites_current(*background,count,rects))return false;
        // The original noise rectangle describes the live PDA screen.
        // Reserve the header/footer; never display signed text outside it.
        if(!xml.NavigateToNode("noice_static",0))return false;
        const float x=xml.ReadAttribFlt("noice_static",0,"x"),y=xml.ReadAttribFlt("noice_static",0,"y");
        const float w=xml.ReadAttribFlt("noice_static",0,"width"),h=xml.ReadAttribFlt("noice_static",0,"height");
        Frect area;area.set(x+20.f,std::max(y+60.f,caption->GetWndRect().y2+10.f),x+w-20.f,y+h-16.f);
        if(!std::isfinite(area.x1)||!std::isfinite(area.y1)||!std::isfinite(area.x2)||!std::isfinite(area.y2)||
           area.x1<0||area.y1<0||area.x2>UI_BASE_WIDTH||area.y2>UI_BASE_HEIGHT||area.width()<300.f||area.height()<250.f)return false;
        const auto label=StringTable().translate("pda_btn_quests");
        caption->SetText(label.c_str()?label.c_str():"");clock->Show(false);candidate->Show(true);candidate->Enable(false);
        root_=std::move(candidate);background_=background;caption_=caption;clock_=clock;content_=area;crops_=rects;width_=Device.dwWidth;height_=Device.dwHeight;count_=count;
        if(!registered_){Device.seqUIReset.Add(this);registered_=true;}return true;
    }
public:
    ~Frame(){clear();}
    void OnUIReset()override{forget();}
    void clear()noexcept{forget();if(registered_){Device.seqUIReset.Remove(this);registered_=false;}}
    void disarm()noexcept{frame_.reset();if(clock_)clock_->Show(false);}
    bool prepare(){
        disarm();if(root_&&!current())forget();const auto now=Clock::now();
        if(!root_){if(now<retry_after_)return false;if(!build()){retry_after_=now+std::chrono::seconds(1);return false;}}
        frame_=Device.dwFrame;return true;
    }
    void host_clock(const native_guest_actor::GameClock& clock){
        if(!frame_||*frame_!=Device.dwFrame||!clock_||!native_guest_actor::valid(clock)||clock.paused)return;
        const auto hour=clock.game_ms/3600000u%24u,minute=clock.game_ms/60000u%60u;
        const auto label=(hour<10?"0":"")+std::to_string(hour)+":"+(minute<10?"0":"")+std::to_string(minute);
        clock_->SetText(label.c_str());clock_->Show(true);
    }
    std::optional<Frect> draw(){
        if(!frame_||*frame_!=Device.dwFrame||!g_bRendering||!current())return {};
        root_->Update();root_->Draw();frame_.reset();
        const float sx=float(Device.dwWidth)/UI_BASE_WIDTH,sy=float(Device.dwHeight)/UI_BASE_HEIGHT;
        Frect screen;screen.set(content_.x1*sx,content_.y1*sy,content_.x2*sx,content_.y2*sy);return screen;
    }
};
}
