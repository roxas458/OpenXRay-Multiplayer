#pragma once
#include "dialogue_view.hpp"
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
 std::vector<dialogue_view::Notice> notices;
 std::vector<std::string> options;
 std::string npc;
 bool russian=false;
};
struct Writer {
 dialogue_view::Notices notices;
 bool dirty=false,guest=false;
 std::uint32_t generation=0;
};
inline Writer& state(){static Writer s;return s;}
inline SnapshotSlot<Snapshot>& display(){static SnapshotSlot<Snapshot> s;return s;}
inline void push(std::string utf8){auto& s=state();s.notices.add(utf8,now());s.dirty=true;}
inline bool pending(){return !state().notices.items().empty();}
inline void clear(){
 state()=Writer{};display().store({});
}
inline void update(const DialogueOffer& offer,bool guest){
 auto& s=state();auto count=s.notices.items().size();s.notices.expire(now());
 const bool show=guest&&offer.generation&&offer.npc&&!offer.options.empty();
 if(!s.dirty&&s.guest==show&&s.generation==offer.generation&&count==s.notices.items().size())return;
 s.dirty=false;s.guest=show;s.generation=offer.generation;
 if(s.notices.items().empty()&&!show){display().store({});return;}
 auto next=std::make_shared<Snapshot>();next->russian=russian();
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
inline void draw(){
 auto data=display().load();if(!data)return;
 auto* font=UI().Font().pFontLetterica16Russian;if(!font||!Device.dwWidth||!Device.dwHeight)return;
 // The shared font does not expose an alignment getter; leave its alignment
 // alone. This anchor and width remain on-screen with left, right or center
 // alignment, even when Actor_Feel has just used the font centered.
 float w=float(Device.dwWidth),height=float(Device.dwHeight);
 float anchor=w*.77f,lineWidth=std::max(16.f,w*.21f);
 float y=height*.075f,h=std::max(12.f,font->CurrentHeight_()+1);
 auto oldColor=font->GetColor();auto stamp=now();bool multi=font->IsMultibyte();
 auto width=[&](std::string_view u){auto text=dialogue_view::for_font(u,multi,data->russian);return font->SizeOf_(text.c_str());};
 auto print=[&](const std::string& row,unsigned rgb,unsigned alpha,unsigned lines){
  for(auto& part:dialogue_view::wrap(row,lineWidth,lines,width)){
   if(y+h>height*.87f)break;
   auto native=dialogue_view::for_font(part,multi,data->russian);
   font->SetColor((alpha<<24)|rgb);font->Out(anchor,y,"%s",native.c_str());y+=h;
  }
 };
 for(auto& notice:data->notices){
  auto a=dialogue_view::Notices::alpha(notice,stamp);if(a)print(notice.text,0xf2e5b7u,a,3);
 }
 if(!data->options.empty()){
  bool reveal=pInput&&pInput->iGetAsyncKeyState(SDL_SCANCODE_LALT);
  std::string title=data->npc.empty()?(data->russian?"\xd0\xa1\xd0\xbe\xd0\xb1\xd0\xb5\xd1\x81\xd0\xb5\xd0\xb4\xd0\xbd\xd0\xb8\xd0\xba":"NPC"):data->npc;
  print(title+(data->russian?" / \xd0\x9b\xd0\xb5\xd0\xb2\xd1\x8b\xd0\xb9 \x41lt: \xd0\xbe\xd1\x82\xd0\xb2\xd0\xb5\xd1\x82\xd1\x8b":" / Left Alt: replies"),0xabdfceu,255,2);
  if(reveal)for(std::size_t i=0;i<data->options.size();++i)
   print(std::to_string(i+1)+". "+data->options[i],0xe2e8ccu,250,1);
 }
 font->SetColor(oldColor);
}
}
