#pragma once
#include "remote_native_minimap.hpp"
#include "remote_native_pda.hpp"
#include "observer_journal_view.hpp"
#include "xrEngine/xr_input.h"

namespace oxrmp::remote_native_pda_map {
using remote_native_optic::XmlWitness;
using remote_native_optic::parse_original;
using remote_native_optic::installed_atlas;
using remote_native_optic::same_rect;
inline constexpr XmlWitness tasks_normal{"ui" DELIMITER "pda_tasks.xml",15298,
    "14204765f2fe16a80f5917d376fb9475a48bf3ac5b3e6bb9d633bea4b440812e"};
inline constexpr XmlWitness tasks_wide{"ui" DELIMITER "pda_tasks_16.xml",15596,
    "1498d1e35b65a01072c9430b5d74e9aa8fe9bdfdc4f74a364977a85138d6d79c"};
inline constexpr const char* atlas_file=R"(ui\ui_common)";
inline constexpr std::array<const char*,2> pins{{"ui_icons_newPDA_man","ui_mmap_quest"}};
// The mounted local original level texture and its original PDA viewport.
// This is an observational map of signed party/world data only. It never
// creates a stock CUIMapWnd, task manager, actor or gameplay map location.
class Map final:public pureUIReset{
    using Clock=std::chrono::steady_clock;
    struct Delete {void operator()(CUIWindow* root)const noexcept{if(root)xr_delete(root);}};
    std::unique_ptr<CUIWindow,Delete> root_;
    CUICustomMap* map_{};
    static constexpr unsigned party_capacity=4,capacity=party_capacity+native_quest_markers::max_rows;
    std::array<CUIStatic*,capacity> dots_{};
    std::array<Frect,2> crops_{};
    std::optional<remote_native_minimap::Configuration> config_;CLevel* level_{};
    Frect viewport_{};float kx_{};
    unsigned width_{},height_{},zoom_{};Fvector2 center_{.5f,.5f};
    std::optional<u32> frame_;Clock::time_point retry_{};bool registered_{};
    struct Label{Fvector2 where;std::string value;u32 color;};
    std::vector<Label> labels_;unsigned known_quests_{},omitted_{};bool marker_available_{};
    std::string level_caption_,selected_title_;
    static bool default_ui()noexcept{return UI_PATH&&UI_PATH_WITH_DELIMITER&&std::string_view(UI_PATH)==UI_PATH_DEFAULT&&
        std::string_view(UI_PATH_WITH_DELIMITER)==UI_PATH_DEFAULT_WITH_DELIMITER;}
    void forget()noexcept{disarm();root_.reset();map_=nullptr;dots_={};config_.reset();level_=nullptr;width_=height_=0;retry_={};zoom_=0;center_.set(.5f,.5f);}
    bool current(){
        if(!root_||!map_||!config_||!level_||g_pGameLevel!=level_||config_->ini!=level_->pLevel||!level_->name().c_str()||
           config_->level!=level_->name().c_str()||!default_ui()||!GEnv.UI||!g_statHint||!GEnv.UIRender||!Device.b_is_Ready||
           !xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||width_!=Device.dwWidth||height_!=Device.dwHeight||
           kx_!=UI().get_current_kx()||map_->Heading()||!map_->Locked()||!map_->GetShader()||!map_->GetShader()->inited()||
           !map_->m_texture.c_str()||config_->texture!=map_->m_texture.c_str()||root_->GetChildNum()!=capacity+1||
           !same_rect(map_->WorkingArea(),viewport_))return false;
        auto adjusted=config_->bound;adjusted.x1*=kx_;adjusted.x2*=kx_;
        if(!same_rect(map_->BoundRect(),adjusted))return false;
        for(unsigned n=0;n<dots_.size();++n){const auto i=n<party_capacity?0u:1u;auto* dot=dots_[n];TEX_INFO alias;
            if(!dot||!dot->GetShader()||!dot->GetShader()->inited()||!CUITextureMaster::FindItem(shared_str(pins[i]),alias)||
               !alias.file.c_str()||std::string_view(alias.file.c_str())!=atlas_file||!same_rect(alias.rect,crops_[i])||!same_rect(dot->GetTextureRect(),crops_[i]))return false;}
        return true;
    }
    bool build(CLevel& level){
        if(!default_ui()||!GEnv.UI||!g_statHint||!GEnv.UIRender||!Device.b_is_Ready||!Device.dwWidth||!Device.dwHeight)return false;
        const auto cfg=remote_native_minimap::map_config(level);if(!cfg)return false;
        CUIXml xml,outer,atlas;
        const auto selected=xml.correct_file_name(UI_PATH_DEFAULT,"pda_tasks.xml");
        const bool wide=selected.c_str()&&std::string_view(selected.c_str())=="pda_tasks_16.xml";
        if(!wide&&(!selected.c_str()||std::string_view(selected.c_str())!="pda_tasks.xml"))return false;
        if(!parse_original(xml,wide?tasks_wide:tasks_normal)||!parse_original(outer,wide?remote_native_pda::pda_wide:remote_native_pda::pda_normal)||
           !parse_original(atlas,remote_native_minimap::point_atlas))return false;
        std::array<Frect,2> rects{};for(unsigned i=0;i<rects.size();++i)if(!installed_atlas(atlas,pins[i],atlas_file,rects[i]))return false;
        std::unique_ptr<CUIWindow,Delete> candidate(xr_new<CUIWindow>("OXRMP original PDA map"));
        if(!candidate)return false;
        candidate->SetWndSize({UI_BASE_WIDTH,UI_BASE_HEIGHT});
        const auto at=[&](const char* path,const char* attr){return xml.ReadAttribFlt(path,0,attr);};
        // pda_tasks_16.xml is authored relative to the stock central PDA
        // panel, while pda_16.xml offsets that panel within virtual 1024x768.
        const float left=outer.ReadAttribFlt("background_static",0,"x")+at("map_wnd:main_wnd","x")+at("map_wnd:level_frame","x");
        const float top=outer.ReadAttribFlt("background_static",0,"y")+at("map_wnd:main_wnd","y")+at("map_wnd:level_frame","y");
        const float w=at("map_wnd:level_frame","width"),h=at("map_wnd:level_frame","height");
        const auto k=UI().get_current_kx();
        if(!std::isfinite(left)||!std::isfinite(top)||!std::isfinite(w)||!std::isfinite(h)||!std::isfinite(k)||k<=0.f||k>4.f||
           left<0.f||top<100.f||w<300.f||h<200.f||left+w>UI_BASE_WIDTH||top+h>UI_BASE_HEIGHT-40.f)return false;
        Frect area;area.set(left,top,left+w,top+h);
        const auto attach=[&](auto* child){child->SetAutoDelete(true);candidate->AttachChild(child);return child;};
        // Base CUICustomMap has empty UpdateSpots. Lock before first
        // update; stock north-up ConvertRealToLocal corrects aspect ratio.
        auto* map=attach(xr_new<CUICustomMap>());
        map->EnableHeading(false);map->Initialize(level.name(),"hud" DELIMITER "default");map->SetLocked(true);
        auto adjusted=cfg->bound;adjusted.x1*=k;adjusted.x2*=k;
        if(!map->m_texture.c_str()||cfg->texture!=map->m_texture.c_str()||!same_rect(map->BoundRect(),adjusted)||!map->GetShader()||!map->GetShader()->inited())return false;
        Fvector2 texture_size{};if(!map->GetShader()->GetBaseTextureResolution(texture_size)||!std::isfinite(texture_size.x)||!std::isfinite(texture_size.y)||texture_size.x<1.f||texture_size.y<1.f)return false;
        map->WorkingArea().set(area);
        std::array<CUIStatic*,capacity> dots{};
        // These are normal UI sprites, not CMapLocation registrations. A
        // generic quest alias is deliberately not labelled primary/secondary:
        // the signed stock journal marker protocol does not contain that bit.
        for(unsigned n=0;n<dots.size();++n){const auto i=n<party_capacity?0u:1u;auto* dot=attach(xr_new<CUIStatic>("OXRMP PDA map point"));
            if(!dot->InitTexture(pins[i],false)||!dot->GetShader()||!dot->GetShader()->inited()||!same_rect(dot->GetTextureRect(),rects[i]))return false;
            dot->SetStretchTexture(true);dot->TextureOn();dot->Show(false);dots[n]=dot;}
        candidate->Show(true);candidate->Enable(false);
        root_=std::move(candidate);map_=map;dots_=dots;crops_=rects;config_=*cfg;level_=&level;viewport_=area;kx_=k;width_=Device.dwWidth;height_=Device.dwHeight;
        if(!registered_){Device.seqUIReset.Add(this);registered_=true;}return true;
    }
    void shape(){
        constexpr std::array<float,5> steps{{1.f,1.5f,2.f,3.f,4.f}};
        const auto& b=map_->BoundRect();const float scale=std::min(viewport_.width()/b.width(),viewport_.height()/b.height())*steps[zoom_];
        const float w=b.width()*scale,h=b.height()*scale;
        const auto offset=[](float first,float last,float size,float center){
            const float length=last-first;
            if(size<=length)return first+(length-size)*.5f;
            return std::clamp(first+length*.5f-size*center,last-size,first);
        };
        map_->SetWndSize({w,h});map_->SetWndPos({offset(viewport_.x1,viewport_.x2,w,center_.x),offset(viewport_.y1,viewport_.y2,h,center_.y)});
    }
    bool point(unsigned index,std::int32_t x,std::int32_t z,u32 color,std::string label,float nominal){
        const Fvector2 real{x*.01f,z*.01f};if(index>=dots_.size()||!config_->bound.in(real.x,real.y))return false;
        auto local=map_->ConvertRealToLocal(real,true);Fvector2 origin;map_->GetAbsolutePos(origin);local.add(origin);
        const float w=nominal*kx_,h=nominal;
        if(!std::isfinite(local.x)||!std::isfinite(local.y)||local.x-w*.5f<viewport_.x1||local.x+w*.5f>viewport_.x2||
           local.y-h*.5f<viewport_.y1||local.y+h*.5f>viewport_.y2)return false;
        auto* dot=dots_[index];dot->SetWndSize({w,h});dot->SetWndPos({local.x-w*.5f,local.y-h*.5f});dot->SetTextureColor(color);dot->Show(true);
        if(!label.empty())labels_.push_back({{local.x+w*.5f+2.f,local.y},std::move(label),color});return true;
    }
public:
    ~Map(){clear();}
    void OnUIReset()override{forget();}
    void clear()noexcept{forget();if(registered_){Device.seqUIReset.Remove(this);registered_=false;}}
    void disarm()noexcept{frame_.reset();labels_.clear();known_quests_=omitted_=0;marker_available_=false;level_caption_.clear();selected_title_.clear();}
    void reset()noexcept{zoom_=0;center_.set(.5f,.5f);disarm();}
    bool key(int key)noexcept{
        const float step=.18f/std::max(1u,zoom_);
        switch(key){case SDL_SCANCODE_LEFT:center_.x-=step;break;case SDL_SCANCODE_RIGHT:center_.x+=step;break;
        case SDL_SCANCODE_UP:center_.y-=step;break;case SDL_SCANCODE_DOWN:center_.y+=step;break;
        case SDL_SCANCODE_EQUALS:case SDL_SCANCODE_KP_PLUS:if(zoom_<4)++zoom_;break;
        case SDL_SCANCODE_MINUS:case SDL_SCANCODE_KP_MINUS:if(zoom_)--zoom_;break;
        case SDL_SCANCODE_HOME:reset();return true;default:return false;}
        center_.x=std::clamp(center_.x,0.f,1.f);center_.y=std::clamp(center_.y,0.f,1.f);return true;
    }
    bool prepare(CLevel& level,const companion_input::BodyPose& body,const managed_party_radar::Rows& rows,const JournalPtr& book,
                 const native_quest_markers::View& markers,std::uint64_t level_id,const JournalRow* chosen){
        disarm();if(!companion_input::valid(body)||!body.health||rows.size()>3||!level_id||!level.name().c_str())return false;
        bool level_matches=false;for(const auto id:cop_campaign_maps::adapters)
            if(cop_campaign_maps::name_of(id)==level.name().c_str()&&campaign_level_id(id)==level_id)level_matches=true;
        if(!level_matches)return false;
        if(root_&&!current())forget();const auto now=Clock::now();if(!root_){if(now<retry_)return false;if(!build(level)){retry_=now+std::chrono::seconds(1);return false;}}
        const auto& cm=body.position;if(!config_->bound.in(cm[0]*.01f,cm[2]*.01f))return false;
        for(auto* dot:dots_)dot->Show(false);
        shape();(void)point(0,cm[0],cm[2],color_rgba(255,255,255,255),"+",26.f);
        unsigned n=1;for(const auto& row:rows)if(row.world){const auto& pos=*row.world;
            (void)point(n++,pos[0],pos[2],row.host?color_rgba(240,212,122,255):color_rgba(154,215,208,255),row.marker,22.f);}
        // The entire same-edition host marker page must validate against
        // the actual active task rows. Missing/withdrawn markers never fall
        // back to a checkpoint's old positions, including after a rejoin.
        if(markers&&markers->level==level_id&&native_quest_markers::edition(*markers,book)){
            marker_available_=true;known_quests_=unsigned(markers->source.rows.size());omitted_=markers->source.omitted;
            n=party_capacity;for(const auto& marker:markers->source.rows){
                const bool focus=chosen&&chosen->phase==QuestPhase::active&&chosen->key==marker.key&&chosen->objective==marker.objective;
                const auto color=focus?color_rgba(255,215,139,255):color_rgba(205,205,205,255);
                (void)point(n++,marker.x_cm,marker.z_cm,color,{},focus?21.f:15.f);
                if(focus)selected_title_=chosen->title;
            }
        }
        level_caption_=level.name().c_str();frame_=Device.dwFrame;return true;
    }
    bool draw(CGameFont& font,bool ru){
        if(!frame_||*frame_!=Device.dwFrame||!g_bRendering||!current())return false;
        root_->Update();root_->Draw();frame_.reset();
        const bool multi=font.IsMultibyte();const float sx=float(Device.dwWidth)/UI_BASE_WIDTH,sy=float(Device.dwHeight)/UI_BASE_HEIGHT;
        const auto old=font.GetColor();const auto align=OXRMP_Alignment(font);font.SetAligment(CGameFont::alLeft);
        const float h=std::max(14.f,font.CurrentHeight_()+3.f);
        const auto width=[&](std::string_view t){const auto bytes=journal_view::font_bytes(t,multi,ru);return font.SizeOf_(bytes.c_str());};
        const auto put=[&](float x,float y,std::string_view t,u32 color,float budget){const auto fit=journal_view::fit(t,budget,width);
            const auto bytes=journal_view::font_bytes(fit,multi,ru);font.SetColor(color);font.Out(x,y,"%s",bytes.c_str());};
        for(const auto& label:labels_){const float x=label.where.x*sx,y=label.where.y*sy-h*.5f;
            if(x>=viewport_.x1*sx&&x+width(label.value)<=viewport_.x2*sx&&y>=viewport_.y1*sy&&y+h<=viewport_.y2*sy)
                put(x,y,label.value,label.color,viewport_.x2*sx-x);}
        const auto summary=marker_available_?std::to_string(known_quests_)+journal_view::tr(ru," verified task markers",u8" подтверждённых отметок заданий")+
            (omitted_?" (+"+std::to_string(omitted_)+journal_view::tr(ru," omitted)",u8" вне списка)"):""):
            std::string(journal_view::tr(ru,"Host task markers unavailable",u8"Отметки заданий хоста недоступны"));
        const auto left=viewport_.x1*sx,budget=viewport_.width()*sx;
        put(left,viewport_.y1*sy-2*h,level_caption_+" | "+summary,0xffe6d9ba,budget);
        if(!selected_title_.empty())put(left,viewport_.y1*sy-h,selected_title_,0xffffd78b,budget);
        put(left,viewport_.y2*sy,journal_view::tr(ru,"M: journal | arrows: move | +/-: zoom | Home: reset",u8"M: журнал | стрелки: сдвиг | +/-: масштаб | Home: сброс"),0xffe6d9ba,budget);
        font.SetAligment(align);font.SetColor(old);return true;
    }
};
}
