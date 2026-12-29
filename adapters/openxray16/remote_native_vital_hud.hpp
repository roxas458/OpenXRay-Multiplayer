#pragma once
#include "remote_native_scope_mask.hpp"
#include "managed_pm_recipe.hpp"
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
inline constexpr std::array<const char*,6> survival_ids{{
    "ui_inGame2_circle_radiation_green","ui_inGame2_circle_radiation_yellow","ui_inGame2_circle_radiation_red",
    "ui_inGame2_circle_hunger_green","ui_inGame2_circle_hunger_yellow","ui_inGame2_circle_hunger_red"}};
inline constexpr std::array<const char*,3> pulse_ids{{"ui_slow_blinking_alpha","ui_medium_blinking_alpha","ui_fast_blinking_alpha"}};
class VitalHud final:public pureUIReset{
    using Clock=std::chrono::steady_clock;
    struct Delete {void operator()(CUIWindow* root)const noexcept{if(root)xr_delete(root);}};
    std::unique_ptr<CUIWindow,Delete> root_;
    CUIStatic* back_{};CUIProgressBar* hp_{};CUIProgressBar* power_{};CUIStatic* ammo_{};
    std::array<CUIStatic*,2> reserve_{};CUIStatic* mode_{};CUIStatic* icon_{};
    std::array<CUIStatic*,2> survival_{};
    std::array<Frect,6> survival_crops_{};std::array<bool,6> survival_ready_{};
    std::array<int,2> displayed_{{-1,-1}};
    std::array<Frect,3> crops_{};
    std::optional<u32> frame_;
    Clock::time_point retry_after_{};
    unsigned width_{},height_{};bool registered_{};
    static bool default_ui()noexcept{
        return UI_PATH&&UI_PATH_WITH_DELIMITER&&std::string_view(UI_PATH)==UI_PATH_DEFAULT&&
            std::string_view(UI_PATH_WITH_DELIMITER)==UI_PATH_DEFAULT_WITH_DELIMITER;
    }
    void forget()noexcept{frame_.reset();root_.reset();back_=nullptr;hp_=power_=nullptr;ammo_=mode_=icon_=nullptr;reserve_={};survival_={};displayed_={{-1,-1}};width_=height_=0;retry_after_={};}
    bool current(){
        if(!root_||!back_||!hp_||!power_||!ammo_||!default_ui()||!GEnv.UI||!g_statHint||!GEnv.UIRender||!Device.b_is_Ready||
           root_->GetChildNum()!=10||!survival_[0]||!survival_[1]||!reserve_[0]||!reserve_[1]||!mode_||!icon_||
           !UI().Font().pFontGraffiti19Russian||!UI().Font().pFontLetterica16Russian||
           reserve_[0]->GetFont()!=UI().Font().pFontGraffiti19Russian||reserve_[1]->GetFont()!=UI().Font().pFontGraffiti19Russian||
           mode_->GetFont()!=UI().Font().pFontLetterica16Russian||!UI().Font().pFontGraffiti32Russian||ammo_->GetFont()!=UI().Font().pFontGraffiti32Russian||width_!=Device.dwWidth||height_!=Device.dwHeight)return false;
        const std::array<CUIStatic*,3> sprites{{back_,&hp_->m_UIProgressItem,&power_->m_UIProgressItem}};
        for(unsigned i=0;i<sprites.size();++i){
            TEX_INFO live;auto* item=sprites[i];
            if(!item||!item->GetShader()||!item->GetShader()->inited()||!CUITextureMaster::FindItem(shared_str(ids[i]),live)||
               !live.file.c_str()||std::string_view(live.file.c_str())!=atlas_file||!same_rect(live.rect,crops_[i])||
               !same_rect(item->GetTextureRect(),crops_[i]))return false;
        }
        // A live UI/animation library reload must not leave the renderer
        // dereferencing an old CLAItem. No bit of gameplay depends on this.
        for(unsigned row=0;row<survival_.size();++row)if(displayed_[row]>=0&&
            !surface_live(row,unsigned(displayed_[row])))survival_icon(row,-1);
        return true;
    }
    bool alias_live(unsigned n){
        if(n>=survival_ids.size()||!survival_ready_[n])return false;
        TEX_INFO live;return CUITextureMaster::FindItem(shared_str(survival_ids[n]),live)&&live.file.c_str()&&
            std::string_view(live.file.c_str())==atlas_file&&same_rect(live.rect,survival_crops_[n]);
    }
    bool surface_live(unsigned row,unsigned n){
        if(row>=survival_.size()||n>=survival_ids.size()||n/3!=row||!survival_[row])return false;
        auto* icon=survival_[row];
        if(!alias_live(n)||!icon->GetShader()||!icon->GetShader()->inited()||!same_rect(icon->GetTextureRect(),survival_crops_[n]))return false;
        if(row)return true;
        auto* pulse=LALib.FindItem(pulse_ids[n]);return pulse&&icon->GetColorAnimation().m_lanim==pulse;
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
        const auto previous=xml.GetLocalRoot();const auto node=xml.NavigateToNode("hud_states",0);if(!node)return false;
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
        const auto label=[&](const char* path){auto* child=attach(xr_new<CUIStatic>(path));
            return CUIXmlInit::InitStatic(xml,path,0,child,false)?child:nullptr;};
        auto* fmj=label("static_fmj_ammo");auto* ap=label("static_ap_ammo");
        auto* mode=label("static_fire_mode");auto* icon=label("static_wpn_icon");
        if(!fmj||!ap||!mode||!icon||candidate->GetChildNum()!=8||!UI().Font().pFontGraffiti19Russian||!UI().Font().pFontLetterica16Russian||
           fmj->GetFont()!=UI().Font().pFontGraffiti19Russian||ap->GetFont()!=UI().Font().pFontGraffiti19Russian||
           mode->GetFont()!=UI().Font().pFontLetterica16Russian)return false;
        const std::array<CUIStatic*,3> sprites{{back,&hp->m_UIProgressItem,&power->m_UIProgressItem}};
        for(unsigned i=0;i<sprites.size();++i)if(!sprites[i]->GetShader()||!sprites[i]->GetShader()->inited()||
           !same_rect(sprites[i]->GetTextureRect(),rects[i]))return false;
        if(hp->GetRange_min()!=0||hp->GetRange_max()!=100||power->GetRange_min()!=0||power->GetRange_max()!=100)return false;
        // Both retail layouts place hud_states at the original 1024x768
        // origin. Survival indicators are top-level siblings in maingame.xml,
        // not child paths of hud_states; use their original absolute coords.
        xml.SetLocalRoot(previous);
        if(candidate->GetWndPos().x!=0.f||candidate->GetWndPos().y!=0.f||
           candidate->GetWidth()!=UI_BASE_WIDTH||candidate->GetHeight()!=UI_BASE_HEIGHT)return false;
        auto* rad=label("indicator_radiation");auto* hunger=label("indicator_starvation");
        if(!rad||!hunger||candidate->GetChildNum()!=10)return false;
        std::array<Frect,6> safety{};for(unsigned n=0;n<safety.size();++n)
            survival_ready_[n]=installed_atlas(atlas,survival_ids[n],atlas_file,safety[n]);
        rad->Show(false);hunger->Show(false);survival_={{rad,hunger}};survival_crops_=safety;displayed_={{-1,-1}};
        ammo->SetText("");candidate->Show(true);candidate->Enable(false);
        root_=std::move(candidate);back_=back;hp_=hp;power_=power;ammo_=ammo;reserve_={{fmj,ap}};mode_=mode;icon_=icon;crops_=rects;width_=Device.dwWidth;height_=Device.dwHeight;
        if(!registered_){Device.seqUIReset.Add(this);registered_=true;}
        return true;
    }
    void survival_icon(unsigned row,int severity){
        auto* icon=survival_[row];const int n=severity<0?-1:int(row*3)+severity;
        if(n==displayed_[row])return;
        displayed_[row]=-1;icon->Show(false);
        if(!row){icon->SetColorAnimation(nullptr,u8(0));icon->ResetColorAnimation();}
        if(n<0||!alias_live(unsigned(n)))return;
        const auto* name=survival_ids[unsigned(n)];
        if(!icon->InitTexture(name,false))return;
        if(!row)icon->SetColorAnimation(pulse_ids[unsigned(n)],u8(LA_CYCLIC|LA_ONLYALPHA|LA_TEXTURECOLOR));
        if(!surface_live(row,unsigned(n))){if(!row)icon->SetColorAnimation(nullptr,u8(0));return;}
        icon->TextureOn();icon->Show(true);displayed_[row]=n;
    }
    void update_survival(const managed_metabolism::Snapshot& value){
        namespace bag=remote_bag_display;
        const float radiation=managed_wound::value(value.radiation_bits);
        survival_icon(0,fis_zero(radiation,EPS)?-1:radiation<.35f?0:radiation<.7f?1:2);
        // Use the effective installed actor condition section, not another
        // actor's hunger state or an invented constant for a missing setting.
        const auto section=bag::installed_value("actor","condition_sect");
        const auto raw=section&&*section=="actor_condition"?bag::installed_value("actor_condition","satiety_critical"):std::nullopt;
        const auto critical=raw?guest_actor::body_config::detail::scalar(*raw):std::nullopt;
        if(!critical||*critical<=0.f||*critical>=1.f||pSettings->r_float("actor_condition","satiety_critical")!=*critical){
            survival_icon(1,-1);return;
        }
        const float satiety=managed_wound::value(value.satiety_bits);
        const float ratio=(satiety-*critical)/(satiety>=*critical?1.f-*critical:*critical);
        survival_icon(1,ratio>.5f?-1:ratio>0.f?0:ratio>-.5f?1:2);
    }
    // Equivalent to the supported subset of CUIHudStatesWnd::UpdateActiveItemInfo
    // and SetAmmoIcon. No synthetic CInventoryItem, local actor, or inferred
    // alternate-ammo count. Start empty on every switch, holster and denial.
    void update_brief(const native_guest_action::WeaponState& weapon){
        namespace nw=native_weapon;namespace bag=remote_bag_display;namespace recipe=managed_supply::pm_recipe;
        reserve_[0]->Show(false);reserve_[1]->Show(false);mode_->Show(false);icon_->Show(false);
        if(!weapon.present||!weapon.hand)return;
        const auto section=weapon.section==nw::Section::none?nw::Section::pm:weapon.section;
        const auto* spec=nw::private_spec(section);const auto* entry=nw::find(section);
        if(!spec||!entry||spec->family!=entry->family)return;
        const auto* name=entry->name;
        const auto cls=bag::installed_value(name,"class"),cartridges=bag::installed_value(name,"ammo_class");
        const auto slot=bag::installed_number(name,"slot"),capacity=bag::installed_number(name,"ammo_mag_size");
        if(!cls||*cls!=bag::stock_family(spec->family)||!cartridges||!slot||*slot!=std::uint8_t(spec->slot)||
           !capacity||*capacity!=spec->capacity||*capacity!=native_guest_action::magazine_capacity(weapon))return;
        const auto list=recipe::ammo(*cartridges,spec->ammo);
        const auto raw=bag::installed_value(name,"fire_modes");
        if(!raw&&pSettings->line_exist(name,"fire_modes"))return; // present but malformed
        const auto table=recipe::installed_modes(*spec,weapon.fire_mode,raw);
        if(!list||list->fmj_index>=reserve_.size()||!table)return;
        auto* active=reserve_[list->fmj_index];const auto rounds=std::to_string(weapon.reserve);
        active->SetText(rounds.c_str());active->SetTextColor(color_rgba(238,155,23,255));active->Show(true);
        if(table->explicit_modes){
            const auto queue=table->values[weapon.fire_mode];const std::string shown=queue==-1?"A":std::to_string(queue);
            mode_->SetText(shown.c_str());mode_->Show(true);
        }
        const auto* ammo=nw::ammo_section(spec->ammo);const auto crop=bag::icon_rect(ammo);
        const auto& shader=InventoryUtilities::GetEquipmentIconsShader();Fvector2 size{};
        if(!crop||!shader||!shader->inited()||!shader->GetBaseTextureResolution(size)||!std::isfinite(size.x)||!std::isfinite(size.y)||
           crop->x2>size.x||crop->y2>size.y)return;
        icon_->SetShader(shader);icon_->SetTextureRect(*crop);icon_->SetStretchTexture(true);icon_->TextureOn();
        const float kx=UI().get_current_kx();if(!std::isfinite(kx)||kx<=0.f)return;
        const float w=crop->width()>2.01f*INV_GRID_WIDTH?1.5f*INV_GRID_WIDTH:crop->width()*.8f;
        icon_->SetWidth(w*kx);icon_->SetHeight(crop->height()*.8f);icon_->Show(true);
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
        ammo_->SetText(rounds.c_str());ammo_->Show(held);update_brief(value.weapon);update_survival(*value.metabolism);
        frame_=Device.dwFrame;return true;
    }
    bool draw(bool focus){
        if(!frame_||*frame_!=Device.dwFrame||!focus||!g_bRendering||!current())return false;
        root_->Update();root_->Draw();frame_.reset();return true;
    }
};
}
