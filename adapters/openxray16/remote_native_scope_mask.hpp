#pragma once
#include "remote_native_optic.hpp"
#include "oxrmp/checkpoint_digest.hpp"
#include "xrUICore/XML/xrUIXmlParser.h"
#include "xrUICore/XML/UITextureMaster.h"
#include "xrUICore/Windows/UIWindow.h"
#include "xrUICore/Static/UIStatic.h"
#include "xrUICore/Buttons/UIBtnHint.h"
#include "xrUICore/ui_base.h"
#include "ui/UIXmlInit.h"
#include "xrEngine/pure.h"
#include <array>
#include <chrono>
#include <memory>

namespace oxrmp::remote_native_optic {
// No scope texture or retail XML is distributed. These are size/digest
// witnesses for the owner's supplied *original game* configuration files.
// A different installed UI/style or an absent asset is not an invitation to
// construct a new scope. Parse only the already verified local byte snapshot.
struct XmlWitness {const char* path;std::size_t size;std::string_view digest;};
inline constexpr XmlWitness ordinary_scope{"ui" DELIMITER "scopes.xml",1102,
    "7e98ecefa81586c203ca1b071401fc92eb3cd2358ec2c03b7aa68e2b1d62f607"};
inline constexpr XmlWitness widescreen_scope{"ui" DELIMITER "scopes_16.xml",2442,
    "698eaee2f21cf309aadea13ddcf61a078ad04002651fc7a6eed0ada65ed1fb16"};
inline constexpr XmlWitness texture_source{"ui" DELIMITER "textures_descr" DELIMITER "ui_ingame.xml",820,
    "cb64ce283dc0a99ae0388dc3641867fc0e3e23c16ff74353a02c7a4be8895b36"};
inline bool digest_matches(const checkpoint_digest::Digest& actual,std::string_view expected)noexcept{
    constexpr std::string_view hex="0123456789abcdef";
    if(expected.size()!=actual.size()*2)return false;
    for(std::size_t i=0;i<actual.size();++i)
        if(expected[2*i]!=hex[actual[i]>>4]||expected[2*i+1]!=hex[actual[i]&15u])return false;
    return true;
}
struct ReaderClose {void operator()(IReader* reader)const noexcept{if(reader)FS.r_close(reader);}};
inline bool parse_original(CUIXml& xml,const XmlWitness& expected){
    const std::unique_ptr<IReader,ReaderClose> reader(FS.r_open(CONFIG_PATH,expected.path));
    if(!reader||reader->length()!=expected.size||!reader->pointer()||
       !digest_matches(checkpoint_digest::sha256(reader->pointer(),reader->length()),expected.digest))return false;
    const std::string bytes(static_cast<const char*>(reader->pointer()),reader->length());
    if(bytes.find('\0')!=std::string::npos)return false;
    xr_strcpy(xml.m_xml_file_name,expected.path);
    return xml.Set(bytes.c_str(),false)&&xml.GetRoot()&&!xml.IsErrored();
}
inline bool same_rect(const Frect& a,const Frect& b)noexcept{
    return a.x1==b.x1&&a.y1==b.y1&&a.x2==b.x2&&a.y2==b.y2;
}
inline bool fixed_scope(const native_guest_action::WeaponState& item)noexcept{
    const auto* stock=native_weapon::private_spec(item.section);
    return stock&&scope_style(item.section)!=ScopeStyle::none;
}
// Confirm the actual resident, original texture atlas mapping independently
// from the original full UI XML. An override of an alias must not silently
// draw another image. Validate the real installed stock texture and shader.
inline constexpr const char* default_atlas=R"(wpn\wpn_crosshair)";
inline constexpr const char* scope_atlas(ScopeStyle style)noexcept{
    switch(style){case ScopeStyle::classic:return default_atlas;
    case ScopeStyle::l85:return R"(wpn\wpn_crosshair_l85)";
    case ScopeStyle::g36:return R"(wpn\wpn_crosshair_g36)";default:return nullptr;}
}
inline bool installed_atlas(CUIXml& source,const char* id,const char* expected_file,Frect& rect){
    if(!id||!expected_file)return false;
    TEX_INFO loaded;
    if(!CUITextureMaster::FindItem(shared_str(id),loaded)||!loaded.file.c_str()||!loaded.file.size())return false;
    unsigned matches=0;
    for(std::size_t f=0;f<source.GetNodesNum("",0,"file");++f){
        const auto* row=source.NavigateToNode("file",f);if(!row)return false;
        const auto* file=source.ReadAttrib("file",f,"name",nullptr);
        if(!file||!*file)return false;
        for(std::size_t t=0;t<source.GetNodesNum(row,"texture");++t){
            const auto* key=source.ReadAttrib(row,"texture",t,"id",nullptr);
            if(!key||std::string_view(key)!=id)continue;
            if(++matches!=1||std::string_view(file)!=expected_file||std::string_view(loaded.file.c_str())!=file)return false;
            rect.x1=source.ReadAttribFlt(row,"texture",t,"x");rect.y1=source.ReadAttribFlt(row,"texture",t,"y");
            rect.x2=rect.x1+source.ReadAttribFlt(row,"texture",t,"width");rect.y2=rect.y1+source.ReadAttribFlt(row,"texture",t,"height");
            if(!same_rect(rect,loaded.rect))return false;
        }
    }
    string_path path{};
    if(matches!=1||!FS.exist(path,"$game_textures$",loaded.file.c_str(),".dds"))return false;
    ui_shader shader;Frect observed{};Fvector2 size{};
    return CUITextureMaster::InitTexture(shared_str(id),shared_str("hud" DELIMITER "default"),shader,observed)&&
        shader&&shader->inited()&&shader->GetBaseTextureResolution(size)&&same_rect(observed,rect)&&
        std::isfinite(size.x)&&std::isfinite(size.y)&&rect.x1>=0&&rect.y1>=0&&rect.x2<=size.x&&rect.y2<=size.y&&
        rect.width()>0&&rect.height()>0;
}
class ScopeMask final:public pureUIReset{
    using Clock=std::chrono::steady_clock;
    struct Delete {void operator()(CUIWindow* root)const noexcept{if(root)xr_delete(root);}};
    std::unique_ptr<CUIWindow,Delete> root_;
    std::optional<u32> frame_;
    Clock::time_point retry_after_{};
    unsigned width_{},height_{},count_{};bool registered_{};
    std::array<Frect,3> crops_{};
    ScopeStyle style_{ScopeStyle::none};
    static constexpr std::array<const char*,3> texture_ids(ScopeStyle style)noexcept{
        return {{scope_tag(style),"wpn_crosshair_add_l","wpn_crosshair_add_r"}};
    }
    static constexpr std::array<const char*,3> atlas_files(ScopeStyle style)noexcept{
        return {{scope_atlas(style),default_atlas,default_atlas}};
    }
    static bool default_ui()noexcept{
        return UI_PATH&&UI_PATH_WITH_DELIMITER&&std::string_view(UI_PATH)==UI_PATH_DEFAULT&&
            std::string_view(UI_PATH_WITH_DELIMITER)==UI_PATH_DEFAULT_WITH_DELIMITER;
    }
    void forget()noexcept{frame_.reset();root_.reset();style_=ScopeStyle::none;width_=height_=count_=0;retry_after_={};}
    bool current(){
        if(!root_||!count_||root_->GetChildNum()!=count_||!default_ui()||style_==ScopeStyle::none||
           width_!=Device.dwWidth||height_!=Device.dwHeight||!GEnv.UI||!g_statHint||!GEnv.UIRender||!Device.b_is_Ready)return false;
        const auto ids=texture_ids(style_),files=atlas_files(style_);
        unsigned i=0;
        for(auto* child:root_->GetChildWndList()){
            auto* item=smart_cast<CUIStatic*>(child);TEX_INFO live;
            if(!item||i>=count_||!item->GetShader()||!item->GetShader()->inited()||!item->GetStretchTexture()||
               !CUITextureMaster::FindItem(shared_str(ids[i]),live)||!live.file.c_str()||std::string_view(live.file.c_str())!=files[i]||
               !same_rect(crops_[i],live.rect)||!same_rect(item->GetTextureRect(),crops_[i]))return false;
            ++i;
        }
        return i==count_;
    }
    bool build(ScopeStyle wanted){
        const auto tag=scope_tag(wanted);const auto ids=texture_ids(wanted),files=atlas_files(wanted);
        if(!tag||!files[0])return false;
        if(!Device.b_is_Ready||!GEnv.UI||!g_statHint||!GEnv.UIRender||!default_ui()||!Device.dwWidth||!Device.dwHeight)return false;
        // Stock CUIWpnScopeXmlManager chooses the original aspect-specific
        // UI XML through CUIXml::correct_file_name. No invented black bars,
        // reticle, or copied original artwork for either layout.
        CUIXml scope,atlas;
        const auto selected=scope.correct_file_name(UI_PATH_DEFAULT,"scopes.xml");
        const bool wide=selected.c_str()&&std::string_view(selected.c_str())=="scopes_16.xml";
        if(!wide&&(!selected.c_str()||std::string_view(selected.c_str())!="scopes.xml"))return false;
        if(!parse_original(scope,wide?widescreen_scope:ordinary_scope)||!parse_original(atlas,texture_source))return false;
        const unsigned count=wide?3u:1u;
        if(scope.GetNodesNum(tag,0,"auto_static")!=count)return false;
        const auto* node=scope.NavigateToNode(tag,0);if(!node)return false;
        std::array<Frect,3> rects{};
        for(unsigned i=0;i<count;++i){
            const auto* cell=scope.NavigateToNode(node,"auto_static",i);
            const auto* texture=cell?scope.Read(cell,"texture",0,nullptr):nullptr;
            if(!texture||std::string_view(texture)!=ids[i]||!installed_atlas(atlas,ids[i],files[i],rects[i]))return false;
        }
        std::unique_ptr<CUIWindow,Delete> candidate(xr_new<CUIWindow>("OXRMP original scope UI"));
        if(!candidate||!CUIXmlInit::InitWindow(scope,tag,0,candidate.get(),false)||candidate->GetChildNum()!=count)return false;
        unsigned i=0;
        for(auto* child:candidate->GetChildWndList()){
            auto* item=smart_cast<CUIStatic*>(child);if(!item||i>=count||!item->GetStretchTexture()||!item->GetShader()||!item->GetShader()->inited()||
               !same_rect(item->GetTextureRect(),rects[i++]))return false;
        }
        candidate->Show(true);root_=std::move(candidate);width_=Device.dwWidth;height_=Device.dwHeight;count_=count;crops_=rects;style_=wanted;
        if(!registered_){Device.seqUIReset.Add(this);registered_=true;}
        return true;
    }
public:
    ~ScopeMask(){clear();}
    void OnUIReset()override{forget();}
    void clear()noexcept{forget();if(registered_){Device.seqUIReset.Remove(this);registered_=false;}}
    void disarm()noexcept{frame_.reset();}
    bool prepare(const native_guest_action::WeaponState& item){
        disarm();
        const auto wanted=scope_style(item.section);
        if(!default_ui()||wanted==ScopeStyle::none){forget();return false;}
        if(root_&&(style_!=wanted||!current()))forget();
        if(style_!=wanted){forget();style_=wanted;}
        const auto now=Clock::now();
        if(!root_){
            if(now<retry_after_)return false;
            if(!build(wanted)){retry_after_=now+std::chrono::seconds(1);return false;}
        }
        frame_=Device.dwFrame;return true;
    }
    bool draw(bool current_local_hold){
        if(!frame_||*frame_!=Device.dwFrame||!current_local_hold||!g_bRendering||!current())return false;
        // Same stock local UI operations as CWeapon::render_item_ui, but
        // no CWeapon instance, weapon zoom state, aim request or gameplay.
        root_->Update();root_->Draw();frame_.reset();return true;
    }
};
}
