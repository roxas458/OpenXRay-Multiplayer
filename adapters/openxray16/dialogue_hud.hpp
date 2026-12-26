#pragma once
#include "dialogue_view.hpp"
#include "dialogue_pages.hpp"
#include "dialogue_input.hpp"
#include "dialogue_feed.hpp"
#include "journal_view.hpp"
#include "Include/xrRender/UIShader.h"
#include "Include/xrRender/UIRender.h"
#include "oxrmp/dialogue.hpp"
#include "xrEngine/GameFont.h"
#include "xrEngine/StringTable/StringTable.h"
#include "xrEngine/xr_input.h"
#include "xrUICore/ui_base.h"
#include "xrUICore/FontManager/FontManager.h"
#include "oxrmp/snapshot_slot.hpp"
#include <chrono>
#include <cmath>
#include <memory>

namespace oxrmp::dialogue_hud {
// Only the native owner thread mutates Writer. The HUD pass only observes an
// immutable copy. No scene pointers, fonts, or mutable widget state are retained.
using Tick=std::uint64_t;
inline Tick now(){return static_cast<Tick>(std::chrono::duration_cast<std::chrono::milliseconds>(
 std::chrono::steady_clock::now().time_since_epoch()).count());}
inline bool russian(){
 auto language=StringTable().GetCurrentLanguage();const char* l=language.c_str();
 if(!l)return false;
 std::string_view s(l);return s=="rus"||s=="ru"||s=="russian"||s=="Russian";
}
struct Snapshot {
 std::vector<dialogue_feed::Entry> speech;
 std::vector<dialogue_view::Notice> notices;
 std::vector<std::string> options;
 dialogue_pages::Page page;
 std::string npc;
 bool russian=false;
};
struct Writer {
 dialogue_feed::Recent speech;
 dialogue_view::Notices notices;
 bool dirty=false,guest=false;
 std::uint32_t generation=0;
 dialogue_pages::Page page;
};
inline Writer& state(){static Writer s;return s;}
inline SnapshotSlot<Snapshot>& display(){static SnapshotSlot<Snapshot> s;return s;}
// A numeric key must name a row from the actual HUD pass, not an offer
// received between drawing and input. Only the few rows that fit are clickable.
inline dialogue_input::Frame input_frame(){return {Device.dwFrame,Device.dwWidth,Device.dwHeight,now()};}
using PaintedMenu=dialogue_input::Painted<Snapshot,dialogue_pages::Page>;
inline PaintedMenu& painted(){static PaintedMenu m;return m;}
inline void push(std::string utf8,bool world=false){auto& s=state();s.notices.add(utf8,now(),world);s.dirty=true;}
inline void say(dialogue_feed::Line row){auto& s=state();s.speech.add(std::move(row),now());s.dirty=true;}
inline bool pending(){return !state().notices.items().empty()||!state().speech.rows().empty();}
inline void clear(){
 state()=Writer{};display().store({});painted().clear();
}
// A recovered world cannot display completion notices from the discarded future.
// Keep general notices such as recovery instructions and errors.
inline void discard_world(){
 auto& s=state();s.notices.discard_world();s.speech={};s.page={};s.dirty=true;s.generation=0;s.guest=false;
 display().store({});painted().clear();
}
inline void update(const DialogueOffer& offer,bool guest){
 auto& s=state();auto count=s.notices.items().size()+s.speech.rows().size();s.notices.expire(now());s.speech.expire(now());
 const bool show=guest&&offer.generation&&offer.npc&&!offer.options.empty();
 if(!s.dirty&&s.guest==show&&s.generation==offer.generation&&count==s.notices.items().size()+s.speech.rows().size())return;
 s.dirty=false;s.guest=show;s.generation=offer.generation;
 if(show)s.page.bind(offer);else s.page={};
 if(s.speech.rows().empty()&&s.notices.items().empty()&&!show){display().store({});return;}
 auto next=std::make_shared<Snapshot>();next->russian=russian();
 next->speech.assign(s.speech.rows().begin(),s.speech.rows().end());
 next->notices.assign(s.notices.items().begin(),s.notices.items().end());
 if(show){
  next->npc=dialogue_view::wire(offer.npc_label,64);
  next->page=s.page;
  for(const auto& opt:offer.options)
   next->options.push_back(dialogue_view::wire(opt.label,96));
 }
 display().store(std::move(next));
}
template<class Choose>
bool shortcut(const DialogueOffer& offer,unsigned key,bool eligible,Choose choose){
 if(!eligible||!offer.npc||key>=10)return false;
 const auto shown=display().load();auto& s=state();
 if(!shown||!shown->page.matches(offer)||!s.page.matches(offer))return key<8;
 const auto receipt=painted().read(shown,input_frame(),eligible);
 if(!receipt)return key<8 || offer.options.size()>dialogue_pages::per_page;
 auto page=receipt->page;
 if(key>=8){
  if(page.pages()<=1)return false;
  // Alt+9 = previous, Alt+0 = next; each guest browses independently.
  if(page.turn(key==9)){s.page=page;s.dirty=true;update(offer,true);}
 }else if(key<receipt->visible){
  if(const auto row=page.row(offer,key))choose(*row);
 }
 return true;
}
inline void draw(IUIShader& shader){
 auto data=display().load();if(!data){painted().clear();return;}
 auto* font=UI().Font().pFontLetterica16Russian;
 if(!font||!GEnv.UIRender||!shader.inited()||Device.dwWidth<160||Device.dwHeight<100){painted().clear();return;}
 // Last HUD layer, after native dialogue, PDA/journal, reticle, and fonts.
 // Borrow the existing HUD flat shader. No static renderer/font/engine pointers.
 const float w=float(Device.dwWidth),height=float(Device.dwHeight);
 const float pad=std::max(5.f,std::min(w,height)*.013f),right=w*.978f,left=right-std::min(w*.53f,640.f);
 const float top=height*.052f,lineWidth=right-left-2*pad,h=std::max(12.f,font->CurrentHeight_()+2.f);
 const auto stamp=now();const bool multi=font->IsMultibyte();const auto ru=data->russian;
 auto width=[&](std::string_view u){auto text=journal_view::font_bytes(u,multi,ru);return font->SizeOf_(text.c_str());};
 struct RenderLine{std::string text;unsigned rgb,alpha;};
 std::vector<RenderLine> lines;
 auto append=[&](const std::string& row,unsigned color,unsigned alpha,unsigned cap){
  for(const auto& part:dialogue_view::wrap(row,lineWidth,cap,width)){
   if(top+2*pad+h*(lines.size()+1)>height*.83f)break;
   lines.push_back({journal_view::font_bytes(part,multi,ru),color,alpha});
  }
 };
 const bool reveal=!data->options.empty()&&pInput&&pInput->iGetAsyncKeyState(SDL_SCANCODE_LALT);
 const auto budget=std::size_t(std::max(0.f,std::floor((height*.83f-top-2*pad)/h)));
 const auto layout=dialogue_pages::layout(budget,data->options.size());
 auto page=data->page;page.fit(layout.rows);
 std::size_t shownRows=0;
 auto menu_title=[&](){
  auto title=(data->npc.empty()?std::string("NPC"):data->npc)+journal_view::tr(ru," / Left Alt: replies",u8" / Левый Alt: ответы");
  append(title,0xacdfcau,255,1);
 };
 // While selecting, show replies first. A burst of party notices must not
 // push the quest answers off the bottom of the screen.
 if(reveal){
  if(layout.title)menu_title();
  if(layout.pager&&page.pages()>1){
   const auto at=std::to_string(page.number+1)+"/"+std::to_string(page.pages());
   const auto hint=at+journal_view::tr(ru,"   Alt+9: back   Alt+0: next",u8"   Alt+9: назад   Alt+0: далее");
   append(width(hint)<=lineWidth?hint:"9<  "+at+"  >0",0xacdfcau,255,1);
  }
  for(std::size_t i=0;i<page.size()&&i<layout.rows;++i){
   const auto before=lines.size();append(std::to_string(i+1)+". "+data->options[page.first()+i],0xe2e8ccu,250,1);
   if(lines.size()==before)break;
   ++shownRows;
  }
 }
 // Otherwise the newest peer choice stays first.
 for(auto it=data->speech.rbegin();it!=data->speech.rend();++it){
  const auto a=dialogue_feed::Recent::alpha(*it,stamp);if(!a)continue;
  const auto& s=it->line;
  append(s.player+"  >  "+s.npc,0xf4daa1u,a,2);
  append(s.phrase,0xfffcf0u,a,4);
  if(!s.npc_reply.empty())append(s.npc+": "+s.npc_reply,0xaccfc6u,a,3);
  if(s.local)append(journal_view::tr(ru,"Local conversation",u8"Личный диалог"),0x9db6b0u,a,1);
 }
 for(const auto& notice:data->notices){auto a=dialogue_view::Notices::alpha(notice,stamp);if(a)append(notice.text,0xd7deccu,a,2);}
 if(!reveal&&!data->options.empty())menu_title();
 if(lines.empty()){painted().clear();return;}
 auto& render=*GEnv.UIRender;render.SetShader(shader);
 render.StartPrimitive(12,IUIRender::ptTriList,UI().m_currentPointType);
 const auto bottom=top+pad*2+h*static_cast<float>(lines.size());
 auto rect=[&](float x1,float y1,float x2,float y2,u32 color){
  auto p=[&](float x,float y){render.PushPoint(x,y,0,color,0,0);};
  p(x1,y1);p(x2,y1);p(x1,y2);p(x2,y1);p(x2,y2);p(x1,y2);
 };
 rect(left,top,right,bottom,0xec10201cu);rect(left,top,left+2.f,bottom,0xffbd9c66u);render.FlushPrimitive();
 const auto oldColor=font->GetColor();const auto oldAlign=OXRMP_Alignment(*font);font->SetAligment(CGameFont::alLeft);
 float y=top+pad;for(const auto& row:lines){font->SetColor((row.alpha<<24)|row.rgb);font->Out(left+pad,y,"%s",row.text.c_str());y+=h;}
 font->SetAligment(oldAlign);font->SetColor(oldColor);font->OnRender();
 painted().note(data,input_frame(),page,shownRows);
}
}
