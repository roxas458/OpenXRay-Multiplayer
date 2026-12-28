#pragma once
#include "dialogue_view.hpp"
#include "dialogue_pages.hpp"
#include "dialogue_input.hpp"
#include "dialogue_feed.hpp"
#include "dialogue_hud_style.hpp"
#include "dialogue_card_skin.hpp"
#include "xrUICore/XML/UITextureMaster.h"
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
inline void draw(IUIShader& shader,bool watching=false){
 auto data=display().load();if(!data){painted().clear();return;}
 auto* font=UI().Font().pFontLetterica16Russian;
 if(!Device.b_is_Active||!font||!GEnv.UIRender||!shader.inited()||Device.dwWidth<160||Device.dwHeight<100){painted().clear();return;}
 // Last HUD layer, after native dialogue, PDA/journal, reticle, and fonts.
 // Use the installed CoP message-box atlas, not a bundled game asset. The
 // cached engine texture is borrowed only for this native owner draw. Mods
 // without this stock ID retain the compact charcoal beveled fallback.
 const bool reveal=!data->options.empty()&&pInput&&pInput->iGetAsyncKeyState(SDL_SCANCODE_LALT);
 auto geometry=dialogue_hud_style::metrics(float(Device.dwWidth),float(Device.dwHeight),
    font->CurrentHeight_()+3.f,reveal);
 if(watching)geometry.limit=std::min(geometry.limit,float(Device.dwHeight)*.46f-geometry.gap);
 const float left=geometry.left,right=geometry.right,pad=geometry.pad,h=geometry.line;
 const float lineWidth=geometry.text_width();
 if(lineWidth<=0.f||!geometry.rows(geometry.top)){painted().clear();return;}
 const auto stamp=now();const bool multi=font->IsMultibyte();const auto ru=data->russian;
 auto width=[&](std::string_view u){auto text=journal_view::font_bytes(u,multi,ru);return font->SizeOf_(text.c_str());};
 // One compact card per conversation instead of a single tall green block.
 // Native answer rows retain priority and the exact painted-key witness.
 struct RenderLine{std::string text;unsigned rgb,alpha;};
 struct Card{std::vector<RenderLine> lines;unsigned alpha=255,accent=0xc9a16bu;std::size_t headings=0;float top=0,bottom=0;};
 std::vector<Card> cards;
 float nextTop=geometry.top;
 auto append=[&](Card& card,const std::string& row,unsigned color,unsigned cap,std::string_view prefix={}){
  const auto available=geometry.rows(nextTop);
  if(card.lines.size()>=available)return;
  const auto parts=dialogue_view::wrap(row,lineWidth,std::min<std::size_t>(cap,available-card.lines.size()),width);
  if(!dialogue_card_skin::readable_option(parts,prefix))return;
  for(const auto& part:parts){
   card.lines.push_back({journal_view::font_bytes(part,multi,ru),color,card.alpha});
  }
 };
 auto commit=[&](Card&& card){
  if(card.lines.empty())return;
  card.top=nextTop;card.bottom=geometry.bottom(nextTop,card.lines.size());
  nextTop=card.bottom+geometry.gap;cards.push_back(std::move(card));
 };
 const auto layout=dialogue_pages::layout(geometry.rows(nextTop),data->options.size());
 auto page=data->page;page.fit(layout.rows);
 std::size_t shownRows=0;
 auto menu_title=[&](Card& card){
  auto title=(data->npc.empty()?std::string("NPC"):data->npc)+journal_view::tr(ru," / Left Alt: replies",u8" / Левый Alt: ответы");
  append(card,title,0xffd69au,1);card.headings=card.lines.size();
 };
 if(reveal){
  Card menu;menu.accent=0xb3ad82u;
  if(layout.title)menu_title(menu);
  if(layout.pager&&page.pages()>1){
   const auto at=std::to_string(page.number+1)+"/"+std::to_string(page.pages());
   const auto hint=at+journal_view::tr(ru,"   Alt+9: back   Alt+0: next",u8"   Alt+9: назад   Alt+0: далее");
   append(menu,width(hint)<=lineWidth?hint:"9<  "+at+"  >0",0xbbab92u,1);
  }
  for(std::size_t i=0;i<page.size()&&i<layout.rows;++i){
   const auto before=menu.lines.size();const auto prefix=std::to_string(i+1)+". ";
   append(menu,prefix+data->options[page.first()+i],0xffe8d0u,1,prefix);
   if(menu.lines.size()==before)break;
   ++shownRows;
  }
  commit(std::move(menu));
 }
 for(auto it=data->speech.rbegin();it!=data->speech.rend();++it){
  const auto a=dialogue_feed::Recent::alpha(*it,stamp);if(!a)continue;
  // Do not display a lone sender when the actual selected reply won't fit.
  if(geometry.rows(nextTop)<2)break;
  const auto& s=it->line;Card speech;speech.alpha=a;
  append(speech,s.player+"  >  "+s.npc,0xffc97du,geometry.rows(nextTop)>2?2:1);
  speech.headings=speech.lines.size();
  append(speech,s.phrase,0xffe8d0u,4); // original CoP warm dialogue ink
  if(speech.lines.size()==speech.headings)continue;
  if(!s.npc_reply.empty())append(speech,s.npc+": "+s.npc_reply,0xe3c7a6u,3);
  if(s.local)append(speech,journal_view::tr(ru,"Local conversation",u8"Личный диалог"),0xa89b87u,1);
  commit(std::move(speech));
 }
 for(const auto& notice:data->notices){
  const auto a=dialogue_view::Notices::alpha(notice,stamp);if(!a)continue;
  Card card;card.alpha=a;card.accent=0x9d9585u;append(card,notice.text,0xe2d6c6u,2);commit(std::move(card));
 }
 if(!reveal&&!data->options.empty()){
  Card hint;hint.accent=0xb3ad82u;menu_title(hint);commit(std::move(hint));
 }
 if(cards.empty()){painted().clear();return;}
 dialogue_card_skin::Skin skin(&shader);
 for(const auto& card:cards)skin.draw(geometry,card.top,card.bottom,card.alpha,card.accent,card.headings,card.lines.size());
 const auto oldColor=font->GetColor();const auto oldAlign=OXRMP_Alignment(*font);font->SetAligment(CGameFont::alLeft);
 for(const auto& card:cards){
  float y=card.top+pad;
  for(const auto& row:card.lines){font->SetColor((row.alpha<<24)|row.rgb);font->Out(left+pad,y,"%s",row.text.c_str());y+=h;}
 }
 font->SetAligment(oldAlign);font->SetColor(oldColor);font->OnRender();
 painted().note(data,input_frame(),page,shownRows);
}
}
