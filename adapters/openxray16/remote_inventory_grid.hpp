#pragma once
#include "oxrmp/checkpoint_digest.hpp"
#include "oxrmp/inventory_cell_pack.hpp"
#include "xrUICore/XML/xrUIXmlParser.h"
#include "xrUICore/XML/UITextureMaster.h"
#include "xrUICore/Static/UIStatic.h"
#include "xrUICore/Buttons/UIBtnHint.h"
#include "xrUICore/ui_base.h"
#include "xrEngine/pure.h"
#include <array>
#include <cmath>
#include <optional>
#include <string_view>
#include <vector>
#include <chrono>
#include <memory>

namespace oxrmp::remote_inventory_grid {
// Only the original installed local CoP resources; no retail XML or textures
// are distributed, no peer-provided paths and no live CUIActorMenu owner.
struct Witness {const char* path;std::size_t size;std::string_view digest;};
inline constexpr Witness stock_normal{"ui" DELIMITER "actor_menu.xml",20301,
    "281341645ac2227980c88310f0b0770637c1283cb3021f5f66e23ac481aa4b54"};
inline constexpr Witness stock_wide{"ui" DELIMITER "actor_menu_16.xml",20890,
    "406940745ece8b1cba498546d286b76a3cfd918eac1f7fb4a5073c689344a0fa"};
inline constexpr Witness stock_atlas{"ui" DELIMITER "textures_descr" DELIMITER "ui_actor_menu.xml",4106,
    "2bef83bc4f7c9ef04974e645b01bcf4bc2f6a76ffebb3c55a864ede1c629112c"};
struct Close{void operator()(IReader* r)const noexcept{if(r)FS.r_close(r);}};
inline bool parse(CUIXml& xml,const Witness& w){
    const std::unique_ptr<IReader,Close> r(FS.r_open(CONFIG_PATH,w.path));
    if(!r||!r->pointer()||r->length()!=w.size||w.digest.size()!=64)return false;
    const auto digest=checkpoint_digest::sha256(r->pointer(),r->length());constexpr char hex[]="0123456789abcdef";
    for(std::size_t n=0;n<digest.size();++n)if(w.digest[2*n]!=hex[digest[n]>>4]||w.digest[2*n+1]!=hex[digest[n]&15])return false;
    const std::string bytes(static_cast<const char*>(r->pointer()),r->length());if(bytes.find('\0')!=std::string::npos)return false;
    xr_strcpy(xml.m_xml_file_name,w.path);return xml.Set(bytes.c_str(),false)&&xml.GetRoot()&&!xml.IsErrored();
}
inline bool same(const Frect& a,const Frect& b)noexcept{return a.x1==b.x1&&a.y1==b.y1&&a.x2==b.x2&&a.y2==b.y2;}
inline bool contains(const Frect& r,float x,float y)noexcept{return x>=r.x1&&x<r.x2&&y>=r.y1&&y<r.y2;}
inline Frect rect(float x,float y,float w,float h){Frect out;out.set(x,y,x+w,y+h);return out;}
struct Sprite{const char* id{};const char* file{};Frect draw{},crop{};std::optional<ui_shader> shader;};
inline bool installed_atlas(CUIXml& atlas,Sprite& sprite){
    TEX_INFO live;if(!CUITextureMaster::FindItem(shared_str(sprite.id),live)||!live.file.c_str()||std::string_view(live.file.c_str())!=sprite.file)return false;
    unsigned matches=0;
    for(std::size_t f=0;f<atlas.GetNodesNum("",0,"file");++f){
        const auto node=atlas.NavigateToNode("file",f);const auto* file=atlas.ReadAttrib("file",f,"name",nullptr);
        if(!node||!file)return false;
        for(std::size_t t=0;t<atlas.GetNodesNum(node,"texture");++t){
            const auto* id=atlas.ReadAttrib(node,"texture",t,"id",nullptr);if(!id||std::string_view(id)!=sprite.id)continue;
            if(++matches!=1||std::string_view(file)!=sprite.file)return false;
            sprite.crop=rect(atlas.ReadAttribFlt(node,"texture",t,"x"),atlas.ReadAttribFlt(node,"texture",t,"y"),
                             atlas.ReadAttribFlt(node,"texture",t,"width"),atlas.ReadAttribFlt(node,"texture",t,"height"));
        }
    }
    string_path path{};Frect crop{};Fvector2 size{};sprite.shader.emplace();
    return matches==1&&same(live.rect,sprite.crop)&&FS.exist(path,"$game_textures$",sprite.file,".dds")&&
        CUITextureMaster::InitTexture(shared_str(sprite.id),shared_str("hud" DELIMITER "default"),*sprite.shader,crop)&&
        *sprite.shader&&(*sprite.shader)->inited()&&(*sprite.shader)->GetBaseTextureResolution(size)&&same(crop,sprite.crop)&&
        std::isfinite(size.x)&&std::isfinite(size.y)&&crop.x1>=0&&crop.y1>=0&&crop.x2<=size.x&&crop.y2<=size.y&&crop.width()>0&&crop.height()>0;
}
struct Layout{
    Frect bag{},outfit{},detector{},pistol{},primary{},belt{},info{},money{},weight{};
    float cell_x{},cell_y{};
    unsigned cols{},rows{};
};
class Frame final:public pureUIReset{
    using Clock=std::chrono::steady_clock;
    std::array<Sprite,4> sprites_{};std::optional<ui_shader> cells_;Layout layout_{};
    unsigned count_{},width_{},height_{};bool registered_{};std::optional<u32> frame_;
    Clock::time_point retry_{};
    bool ui()const noexcept{return GEnv.UI&&g_statHint&&GEnv.UIRender&&Device.b_is_Ready&&Device.dwWidth>=640&&Device.dwHeight>=480&&
        UI_PATH&&UI_PATH_WITH_DELIMITER&&std::string_view(UI_PATH)==UI_PATH_DEFAULT&&std::string_view(UI_PATH_WITH_DELIMITER)==UI_PATH_DEFAULT_WITH_DELIMITER;}
    void forget()noexcept{frame_.reset();sprites_={};cells_.reset();layout_={};count_=width_=height_=0;retry_={};}
    bool current(){
        if(!count_||!cells_||!(*cells_)||!(*cells_)->inited()||!ui()||width_!=Device.dwWidth||height_!=Device.dwHeight)return false;
        for(unsigned n=0;n<count_;++n){const auto& s=sprites_[n];TEX_INFO live;if(!s.shader||!(*s.shader)||!(*s.shader)->inited()||
            !CUITextureMaster::FindItem(shared_str(s.id),live)||!live.file.c_str()||std::string_view(live.file.c_str())!=s.file||!same(live.rect,s.crop))return false;}
        return true;
    }
    bool build(){
        if(!ui()||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        CUIXml xml,atlas;const auto file=xml.correct_file_name(UI_PATH_DEFAULT,"actor_menu.xml");
        const bool wide=file.c_str()&&std::string_view(file.c_str())=="actor_menu_16.xml";
        if(!wide&&(!file.c_str()||std::string_view(file.c_str())!="actor_menu.xml"))return false;
        if(!parse(xml,wide?stock_wide:stock_normal)||!parse(atlas,stock_atlas))return false;
        const auto node_rect=[&](CONST_XML_NODE node,const char* path,unsigned index)->std::optional<Frect>{
            const auto n=xml.NavigateToNode(node,path,index);if(!n)return {};
            const auto r=rect(xml.ReadAttribFlt(node,path,index,"x"),xml.ReadAttribFlt(node,path,index,"y"),
                              xml.ReadAttribFlt(node,path,index,"width"),xml.ReadAttribFlt(node,path,index,"height"));
            return std::isfinite(r.x1)&&std::isfinite(r.y1)&&std::isfinite(r.x2)&&std::isfinite(r.y2)&&r.width()>0&&r.height()>0?std::optional<Frect>{r}:std::nullopt;};
        const auto root=xml.GetRoot(),main=xml.NavigateToNode(root,"main",0),left=xml.NavigateToNode(root,"left_background",0);
        if(!main||!left)return false;
        constexpr const char* base=R"(ui\ui_actor_menu)";constexpr const char* sides=R"(ui\ui_actor_widescreen_sidepanels)";
        std::array<Sprite,4> sprites{};unsigned count=0;
        const auto push=[&](CONST_XML_NODE parent,const char* key,unsigned n,const char* id,const char* source,float x=0.f){
            const auto node=xml.NavigateToNode(parent,key,n);const auto r=node_rect(parent,key,n);if(!node||!r)return false;
            const auto name=xml.Read(node,"texture",0,nullptr);if(!name||std::string_view(name)!=id)return false;
            auto position=*r;position.x1+=x;position.x2+=x;
            if(position.x1<0||position.y1<0||position.x2>UI_BASE_WIDTH||position.y2>UI_BASE_HEIGHT)return false;
            auto& out=sprites[count++];out.id=id;out.file=source;out.draw=position;return installed_atlas(atlas,out);};
        if(!push(root,"left_background",0,"ui_inGame2_left_side",base)||
           !push(main,"auto_static",0,"ui_inGame2_inventory_back",base))return false;
        if(wide&&(!push(left,"auto_static",0,"ui_inGame2_widescreen_sidepanels_left",sides,sprites[0].draw.x1)||
                  !push(main,"auto_static",1,"ui_inGame2_widescreen_sidepanels_right",sides)))return false;
        Layout l;const auto bag=node_rect(root,"dragdrop_bag",0),outfit=node_rect(root,"dragdrop_outfit",0),detector=node_rect(root,"dragdrop_detector",0),
            pistol=node_rect(root,"dragdrop_pistol",0),primary=node_rect(root,"dragdrop_automatic",0),belt=node_rect(root,"dragdrop_belt",0),money=node_rect(root,"actor_money_static",0),weight=node_rect(root,"actor_weight",0);
        if(!bag||!outfit||!detector||!pistol||!primary||!belt||!money||!weight)return false;
        l.bag=*bag;l.outfit=*outfit;l.detector=*detector;l.pistol=*pistol;l.primary=*primary;l.belt=*belt;l.info=sprites[0].draw;l.money=*money;l.weight=*weight;
        l.cell_x=xml.ReadAttribFlt(root,"dragdrop_bag",0,"cell_width");l.cell_y=xml.ReadAttribFlt(root,"dragdrop_bag",0,"cell_height");
        const auto cols=xml.ReadAttribInt(root,"dragdrop_bag",0,"cols_num"),rows=xml.ReadAttribInt(root,"dragdrop_bag",0,"rows_num");
        if(cols!=7||rows!=14||l.cell_x!=(wide?33.f:41.f)||l.cell_y!=41.f||l.bag.x1+cols*l.cell_x>l.bag.x2||l.bag.y1+rows*l.cell_y>l.bag.y2)return false;
        l.cols=unsigned(cols);l.rows=unsigned(rows);
        // Same empty-cell texture and first quarter as stock CUICellContainer.
        string_path grid_path{};if(!FS.exist(grid_path,"$game_textures$",R"(ui\ui_grid)",".dds"))return false;
        ui_shader cells;if(!cells)return false;cells->create("hud" DELIMITER "fog_of_war","ui" DELIMITER "ui_grid");if(!cells||!cells->inited())return false;
        cells_=std::move(cells);sprites_=std::move(sprites);layout_=l;count_=count;width_=Device.dwWidth;height_=Device.dwHeight;
        if(!registered_){Device.seqUIReset.Add(this);registered_=true;}return true;
    }
public:
    ~Frame(){clear();}
    void OnUIReset()override{forget();}
    void clear()noexcept{forget();if(registered_){Device.seqUIReset.Remove(this);registered_=false;}}
    void prepare(){frame_.reset();if(count_&&!current())forget();const auto now=Clock::now();if(!count_){if(now<retry_)return;if(!build()){retry_=now+std::chrono::seconds(1);return;}}frame_=Device.dwFrame;}
    std::optional<Layout> draw(){
        if(!frame_||*frame_!=Device.dwFrame||!g_bRendering||!current())return {};frame_.reset();
        for(unsigned n=0;n<count_;++n){const auto& row=sprites_[n];CUIStatic sprite("OXRMP original stock inventory frame");
            sprite.SetShader(*row.shader);sprite.SetTextureRect(row.crop);sprite.SetStretchTexture(true);sprite.TextureOn();
            sprite.SetWndPos(Fvector2().set(row.draw.x1,row.draw.y1));sprite.SetWndSize(Fvector2().set(row.draw.width(),row.draw.height()));sprite.DrawTexture();}
        // Original unselected cell background; one stock shader batch, not
        // 98 retained widgets, no local inventory item and no game mutation.
        const auto& l=layout_;const Fvector2 points[6]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};
        Fvector2 start{},size{};UI().ClientToScreenScaled(start,l.bag.x1,l.bag.y1);UI().ClientToScreenScaled(size,l.cell_x,l.cell_y);
        GEnv.UIRender->StartPrimitive(l.cols*l.rows*6,IUIRender::ptTriList,UI().m_currentPointType);
        for(unsigned y=0;y<l.rows;++y)for(unsigned x=0;x<l.cols;++x)for(const auto& p:points)
            GEnv.UIRender->PushPoint(std::floor(start.x+(x+p.x)*size.x)-.5f,std::floor(start.y+(y+p.y)*size.y)-.5f,0,0xffffffff,p.x*.25f,p.y);
        UI().PushScissor(l.bag);GEnv.UIRender->SetShader(**cells_);GEnv.UIRender->FlushPrimitive();UI().PopScissor();
        return layout_;
    }
};
using inventory_cell_pack::Pack;
using inventory_cell_pack::Cell;
}
