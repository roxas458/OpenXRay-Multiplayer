#pragma once
#include "dialogue_view.hpp"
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
 std::string npc;
 bool russian=false;
};
struct Writer {
 dialogue_feed::Recent speech;
 dialogue_view::Notices notices;
 bool dirty=false,guest=false;
 std::uint32_t generation=0;
};
inline Writer& state(){static Writer s;return s;}
inline SnapshotSlot<Snapshot>& display(){static SnapshotSlot<Snapshot> s;return s;}
inline void push(std::string utf8){auto& s=state();s.notices.add(utf8,now());s.dirty=true;}
inline void say(dialogue_feed::Line row){auto& s=state();s.speech.add(std::move(row),now());s.dirty=true;}
inline bool pending(){return !state().notices.items().empty()||!state().speech.rows().empty();}
inline void clear(){
 state()=Writer{};display().store({});
}
inline void update(const DialogueOffer& offer,bool guest){
 auto& s=state();auto count=s.notices.items().size()+s.speech.rows().size();s.notices.expire(now());s.speech.expire(now());
 const bool show=guest&&offer.generation&&offer.npc&&!offer.options.empty();
 if(!s.dirty&&s.guest==show&&s.generation==offer.generation&&count==s.notices.items().size()+s.speech.rows().size())return;
 s.dirty=false;s.guest=show;s.generation=offer.generation;
 if(s.speech.rows().empty()&&s.notices.items().empty()&&!show){display().store({});return;}
 auto next=std::make_shared<Snapshot>();next->russian=russian();
 next->speech.assign(s.speech.rows().begin(),s.speech.rows().end());
 next->notices.assign(s.notices.items().begin(),s.notices.items().end());
 if(show){
  next->npc=dialogue_view::wire(offer.npc_label,64);
  for(auto& o:offer.options){
   if(next->options.size()==8)break;
   next->options.push_back(dialogue_view::wire(o.label,96));
  }
 }
 display().store(std::move(next));
}
inline void draw(IUIShader& shader){
 auto data=display().load();if(!data)return;
 auto* font=UI().Font().pFontLetterica16Russian;
 if(!font||!GEnv.UIRender||!shader.inited()||Device.dwWidth<160||Device.dwHeight<100)return;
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
 // Keep the newest peer choice in view, even on a small screen or when failed
 // requests/system notices arrive in a burst while the host's talk window is up.
 for(auto it=data->speech.rbegin();it!=data->speech.rend();++it){
  const auto a=dialogue_feed::Recent::alpha(*it,stamp);if(!a)continue;
  const auto& s=it->line;
  append(s.player+"  >  "+s.npc,0xf4daa1u,a,2);
  append(s.phrase,0xfffcf0u,a,4);
  if(s.local)append(journal_view::tr(ru,"Local conversation",u8"Личный диалог"),0x9db6b0u,a,1);
 }
 for(const auto& notice:data->notices){auto a=dialogue_view::Notices::alpha(notice,stamp);if(a)append(notice.text,0xd7deccu,a,2);}
 if(!data->options.empty()){
  const bool reveal=pInput&&pInput->iGetAsyncKeyState(SDL_SCANCODE_LALT);
  append((data->npc.empty()?std::string("NPC"):data->npc)+journal_view::tr(ru," / Left Alt: replies",u8" / Левый Alt: ответы"),0xacdfcau,255,1);
  if(reveal)for(std::size_t i=0;i<data->options.size();++i)append(std::to_string(i+1)+". "+data->options[i],0xe2e8ccu,250,1);
 }
 if(lines.empty())return;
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
}
}
