#pragma once
#include "dialogue_hud_style.hpp"
#include "dialogue_view.hpp"
#include "journal_view.hpp"
#include "xrUICore/XML/UITextureMaster.h"
#include "Include/xrRender/UIShader.h"
#include "Include/xrRender/UIRender.h"
#include "xrEngine/GameFont.h"
#include "xrUICore/ui_base.h"

namespace oxrmp::dialogue_card_skin {
// Draw-local shader handles, no retained UI widget/texture or game data.
class Skin final{

    ui_shader nativeFrame_;
    ui_shader localFlat_;
    IUIShader* flat_{};
    Frect atlas{};Fvector2 textureSize{};bool nativeSkin{};
public:
    explicit Skin(IUIShader* flat=nullptr):flat_(flat){
        if(!GEnv.UIRender)return;
 const shared_str frameId("ui_inGame2_message_box");
 // Stock CUITextureMaster caches the shader under the game's own lifetime.
 // ItemExist prevents a missing modded texture from invoking FindItem's assert.
 nativeSkin=CUITextureMaster::ItemExist(frameId)&&
    CUITextureMaster::InitTexture(frameId,shared_str("hud" DELIMITER "default"),nativeFrame_,atlas)&&
    nativeFrame_->inited()&&nativeFrame_->GetBaseTextureResolution(textureSize)&&
    std::isfinite(textureSize.x)&&std::isfinite(textureSize.y)&&textureSize.x>0&&textureSize.y>0&&
    atlas.x1>=0&&atlas.y1>=0&&atlas.x2<=textureSize.x&&atlas.y2<=textureSize.y&&atlas.width()>4&&atlas.height()>4;
        // The native spectator does not own a CHUDCrosshair. Borrow its
        // existing solid stock shader by name, never create a stock HUD.
        if(!flat_){localFlat_->create("hud" DELIMITER "crosshair");flat_=&*localFlat_;}
    }
    bool ready()const{return GEnv.UIRender&&(nativeSkin||(flat_&&flat_->inited()));}
    void draw(const dialogue_hud_style::Metrics& geometry,float top,float bottom,
              unsigned alpha,unsigned accent,std::size_t headings,std::size_t count){
      if(!ready()||!count||top<geometry.top||bottom>geometry.limit||bottom<=top)return;
      const float left=geometry.left,right=geometry.right,pad=geometry.pad,h=geometry.line;
      auto& render=*GEnv.UIRender;
 auto opacity=[](unsigned a,u32 c){return (((c>>24)*std::min(a,255u)/255u)<<24)|(c&0xffffffu);};
 auto quad=[&](float x1,float y1,float x2,float y2,u32 ink,float u1=0,float v1=0,float u2=0,float v2=0){
  if(x2<=x1||y2<=y1)return;
  auto p=[&](float x,float y,float u,float v){render.PushPoint(x,y,0,ink,u,v);};
  p(x1,y1,u1,v1);p(x2,y1,u2,v1);p(x1,y2,u1,v2);p(x2,y1,u2,v1);p(x2,y2,u2,v2);p(x1,y2,u1,v2);
 };
  const float bevel=std::clamp(geometry.scale*11.f,4.f,pad);
  if(nativeSkin){
   // Nine-slice the original metal notification background. Corners are
   // preserved even for one-line notices and different aspect ratios.
   const float sourceX=std::min(24.f,atlas.width()*.22f),sourceY=std::min(24.f,atlas.height()*.22f);
   const float bx=std::min(bevel,(right-left)*.22f),by=std::min(bevel,(bottom-top)*.22f);
   const float x[4]={left,left+bx,right-bx,right},y[4]={top,top+by,bottom-by,bottom};
   const float u[4]={(atlas.x1+.5f)/textureSize.x,(atlas.x1+sourceX)/textureSize.x,
        (atlas.x2-sourceX)/textureSize.x,(atlas.x2-.5f)/textureSize.x};
   const float v[4]={(atlas.y1+.5f)/textureSize.y,(atlas.y1+sourceY)/textureSize.y,
        (atlas.y2-sourceY)/textureSize.y,(atlas.y2-.5f)/textureSize.y};
   render.SetShader(*nativeFrame_);render.StartPrimitive(54,IUIRender::ptTriList,UI().m_currentPointType);
   for(unsigned j=0;j<3;++j)for(unsigned i=0;i<3;++i)
    quad(x[i],y[j],x[i+1],y[j+1],opacity(alpha,0xf8ffffffu),u[i],v[j],u[i+1],v[j+1]);
   render.FlushPrimitive();
  }
  if(!flat_||!flat_->inited())return;
  render.SetShader(*flat_);render.StartPrimitive(72,IUIRender::ptTriList,UI().m_currentPointType);
  if(!nativeSkin){
   // Missing/renamed stock texture: charcoal recessed steel, no flat green
   // panel. All components fade with the card's original speech lifetime.
   quad(left,top,right,bottom,opacity(alpha,0xe20c0d0cu));
   quad(left+1,top+1,right-1,bottom-1,opacity(alpha,0xe9424140u));
   quad(left+2,top+2,right-2,bottom-2,opacity(alpha,0xf2262523u));
   quad(left+2,top+2,right-2,top+3,opacity(alpha,0xf2757067u));
   quad(left+2,top+2,left+3,bottom-2,opacity(alpha,0xcc595750u));
   quad(right-3,top+2,right-2,bottom-2,opacity(alpha,0xcc111211u));
   quad(left+2,bottom-3,right-2,bottom-2,opacity(alpha,0xdd0c0d0cu));
   quad(left+4,top+4,right-4,bottom-4,opacity(alpha,0xc9171716u));
  }else{
   // Keep the frame's stock scratches visible under a subtle matte inset.
   quad(left+bevel*.8f,top+bevel*.8f,right-bevel*.8f,bottom-bevel*.8f,opacity(alpha,0x78151514u));
  }
  const float rule=top+pad+h*float(headings)-2.f;
  if(headings&&headings<count)
   quad(left+pad,rule,right-pad,rule+std::max(1.f,geometry.scale),opacity(alpha,0x668d7960u));
  // Small amber/steel indicator like the original PDA, not a wide color bar.
  const float markerY=top+std::max(3.f,bevel*.55f);
  quad(left+pad,markerY,left+pad+std::min(26.f*geometry.scale,(right-left)*.12f),
       markerY+std::max(1.f,geometry.scale*1.6f),opacity(alpha,0xf0000000u|accent));
  render.FlushPrimitive();
 }
};
// Only a row with an actual caption, rather than a number or ellipsis,
 // provides a painted target for a numeric reply shortcut.
inline bool readable_option(const std::vector<std::string>& parts,std::string_view required_prefix){
    if(required_prefix.empty())return true;
    if(parts.empty()||parts.front().size()<=required_prefix.size()||
       std::string_view(parts.front()).substr(0,required_prefix.size())!=required_prefix||
       std::string_view(parts.front()).substr(required_prefix.size())=="...")return false;
    return true;
}
struct TextLine{std::string bytes;unsigned rgb;};
class Card final{
    std::vector<TextLine> lines_;
    unsigned alpha_,accent_;
    std::size_t headings_{};
public:
    explicit Card(unsigned alpha=255,unsigned accent=0xc9a16bu):alpha_(alpha),accent_(accent){}
    std::size_t size()const noexcept{return lines_.size();}
    void heading()noexcept{headings_=size();}
    std::size_t headings()const noexcept{return headings_;}
    bool add(CGameFont& font,bool ru,std::string_view text,
             const dialogue_hud_style::Metrics& geometry,float top,unsigned rgb,std::size_t cap,std::string_view required_prefix={}){
        const auto available=geometry.rows(top);
        if(size()>=available)return false;
        const auto prior=size();const auto multi=font.IsMultibyte();
        auto width=[&](std::string_view v){const auto bytes=journal_view::font_bytes(v,multi,ru);return font.SizeOf_(bytes.c_str());};
        const auto parts=dialogue_view::wrap(text,geometry.text_width(),std::min(cap,available-size()),width);
        // Never treat a lone ellipsis or an unreadable number as a visibly
        // offered menu row. Read-only speech can still use ordinary elision.
        if(!readable_option(parts,required_prefix))return false;
        for(const auto& part:parts)lines_.push_back({journal_view::font_bytes(part,multi,ru),rgb});
        return size()>prior;
    }
    // Full pre-wrapped opening fragment: no second elision or 256-byte
    // normal caption sanitizer. Validate the actual local font width
    // again immediately before giving this line a painted position.
    bool add_opening_line(CGameFont& font,bool ru,std::string_view text,
                          const dialogue_hud_style::Metrics& geometry,float top,unsigned rgb){
        if(size()>=geometry.rows(top)||text.empty()||text.size()>dialogue_view::opening_text_limit||
           dialogue_view::opening_wire(text)!=text)return false;
        const auto bytes=journal_view::font_bytes(text,font.IsMultibyte(),ru);
        const auto measured=font.SizeOf_(bytes.c_str());
        if(bytes.empty()||!std::isfinite(measured)||measured<0.f||measured>geometry.text_width())return false;
        lines_.push_back({bytes,rgb});return true;
    }
    float draw(Skin& skin,CGameFont& font,const dialogue_hud_style::Metrics& geometry,float top)const{
        if(!size())return top;
        const auto bottom=geometry.bottom(top,size());
        skin.draw(geometry,top,bottom,alpha_,accent_,headings_,size());
        const auto align=OXRMP_Alignment(font);const auto color=font.GetColor();
        font.SetAligment(CGameFont::alLeft);float y=top+geometry.pad;
        for(const auto& line:lines_){font.SetColor((alpha_<<24)|line.rgb);font.Out(geometry.left+geometry.pad,y,"%s",line.bytes.c_str());y+=geometry.line;}
        font.SetColor(color);font.SetAligment(align);
        return bottom+geometry.gap;
    }
};
}
