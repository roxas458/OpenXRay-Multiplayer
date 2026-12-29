#pragma once
#include "remote_native_vital_hud.hpp"
#include "remote_private_bag_display.hpp"
#include "oxrmp/native_quick_use.hpp"
#include "actor_defs.h"

namespace oxrmp::remote_native_quick_hud {
using remote_native_optic::XmlWitness;
using remote_native_optic::parse_original;
using remote_native_optic::installed_atlas;
using remote_native_optic::same_rect;
inline constexpr XmlWitness counter_atlas{"ui" DELIMITER "textures_descr" DELIMITER "ui_ingame2_common.xml",15805,
    "01870234bcff1f024ec4eb2649f5d42330d739cca98248dcdb338f8ebc39c32b"};
inline constexpr const char* count_alias="ui_item_count_back";
inline constexpr const char* count_file=R"(ui\ui_ingame2_common)";
inline constexpr std::array<const char*,3> frame_aliases{{"ui_inGame2_Patroni_HUD_active_items_icon_b","ui_inGame2_Patroni_HUD_active_items_icon_back","ui_inGame2_Patroni_HUD_active_items_icon_e"}};
class QuickHud final:public pureUIReset{
    using Clock=std::chrono::steady_clock;
    struct Delete{void operator()(CUIWindow* root)const noexcept{if(root)xr_delete(root);}};
    std::unique_ptr<CUIWindow,Delete> root_;
    std::array<CUIStatic*,4> icons_{},counters_{},labels_{};
    std::array<Frect,4> atlas_rects_{};
    std::optional<u32> frame_;
    unsigned width_{},height_{};bool registered_{};Clock::time_point retry_{};
    bool ui()const noexcept{return UI_PATH&&UI_PATH_WITH_DELIMITER&&std::string_view(UI_PATH)==UI_PATH_DEFAULT&&
        std::string_view(UI_PATH_WITH_DELIMITER)==UI_PATH_DEFAULT_WITH_DELIMITER&&GEnv.UI&&g_statHint&&GEnv.UIRender&&Device.b_is_Ready&&
        Device.dwWidth&&Device.dwHeight&&UI().Font().pFontLetterica16Russian;}
    void forget()noexcept{frame_.reset();root_.reset();icons_={};counters_={};labels_={};width_=height_=0;retry_={};}
    bool current(){
        if(!root_||!ui()||root_->GetChildNum()!=8||width_!=Device.dwWidth||height_!=Device.dwHeight)return false;
        const auto tex=[&](const char* alias,const char* file,const Frect& expected){TEX_INFO current;return CUITextureMaster::FindItem(shared_str(alias),current)&&
            current.file.c_str()&&std::string_view(current.file.c_str())==file&&same_rect(current.rect,expected);};
        if(!tex(count_alias,count_file,atlas_rects_[0]))return false;
        for(unsigned n=0;n<3;++n)if(!tex(frame_aliases[n],remote_native_vital_hud::atlas_file,atlas_rects_[n+1]))return false;
        for(unsigned n=0;n<4;++n)if(!icons_[n]||!counters_[n]||!labels_[n]||icons_[n]->GetChildNum()!=2||
            counters_[n]->GetFont()!=UI().Font().pFontLetterica16Russian||labels_[n]->GetFont()!=UI().Font().pFontLetterica16Russian||
            !counters_[n]->GetShader()||!counters_[n]->GetShader()->inited()||!same_rect(counters_[n]->GetTextureRect(),atlas_rects_[0]))return false;
        return true;
    }
    bool build(){
        if(!ui())return false;
        CUIXml xml,atlas,frame_atlas;const auto selected=xml.correct_file_name(UI_PATH_DEFAULT,"maingame.xml");
        const bool wide=selected.c_str()&&std::string_view(selected.c_str())=="maingame_16.xml";
        if(!wide&&(!selected.c_str()||std::string_view(selected.c_str())!="maingame.xml"))return false;
        namespace hud=remote_native_vital_hud;
        if(!parse_original(xml,wide?hud::wide_hud:hud::normal_hud)||!parse_original(atlas,counter_atlas)||!parse_original(frame_atlas,hud::atlas_hud))return false;
        std::array<Frect,4> crops{};if(!installed_atlas(atlas,count_alias,count_file,crops[0]))return false;
        for(unsigned n=0;n<3;++n)if(!installed_atlas(frame_atlas,frame_aliases[n],hud::atlas_file,crops[n+1]))return false;
        std::unique_ptr<CUIWindow,Delete> root(xr_new<CUIWindow>("OXRMP original quick-use HUD"));if(!root)return false;
        root->SetWndPos(Fvector2().set(0,0));root->SetWndSize(Fvector2().set(UI_BASE_WIDTH,UI_BASE_HEIGHT));
        std::array<CUIStatic*,4> icons{},counters{},labels{};
        const auto attach=[&](CUIWindow* parent,const std::string& path){auto* child=xr_new<CUIStatic>("OXRMP original quick-use static");
            child->SetAutoDelete(true);parent->AttachChild(child);return CUIXmlInit::InitStatic(xml,path.c_str(),0,child,false)?child:nullptr;};
        for(unsigned n=0;n<4;++n){const auto path="quick_slot"+std::to_string(n);
            icons[n]=attach(root.get(),path);if(!icons[n]||icons[n]->GetChildNum()!=1)return false;
            counters[n]=attach(icons[n],path+":counter");labels[n]=attach(root.get(),path+"_text");
            if(!counters[n]||!labels[n]||icons[n]->GetChildNum()!=2||counters[n]->GetFont()!=UI().Font().pFontLetterica16Russian||
               labels[n]->GetFont()!=UI().Font().pFontLetterica16Russian||!same_rect(counters[n]->GetTextureRect(),crops[0]))return false;
        }
        root->Show(true);root->Enable(false);root_=std::move(root);icons_=icons;counters_=counters;labels_=labels;atlas_rects_=crops;
        width_=Device.dwWidth;height_=Device.dwHeight;if(!registered_){Device.seqUIReset.Add(this);registered_=true;}return true;
    }
    static std::optional<unsigned> checkpoint_counts(native_guest_action::Verb verb,const native_guest_action::Outcome& actual){
        namespace na=native_guest_action;if(!actual.inventory_known)return {};
        if(verb==na::Verb::use_medkit)return unsigned(actual.medkits);
        if(verb==na::Verb::use_bandage)return actual.bandages_known?std::optional<unsigned>{actual.bandages}:std::nullopt;
        if(na::consume_verb(verb)&&actual.extended.known)return actual.extended.counts[na::consume_index(verb)];
        return {};
    }
public:
    ~QuickHud(){clear();}
    void OnUIReset()override{forget();}
    void clear()noexcept{forget();if(registered_){Device.seqUIReset.Remove(this);registered_=false;}}
    void disarm()noexcept{frame_.reset();}
    bool prepare(const native_guest_action::Outcome& actual){
        disarm();if(!native_guest_action::valid(actual)||!actual.inventory_known)return false;
        if(root_&&!current())forget();const auto now=Clock::now();if(!root_){if(now<retry_)return false;if(!build()){retry_=now+std::chrono::seconds(1);return false;}}
        const auto& shader=InventoryUtilities::GetEquipmentIconsShader();Fvector2 size{};if(!shader||!shader->inited()||!shader->GetBaseTextureResolution(size)||
            !std::isfinite(size.x)||!std::isfinite(size.y))return false;
        for(unsigned n=0;n<4;++n){const auto& configured=ACTOR_DEFS::g_quick_use_slots[n];const auto end=std::find(configured,configured+sizeof(configured),'\0');
            auto* icon=icons_[n];auto* counter=counters_[n];auto* label=labels_[n];icon->Show(false);counter->Show(false);label->Show(false);
            if(end==configured+sizeof(configured))continue;const auto verb=native_quick_use::section(std::string_view(configured,std::size_t(end-configured)));if(!verb)continue;
            const auto count=checkpoint_counts(*verb,actual);const auto crop=remote_bag_display::icon_rect(configured);if(!count||!crop||crop->x2>size.x||crop->y2>size.y)continue;
            icon->SetShader(shader);icon->SetTextureRect(*crop);icon->SetStretchTexture(true);icon->TextureOn();icon->SetTextureColor(*count?0xffffffff:0x64ffffff);
            const auto text="x"+std::to_string(*count);counter->SetText(text.c_str());counter->Show(*count!=0);
            if(*count){counter->SetTextureColor(0xffffffff);counter->TextItemControl()->SetTextColor(0xffffffff);}
            const auto key="quick_use_str_"+std::to_string(n+1);const auto translated=StringTable().translate(key.c_str());
            if(translated.c_str()){std::string short_label(translated.c_str());if(short_label.size()>3)short_label.resize(3);if(short_label.size()==3&&short_label[2]==',')short_label.resize(2);label->SetText(short_label.c_str());label->Show(true);}
            icon->Show(true);
        }
        frame_=Device.dwFrame;return true;
    }
    bool draw(bool focus){if(!frame_||*frame_!=Device.dwFrame||!focus||!g_bRendering||!current())return false;
        root_->Update();root_->Draw();frame_.reset();return true;}
};
}
