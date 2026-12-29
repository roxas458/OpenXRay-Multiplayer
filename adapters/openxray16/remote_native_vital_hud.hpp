#pragma once
#include "remote_native_scope_mask.hpp"
#include "xrUICore/ProgressBar/UIProgressBar.h"

namespace oxrmp::remote_native_vital_hud {
using remote_native_optic::XmlWitness;
using remote_native_optic::parse_original;
using remote_native_optic::installed_atlas;
using remote_native_optic::same_rect;
// The mounted original CoP normal/wide panel and its installed texture map.
// Nothing from a retail UI resource is distributed with the engine.
inline constexpr XmlWitness normal_hud{"ui" DELIMITER "maingame.xml",9858,
    "91871974baecc12d9841e5d5d67cb4527f5a5ef036969f12b6d25605bb4b6442"};
inline constexpr XmlWitness wide_hud{"ui" DELIMITER "maingame_16.xml",11104,
    "8b6a3f71155634f97407bbb30b82da5a936847193a37f6b9816a0d6732d0b6e0"};
inline constexpr XmlWitness atlas_hud{"ui" DELIMITER "textures_descr" DELIMITER "ui_actor_hint_wnd.xml",9091,
    "003f258f5b602b8b1522f19b913f61e0f8d2959a4fc2ec3b30034cd770b54964"};
inline constexpr const char* atlas_file=R"(ui\ui_actor_hint_wnd)";
inline constexpr std::array<const char*,3> ids{{"ui_inGame2_Patroni_HUD_main_window", "ui_inGame2_Patroni_HUD_red_bar", "ui_inGame2_Patroni_HUD_blue_bar"}};
class VitalHud final:public pureUIReset{
    using Clock=std::chrono::steady_clock;
    struct Delete {void operator()(CUIWindow* root)const noexcept{if(root)xr_delete(root);}};
    std::unique_ptr<CUIWindow,Delete> root_;
    CUIStatic* back_{};CUIProgressBar* hp_{};CUIProgressBar* power_{};CUIStatic* ammo_{};
    std::array<Frect,3> crops_{};
    std::optional<u32> frame_;
    Clock::time_point retry_after_{};
    unsigned width_{},height_{};bool registered_{};
    static bool default_ui()noexcept{
        return UI_PATH&&UI_PATH_WITH_DELIMITER&&std::string_view(UI_PATH)==UI_PATH_DEFAULT&&
            std::string_view(UI_PATH_WITH_DELIMITER)==UI_PATH_DEFAULT_WITH_DELIMITER;
    }
    void forget()noexcept{frame_.reset();root_.reset();back_=nullptr;hp_=power_=nullptr;ammo_=nullptr;width_=height_=0;retry_after_={};}
    bool current(){
        if(!root_||!back_||!hp_||!power_||!ammo_||!default_ui()||!GEnv.UI||!g_statHint||!GEnv.UIRender||!Device.b_is_Ready||
           root_->GetChildNum()!=4||!UI().Font().pFontGraffiti32Russian||ammo_->GetFont()!=UI().Font().pFontGraffiti32Russian||width_!=Device.dwWidth||height_!=Device.dwHeight)return false;
        const std::array<CUIStatic*,3> sprites{{back_,&hp_->m_UIProgressItem,&power_->m_UIProgressItem}};
        for(unsigned i=0;i<sprites.size();++i){
            TEX_INFO live;auto* item=sprites[i];
            if(!item||!item->GetShader()||!item->GetShader()->inited()||!CUITextureMaster::FindItem(shared_str(ids[i]),live)||
               !live.file.c_str()||std::string_view(live.file.c_str())!=atlas_file||!same_rect(live.rect,crops_[i])||
               !same_rect(item->GetTextureRect(),crops_[i]))return false;
        }
        return true;
    }
    bool build(){
        if(!default_ui()||!Device.b_is_Ready||!GEnv.UI||!g_statHint||!GEnv.UIRender||!Device.dwWidth||!Device.dwHeight||!UI().Font().pFontGraffiti32Russian)return false;
        CUIXml xml,atlas;
        const auto selected=xml.correct_file_name(UI_PATH_DEFAULT,"maingame.xml");
        const bool wide=selected.c_str()&&std::string_view(selected.c_str())=="maingame_16.xml";
        if(!wide&&(!selected.c_str()||std::string_view(selected.c_str())!="maingame.xml"))return false;
        if(!parse_original(xml,wide?wide_hud:normal_hud)||!parse_original(atlas,atlas_hud))return false;
        std::array<Frect,3> rects{};
        for(unsigned i=0;i<rects.size();++i)if(!installed_atlas(atlas,ids[i],atlas_file,rects[i]))return false;
        std::unique_ptr<CUIWindow,Delete> candidate(xr_new<CUIWindow>("OXRMP original vital HUD"));
        if(!candidate||!CUIXmlInit::InitWindow(xml,"hud_states",0,candidate.get(),false))return false;
        const auto node=xml.NavigateToNode("hud_states",0);if(!node)return false;
        xml.SetLocalRoot(node);
        // Same stock child topology as CUIHudStatesWnd; no stock game UI,
        // actor lookup, active-item update, zone manager or story callback.
        const auto attach=[&](auto* child){child->SetAutoDelete(true);candidate->AttachChild(child);return child;};
        auto* back=attach(xr_new<CUIStatic>("OXRMP original vital HUD sprite"));
        if(!CUIXmlInit::InitStatic(xml,"back",0,back,false))return false;
        auto* hp=attach(xr_new<CUIProgressBar>());
        auto* power=attach(xr_new<CUIProgressBar>());
        if(!CUIXmlInit::InitProgressBar(xml,"progress_bar_health",0,hp,false)||
           !CUIXmlInit::InitProgressBar(xml,"progress_bar_stamina",0,power,false))return false;
        auto* ammo=attach(xr_new<CUIStatic>("OXRMP original vital HUD sprite"));
        if(!CUIXmlInit::InitStatic(xml,"static_cur_ammo",0,ammo,false)||ammo->GetFont()!=UI().Font().pFontGraffiti32Russian||candidate->GetChildNum()!=4)return false;
        const std::array<CUIStatic*,3> sprites{{back,&hp->m_UIProgressItem,&power->m_UIProgressItem}};
        for(unsigned i=0;i<sprites.size();++i)if(!sprites[i]->GetShader()||!sprites[i]->GetShader()->inited()||
           !same_rect(sprites[i]->GetTextureRect(),rects[i]))return false;
        if(hp->GetRange_min()!=0||hp->GetRange_max()!=100||power->GetRange_min()!=0||power->GetRange_max()!=100)return false;
        ammo->SetText("");candidate->Show(true);candidate->Enable(false);
        root_=std::move(candidate);back_=back;hp_=hp;power_=power;ammo_=ammo;crops_=rects;width_=Device.dwWidth;height_=Device.dwHeight;
        if(!registered_){Device.seqUIReset.Add(this);registered_=true;}
        return true;
    }
public:
    ~VitalHud(){clear();}
    void OnUIReset()override{forget();}
    void clear()noexcept{forget();if(registered_){Device.seqUIReset.Remove(this);registered_=false;}}
    void disarm()noexcept{frame_.reset();}
    bool prepare(std::uint16_t hp,const native_guest_action::Outcome& value){
        disarm();
        if(!hp||hp>1000||!native_guest_action::valid(value)||!value.metabolism||!value.weapon.known)return false;
        if(root_&&!current())forget();
        const auto now=Clock::now();
        if(!root_){if(now<retry_after_)return false;if(!build()){retry_after_=now+std::chrono::seconds(1);return false;}}
        // Actual signed own condition and installed solved-body HP, in the
        // same 0..100 scale as stock. Never infer power from motion or max.
        const float stamina=managed_wound::value(value.metabolism->power_bits);
        hp_->ForceSetProgressPos(std::ceil(float(hp)*3.5f)/35.f);
        power_->ForceSetProgressPos(std::ceil(stamina*3500.f)/35.f);
        const bool held=value.weapon.present&&value.weapon.hand;
        const auto rounds=held?std::to_string(value.weapon.rounds):std::string{};
        ammo_->SetText(rounds.c_str());ammo_->Show(held);
        frame_=Device.dwFrame;return true;
    }
    bool draw(bool focus){
        if(!frame_||*frame_!=Device.dwFrame||!focus||!g_bRendering||!current())return false;
        root_->Update();root_->Draw();frame_.reset();return true;
    }
};
}
