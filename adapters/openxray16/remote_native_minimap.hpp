#pragma once
#include "remote_native_scope_mask.hpp"
#include "bounded_format.hpp"
#include "managed_party_radar_display.hpp"
#include "ui/UIMap.h"
#include "oxrmp/cop_campaign_maps.hpp"
#include <cstdlib>
#include <cstring>

namespace oxrmp::remote_native_minimap {
using remote_native_optic::XmlWitness;
using remote_native_optic::parse_original;
using remote_native_optic::installed_atlas;
using remote_native_optic::same_rect;
// Exact locally installed CoP original UI witnesses. Map image/bounds come
// from the already authenticated and mounted local level, not network paths.
inline constexpr XmlWitness zone_layout{"ui" DELIMITER "zone_map.xml",928,
    "a639c56787a58ce1db9134f9b5460d970459b43adb0ef2e3f79c0c6c3041186c"};
inline constexpr XmlWitness radar_atlas{"ui" DELIMITER "textures_descr" DELIMITER "ui_actor_hint_wnd.xml",9091,
    "003f258f5b602b8b1522f19b913f61e0f8d2959a4fc2ec3b30034cd770b54964"};
inline constexpr XmlWitness point_atlas{"ui" DELIMITER "textures_descr" DELIMITER "ui_common.xml",47129,
    "d5a17fd01b446e10ceed00bca9a99bd66af669ffb4d6be790e05dc9b54d74867"};
inline constexpr std::array<const char*,3> ids{{"ui_inGame2_Radar_main_window","ui_inGame2_Radar_compass","ui_minimap_point"}};
inline constexpr std::array<const char*,3> atlases{{R"(ui\ui_actor_hint_wnd)",R"(ui\ui_actor_hint_wnd)",R"(ui\ui_common)"}};
struct Configuration {const CInifile* ini{};std::string level,texture;Frect bound{};float zoom{};};
inline bool safe_texture(std::string_view s)noexcept{
    if(s.size()<3||s.size()>128||s.front()=='\\'||s.front()=='/'||s.back()=='\\'||s.back()=='/'||s.find("..")!=s.npos)return false;
    for(char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='\\'||c=='/'))return false;
    return true;
}
inline std::optional<Frect> checked_bound(const char* raw){
    if(!raw||std::strlen(raw)>128)return {};
    std::array<float,4> v{};const char* at=raw;
    for(unsigned i=0;i<v.size();++i){char* end=nullptr;v[i]=std::strtof(at,&end);if(end==at||!std::isfinite(v[i])||std::abs(v[i])>100000.f)return {};
        at=end;if(i+1<v.size()){if(*at!=',')return {};++at;}}
    while(*at==' '||*at=='\t')++at;
    if(*at||v[2]-v[0]<10.f||v[3]-v[1]<10.f||v[2]-v[0]>20000.f||v[3]-v[1]>20000.f)return {};
    Frect r;r.set(v[0],v[1],v[2],v[3]);return r;
}
inline std::optional<Configuration> map_config(CLevel& level){
    if(g_pGameLevel!=&level||!level.pLevel||!pGameIni||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!level.name().c_str())return {};
    const std::string name=level.name().c_str();
    if(name!="zaton"&&name!="jupiter"&&name!="pripyat"&&name!="jupiter_underground"&&name!="labx8")return {};
    const auto* ini=level.pLevel;
    // Do not guess a floor texture for underground sector-specific maps.
    // A verified same-map teammate radar remains available in that case.
    if(ini->section_exist("sub_level_map")||!ini->section_exist("level_map")||
       !ini->line_exist("level_map","texture")||!ini->line_exist("level_map","bound_rect"))return {};
    const auto* texture=ini->r_string("level_map","texture");if(!texture||!safe_texture(texture))return {};
    const auto bound=checked_bound(ini->r_string("level_map","bound_rect"));if(!bound)return {};
    const auto actual=ini->r_fvector4("level_map","bound_rect");Frect real;real.set(actual.x,actual.y,actual.z,actual.w);
    string_path filename{};TEX_INFO alias;
    if(!same_rect(*bound,real)||CUITextureMaster::FindItem(shared_str(texture),alias)||!FS.exist(filename,"$game_textures$",texture,".dds"))return {};
    float zoom=1.f;
    const CInifile* source=nullptr;const char* section=nullptr;const char* key=nullptr;
    if(pGameIni->section_exist(name.c_str())){
        if(pGameIni->line_exist(name.c_str(),"minimap_zoom")){source=pGameIni;section=name.c_str();key="minimap_zoom";}
    }else if(ini->section_exist("minimap_zoom")&&ini->line_exist("minimap_zoom","value")){source=ini;section="minimap_zoom";key="value";}
    if(source){const auto* raw=source->r_string(section,key);if(!raw)return {};
        const auto value=guest_actor::body_config::detail::scalar(raw);if(!value||*value<.05f||*value>20.f||source->r_float(section,key)!=*value)return {};zoom=*value;}
    return Configuration{ini,name,texture,*bound,zoom};
}
class Minimap final:public pureUIReset{
    using Clock=std::chrono::steady_clock;
    struct Delete {void operator()(CUIWindow* root)const noexcept{if(root)xr_delete(root);}};
    std::unique_ptr<CUIWindow,Delete> root_;
    CUIStatic* clip_{};CUIStatic* background_{};CUIStatic* compass_{};CUIStatic* center_{};CUIStatic* clock_{};CUIMiniMap* map_{};
    std::optional<Configuration> config_;CLevel* level_{};
    std::array<Frect,3> crops_{};managed_party_radar::Rows rows_;std::optional<native_quest_markers::Row> goal_;
    std::optional<u32> frame_;Clock::time_point retry_after_{};
    unsigned width_{},height_{};bool registered_{};
    static bool default_ui()noexcept{return UI_PATH&&UI_PATH_WITH_DELIMITER&&std::string_view(UI_PATH)==UI_PATH_DEFAULT&&
        std::string_view(UI_PATH_WITH_DELIMITER)==UI_PATH_DEFAULT_WITH_DELIMITER;}
    void forget()noexcept{frame_.reset();rows_.clear();goal_.reset();root_.reset();clip_=background_=compass_=center_=clock_=nullptr;map_=nullptr;config_.reset();level_=nullptr;width_=height_=0;retry_after_={};}
    bool current(){
        if(!root_||!clip_||!background_||!compass_||!center_||!clock_||!map_||!config_||!level_||g_pGameLevel!=level_||
           config_->ini!=level_->pLevel||!level_->name().c_str()||config_->level!=level_->name().c_str()||!default_ui()||!GEnv.UI||!g_statHint||
           !GEnv.UIRender||!Device.b_is_Ready||width_!=Device.dwWidth||height_!=Device.dwHeight||!map_->Locked()||!map_->OXRMP_DetachedGuestPresentation()||
           !UI().Font().pFontLetterica16Russian||clock_->GetFont()!=UI().Font().pFontLetterica16Russian||!map_->GetShader()||!map_->GetShader()->inited()||
           !map_->m_texture.c_str()||config_->texture!=map_->m_texture.c_str()||!same_rect(config_->bound,map_->BoundRect()))return false;
        const std::array<CUIStatic*,3> sprites{{background_,compass_,center_}};
        for(unsigned i=0;i<sprites.size();++i){TEX_INFO live;auto* item=sprites[i];
            if(!item->GetShader()||!item->GetShader()->inited()||!CUITextureMaster::FindItem(shared_str(ids[i]),live)||!live.file.c_str()||
               std::string_view(live.file.c_str())!=atlases[i]||!same_rect(crops_[i],live.rect)||!same_rect(item->GetTextureRect(),crops_[i]))return false;}
        return true;
    }
    bool build(CLevel& level){
        if(!default_ui()||!GEnv.UI||!g_statHint||!GEnv.UIRender||!Device.b_is_Ready||!Device.dwWidth||!Device.dwHeight||!UI().Font().pFontLetterica16Russian)return false;
        const auto cfg=map_config(level);if(!cfg)return false;
        CUIXml xml,atlas,points;
        const auto selected=xml.correct_file_name(UI_PATH_DEFAULT,"zone_map.xml");
        if(!selected.c_str()||std::string_view(selected.c_str())!="zone_map.xml"||!parse_original(xml,zone_layout)||!parse_original(atlas,radar_atlas)||!parse_original(points,point_atlas))return false;
        std::array<Frect,3> rects{};
        for(unsigned i=0;i<rects.size();++i)if(!installed_atlas(i==2?points:atlas,ids[i],atlases[i],rects[i]))return false;
        std::unique_ptr<CUIWindow,Delete> candidate(xr_new<CUIWindow>("OXRMP original minimap"));
        if(!candidate)return false;
        candidate->SetWndSize({UI_BASE_WIDTH,UI_BASE_HEIGHT});
        const auto attach=[](CUIWindow* parent,auto* child){child->SetAutoDelete(true);parent->AttachChild(child);return child;};
        const auto make_static=[&](CUIWindow* parent,const char* path){auto* child=attach(parent,xr_new<CUIStatic>(path));return CUIXmlInit::InitStatic(xml,path,0,child,false)?child:nullptr;};
        auto* clip=make_static(candidate.get(),"minimap:level_frame");auto* background=make_static(candidate.get(),"minimap:background");
        if(!clip||!background)return false;
        auto* clock=make_static(background,"minimap:clock_wnd");
        auto* map=attach(clip,xr_new<CUIMiniMap>());map->EnableHeading(true);map->SetRounded(true);map->OXRMP_SetDetachedGuestPresentation();
        auto* compass=make_static(background,"minimap:compass");auto* center=make_static(clip,"minimap:center");
        if(!clock||!compass||!center||clock->GetFont()!=UI().Font().pFontLetterica16Russian)return false;
        const std::array<CUIStatic*,3> sprites{{background,compass,center}};
        for(unsigned i=0;i<sprites.size();++i)if(!sprites[i]->GetShader()||!sprites[i]->GetShader()->inited()||!same_rect(sprites[i]->GetTextureRect(),rects[i]))return false;
        // Same layout/zoom formulas as the checked original CoP rounded map.
        const float k=UI().get_current_kx();if(!std::isfinite(k)||k<=0.f||k>4.f)return false;
        auto size=clip->GetWndSize();size.y*=UI_BASE_HEIGHT*k;size.x=size.y/k;clip->SetWndSize(size);
        auto pos=clip->GetWndPos();clip->SetWndPos(pos.mul(UI_BASE_HEIGHT));
        background->SetHeight(background->GetHeight()*UI_BASE_HEIGHT);background->SetWidth(background->GetHeight()*k);
        clip->GetWndRect().getcenter(pos);background->SetWndPos(pos);
        size=clip->GetWndSize();center->SetWndPos(size.div(2.f));
        pos=compass->GetWndPos();compass->SetWndPos(pos.mul(background->GetWndSize()));
        pos=clock->GetWndPos();clock->SetWndPos(pos.mul(background->GetWndSize()));
        // Stock Initialize only reads the checked local level_map definition.
        map->Initialize(level.name(),"hud" DELIMITER "default");
        if(!map->m_texture.c_str()||cfg->texture!=map->m_texture.c_str()||!same_rect(map->BoundRect(),cfg->bound)||
           !map->GetShader()||!map->GetShader()->inited())return false;
        Fvector2 texture_size{};if(!map->GetShader()->GetBaseTextureResolution(texture_size)||!std::isfinite(texture_size.x)||!std::isfinite(texture_size.y)||texture_size.x<1.f||texture_size.y<1.f)return false;
        Frect area;clip->GetAbsoluteRect(area);map->WorkingArea().set(area);
        const float zoom=clip->GetWidth()/100.f*cfg->zoom;
        map->SetWndSize({map->BoundRect().width()*zoom,map->BoundRect().height()*zoom});
        clock->SetText("");candidate->Show(true);candidate->Enable(false);
        root_=std::move(candidate);clip_=clip;background_=background;compass_=compass;center_=center;clock_=clock;map_=map;
        config_=*cfg;level_=&level;crops_=rects;width_=Device.dwWidth;height_=Device.dwHeight;
        if(!registered_){Device.seqUIReset.Add(this);registered_=true;}return true;
    }
public:
    ~Minimap(){clear();}
    void OnUIReset()override{forget();}
    void clear()noexcept{forget();if(registered_){Device.seqUIReset.Remove(this);registered_=false;}}
    void disarm()noexcept{frame_.reset();rows_.clear();goal_.reset();}
    bool prepare(CLevel& level,const companion_input::BodyPose& body,const native_guest_actor::GameClock& clock,const managed_party_radar::Rows& rows,std::optional<native_quest_markers::Row> goal={}){
        disarm();if(!companion_input::valid(body)||!body.health||!native_guest_actor::valid(clock)||clock.paused||rows.size()>3)return false;
        if(root_&&!current())forget();const auto now=Clock::now();
        if(!root_){if(now<retry_after_)return false;if(!build(level)){retry_after_=now+std::chrono::seconds(1);return false;}}
        const auto& cm=body.position;const Fvector pos=Fvector().set(cm[0]*.01f,cm[1]*.01f,cm[2]*.01f);
        const Fvector2 planar{pos.x,pos.z};if(!map_->BoundRect().in(planar.x,planar.y))return false;
        float heading{},pitch{};Device.vCameraDirection.getHP(heading,pitch);if(!std::isfinite(heading))return false;
        map_->SetActivePoint(pos);map_->SetHeading(-heading);compass_->SetHeading(-heading);
        const auto hour=clock.game_ms/3600000u%24u,minute=clock.game_ms/60000u%60u;
        const auto label=(hour<10?"0":"")+std::to_string(hour)+":"+(minute<10?"0":"")+std::to_string(minute);
        clock_->SetText(label.c_str());rows_=rows;goal_=std::move(goal);frame_=Device.dwFrame;return true;
    }
    bool draw(bool focus,CGameFont* font){
        if(!frame_||*frame_!=Device.dwFrame||!focus||!g_bRendering||!current())return false;
        root_->Update();root_->Draw();frame_.reset();
        if(!font)return true;
        // Only separately authenticated same-frame own-role rows. Map
        // projection is the installed stock map transform, not radar guesses.
        Fvector2 origin;map_->GetAbsolutePos(origin);const auto area=map_->WorkingArea();Fvector2 center;area.getcenter(center);
        const float k=UI().get_current_kx(),radius=area.width()*.5f-9.f;
        const float sx=float(Device.dwWidth)/UI_BASE_WIDTH,sy=float(Device.dwHeight)/UI_BASE_HEIGHT;
        if(!(k>0.f&&radius>0.f&&sx>0.f&&sy>0.f))return true;
        const auto old=font->GetColor();const auto align=OXRMP_Alignment(*font);font->SetAligment(CGameFont::alLeft);
        const auto height=std::max(12.f,std::max(font->GetHeight(),font->CurrentHeight_()));
        for(const auto& row:rows_)if(row.world){const auto& cm=*row.world;
            const Fvector2 real{cm[0]*.01f,cm[2]*.01f};if(!map_->BoundRect().in(real.x,real.y))continue;
            const auto local=map_->ConvertRealToLocal(real,true);
            float dx=(local.x+origin.x-center.x)/k,dy=local.y+origin.y-center.y;
            const float distance=std::hypot(dx,dy);if(!std::isfinite(distance))continue;
            const bool edge=distance>radius;if(edge){dx*=radius/distance;dy*=radius/distance;}
            const auto label=row.marker+managed_party_radar::elevation_hint(row.point)+(edge?">":"");
            font->SetColor(row.host?0xfff0d47a:0xff9ad7d0);
            font->Out((center.x+dx*k)*sx-font->SizeOf_(label.c_str())*.5f,(center.y+dy)*sy-height*.5f,"%s",label.c_str());
        }
        // Original host tracked task marker, obtained from the current
        // authenticated journal edition. No local map-object registration.
        if(goal_){
            const Fvector2 real{goal_->x_cm*.01f,goal_->z_cm*.01f};
            if(map_->BoundRect().in(real.x,real.y)){
                const auto local=map_->ConvertRealToLocal(real,true);
                float dx=(local.x+origin.x-center.x)/k,dy=local.y+origin.y-center.y;
                const float distance=std::hypot(dx,dy);
                if(std::isfinite(distance)){
                    const bool edge=distance>radius;if(edge){dx*=radius/distance;dy*=radius/distance;}
                    const char* symbol=edge?"*>":"*";font->SetColor(0xffffd78b);
                    font->Out((center.x+dx*k)*sx-font->SizeOf_(symbol)*.5f,(center.y+dy)*sy-height*.5f,"%s",symbol);
                }
            }
        }
        // A compact read-only name/range legend beside the genuine map;
        // the right-hand dialogue feed and the original map remain clear.
        const bool ru=observer_action_display::russian(),multi=font->IsMultibyte();
        const float left=(area.x2+16.f)*sx,available=std::min(250.f,float(Device.dwWidth)*.22f);
        if(left+available<float(Device.dwWidth)*.62f){
            unsigned index=0;
            for(const auto& row:rows_){
                char distance[24]{};bounded_format(distance,"%.0f",row.point.distance_m);
                const auto range=std::string(distance)+journal_view::tr(ru," m",u8" м");
                const auto name=row.nickname.empty()&&row.host?std::string(journal_view::tr(ru,"Host",u8"Хост")):dialogue_view::wire(row.nickname,28);
                auto width=[&](std::string_view text){const auto bytes=journal_view::font_bytes(text,multi,ru);return font->SizeOf_(bytes.c_str());};
                auto fit=[&](std::string_view text,float limit){return journal_view::fit(text,limit,width);};
                const auto label=managed_party_radar::legend(row.marker+managed_party_radar::elevation_hint(row.point),name,range,available,width,fit);
                const auto bytes=journal_view::font_bytes(label,multi,ru);
                font->SetColor(row.host?0xfff0d47a:0xff9ad7d0);
                font->Out(left,area.y1*sy+float(index++)*(height+3.f),"%s",bytes.c_str());
            }
        }
        font->SetAligment(align);font->SetColor(old);return true;
    }
};
}
