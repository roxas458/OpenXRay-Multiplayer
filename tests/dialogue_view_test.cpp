#include "../adapters/openxray16/dialogue_pages.hpp"
#include "../adapters/openxray16/dialogue_input.hpp"
#include "../adapters/openxray16/dialogue_invite_window.hpp"
#include "../adapters/openxray16/dialogue_view.hpp"
#include "../adapters/openxray16/dialogue_hud_style.hpp"
#include <iostream>
#include <utility>
using namespace oxrmp::dialogue_view;
static int check(bool ok,int line){if(!ok)std::cerr<<"dialogue_view_test.cpp:"<<line<<" failed\n";return ok?0:1;}
#define TEST(expr) do{if(check(bool(expr),__LINE__))return 1;}while(false)
int main(){
 // Several hidden render frames used to leave live buttons in a hidden HUD;
 // suppress selection after a skipped pass, modal/hidden flag, resize or blur.
 {
  using namespace oxrmp::dialogue_input;
  Painted<int,int> drawn;const auto owner=std::make_shared<const int>(4),other=std::make_shared<const int>(4);
  Frame at{20,640,480,100};
  drawn.note(owner,at,2,3);
  auto success=drawn.read(owner,{21,640,480,112},true);
  TEST(success&&success->visible==3&&success->page==2);
  TEST(!drawn.read(owner,{22,640,480,130},true));
  TEST(!drawn.read(owner,{21,640,480,111},false));
  TEST(!drawn.read(owner,{21,800,600,111},true));
  TEST(!drawn.read(owner,{21,640,480,601},true));
  TEST(!drawn.read(other,at,true));drawn.clear();TEST(!drawn.read(owner,at,true));
  drawn.note(owner,{UINT32_MAX,640,480,99},1,2);TEST(drawn.read(owner,{0,640,480,100},true));
  Presses keys;const int next=39,otherKey=13;
  TEST(!keys.held(next)&&!keys.release(otherKey)&&!keys.remember(-1));
  TEST(keys.remember(next)&&keys.held(next)&&!keys.held(otherKey));
  TEST(!keys.release(otherKey)&&keys.held(next)); // Alt or an unrelated key released first
  TEST(keys.release(next)&&!keys.held(next)&&!keys.release(next));
  TEST(keys.remember(next));keys.clear();TEST(!keys.held(next)&&!keys.held(9999));
 }
 // Exercise the same per-frame row budget and page navigation as the renderer:
 // every row remains reachable when only 1, 2, 3 or 4 lines physically fit.
 {
  oxrmp::DialogueOffer o{3,2,4,6,{},"Guide"};
  for(unsigned i=0;i<17;++i)o.options.push_back({i+1,"Answer"});
  for(unsigned budget=1;budget<=15;++budget){
   const auto l=oxrmp::dialogue_pages::layout(budget,o.options.size());
   TEST(l.rows>=1&&l.rows<=8&&l.rows+std::size_t(l.title)+std::size_t(l.pager)<=budget);
   oxrmp::dialogue_pages::Page p;p.bind(o);p.fit(l.rows);std::size_t next=0;
   do{for(std::size_t i=0;i<p.size();++i)TEST(p.row(o,i)==next++);}while(p.turn(true));
   TEST(next==o.options.size());TEST(!p.row(o,p.size()));
  }
  TEST(oxrmp::dialogue_pages::layout(0,8).rows==0);
  TEST(oxrmp::dialogue_pages::layout(3,8).rows==1);
  TEST(oxrmp::dialogue_pages::layout(12,5).rows==5);
  TEST(oxrmp::dialogue_pages::opening_window(1,8,20).rows==0);
  for(std::size_t budget=2;budget<=24;++budget)for(std::size_t count=1;count<=8;++count)for(std::size_t total=1;total<=32;++total){
    const auto intro=oxrmp::dialogue_pages::opening_window(budget,count,total);
    TEST(intro.rows>=1&&intro.rows<=4&&intro.rows<=total);
    const auto occupied=intro.rows+std::size_t(intro.title)+std::size_t(intro.pager);
    TEST(occupied<budget);
    const auto replies=oxrmp::dialogue_pages::after_opening(budget-occupied,count);
    TEST(replies.rows>=1&&replies.rows<=count&&replies.rows+std::size_t(replies.pager)<=budget-occupied);
  }
 }
 // The first host arrival check can fail while walking up to the NPC.
 // Free Play stays manual; changing NPC/peer/session never stores an action.
 {
  using W=oxrmp::dialogue_invites::Window;using namespace std::chrono;
  W w;const auto t=W::Clock::time_point{};
  auto first=w.observe(2,1,t,true);TEST(first.first&&first.attempt);
  TEST(!w.observe(2,1,t+milliseconds(249),true).attempt);
  auto again=w.observe(2,1,t+milliseconds(250),true);TEST(!again.first&&again.attempt);
  TEST(!w.observe(2,1,t+seconds(8),true).attempt);
  auto other=w.observe(3,1,t+seconds(8),false);TEST(other.first&&!other.attempt);
  TEST(!w.observe(3,1,t+seconds(9),false).attempt);
  TEST(!w.observe(0,0,t+seconds(9),true).attempt);
  TEST(w.observe(4,1,t+seconds(10),true).first);
 }

 // The forwarded ACK is not evidence that the remote stock UI actually opened.
 {
  using W=oxrmp::dialogue_invites::GuestWait;using namespace std::chrono;
  W w;const auto t=W::Clock::time_point{};
  w.sent(2,30);TEST(!w.timeout(t+seconds(20))); // no forwarded ACK yet
  w.reply(true,t);w.sent(2,31);w.reply(false,t+seconds(1)); // busy second invite must not erase the first
  w.offered(3,30);w.offered(2,31);TEST(!w.timeout(t+seconds(8)));
  TEST(w.timeout(t+seconds(9)));TEST(!w.timeout(t+seconds(10)));
  w.sent(2,31);w.reply(true,t);w.offered(2,31);TEST(!w.timeout(t+seconds(10)));
  w.sent(2,31);w.reply(true,t);w={};TEST(!w.timeout(t+seconds(10)));
 }

 // Native row 17 is the first choice on page 3. A changed offer never
 // reinterprets this page as a choice in the next conversation.
 {
  oxrmp::DialogueOffer o{7,2,3,4,{},"Guide"};
  for(unsigned i=0;i<17;++i)o.options.push_back({i+1,"Answer"});
  oxrmp::dialogue_pages::Page p;p.bind(o);
  if(p.pages()!=3||p.row(o,0)!=0u||p.turn(false)||!p.turn(true)||p.row(o,7)!=15u||
     !p.turn(true)||p.row(o,0)!=16u||p.row(o,1)||p.turn(true))return 10;
  auto next=o;++next.generation;
  if(p.row(next,0))return 11;
  p.bind(next);if(p.number||p.row(next,7)!=7u)return 12;
  p.bind({});if(p.size()||p.row(next,0)||p.turn(true))return 13;
 }

 const std::string rus="\xc2\xfb\xe1\xee\xf0: \xb8\xe6. 100%"; // CP1251
 const std::string utf="\xd0\x92\xd1\x8b\xd0\xb1\xd0\xbe\xd1\x80: \xd1\x91\xd0\xb6. 100%";
 TEST(label(rus.c_str(),true,96)==utf);
 TEST(label(utf.c_str(),true,96)==utf);
 TEST(label((utf+"\x1b\xff").c_str(),true,96)==utf);
 // All authored byte slots preserve the old first-match reverse map (even
 // the duplicated undefined CP1252 slots); common alphabet lookup is O(1).
 for(bool ru:{false,true}){
  for(unsigned b=0;b<=255;++b){
   const auto cp=decode_byte(b,ru);
   unsigned expected=0;while(expected<256&&decode_byte(expected,ru)!=cp)++expected;
   TEST(static_cast<unsigned char>(legacy(cp,ru))==expected);
  }
  TEST(legacy(0x10ffff,ru)=='?');
 }
 TEST(for_font(utf,false,true)==rus);TEST(for_font(utf,true,true)==utf);
 TEST(label("\x93" "Hi" "\x94",false,64)=="\xe2\x80\x9cHi\xe2\x80\x9d");
 TEST(label("  NPC\x1b\x14\n%c[red]Speaker  100%\r",true,64)=="NPC Speaker 100%");
 TEST(wire("head\xe2\x80\xae" "end\xe2\x80\x8b")=="headend");
 TEST(wire(std::string("quest\0\n%p %n",12))=="quest %p %n");
 TEST(label(rus.c_str(),true,1).empty());TEST(label(rus.c_str(),true,3)==utf.substr(0,2));
 TEST(valid_utf8(label(std::string(3200,'z').c_str(),false,96)));TEST(label(nullptr,true,96).empty());
 TEST(!valid_utf8("\xc0\xbf"));TEST(!valid_utf8("\xe0\x80\xaf"));TEST(!valid_utf8("\xed\xa0\x80"));TEST(!valid_utf8("\xf4\x90\x80\x80"));
 TEST(for_font("\xf0\x9f\x8e\xae",true,false)=="?");TEST(for_font("\xf0\x9f\x8e\xae",false,false)=="?");
 // Recovery drops only old world-specific notices, not recovery instructions.
 { Notices n;n.add("Quest completed",1,true);n.add("Recovery slot",2);n.add("Quest accepted",3,true);
   n.discard_world();TEST(n.items().size()==1&&n.items().front().text=="Recovery slot"); }
 Notices model;model.add("P1",0);model.add("P2",1);model.add("P3",2);model.add("P4",3);
 TEST(model.items().size()==3&&model.items().front().text=="P2"&&model.items().back().text=="P4");
 TEST(Notices::alpha(model.items().front(),1000)==255);
 TEST(Notices::alpha(model.items().front(),5900)>0&&Notices::alpha(model.items().front(),5900)<255);
 model.expire(6502);TEST(model.items().size()==1&&model.items().front().text=="P4");model.clear();TEST(model.items().empty());
 auto width=[](std::string_view s){float w=0;Rune c=0;for(size_t i=0;i<s.size();){auto n=next(s,i,c);if(!n)return 1000.f;i+=n;++w;}return w;};
 auto lines=wrap("P3: one two three four",8,2,width);
 TEST(lines.size()==2&&lines[0]=="P3: one"&&lines[1]=="two t...");
 for(auto& row:wrap(utf,8,2,width))TEST(valid_utf8(row)&&width(row)<=8);
 // Regression: a font whose complete width is not the sum of its
 // isolated glyph widths must never submit a clipped ellipsis/last glyph.
 auto nonadditive=[&](std::string_view text){return width(text)+float(text.size()>1?2:0);};
 for(const auto& row:wrap("P3: one two three four",8,3,nonadditive))TEST(nonadditive(row)<=8);
 // Synthetic multibyte private greeting longer than the old 384/256 byte
 // truncation bounds. Normalize then retain every original printed word.
 const std::string word="\xd1\x81\xd0\xbb\xd0\xbe\xd0\xb2\xd0\xbe";
 std::string long_opening;
 for(int i=0;i<50;++i){if(i)long_opening+=' ';long_opening+=word;}
 TEST(long_opening.size()>382&&long_opening.size()<opening_text_limit);
 TEST(opening_label(long_opening.c_str(),true)==long_opening&&opening_wire(long_opening)==long_opening);
 TEST(wire(long_opening).size()<=256);
 const auto full_rows=wrap_opening(long_opening,19,width);
 std::string joined;for(const auto& row:full_rows){TEST(valid_utf8(row)&&width(row)<=19&&row.find("...")==std::string::npos);if(!joined.empty())joined+=' ';joined+=row;}
 TEST(joined==long_opening&&full_rows.size()>4);
 const std::string edge(opening_text_limit,'a');
 TEST(opening_label(edge.c_str(),false)==edge&&opening_label((edge+" ").c_str(),false)==edge);
 TEST(opening_label((edge+"b").c_str(),false).empty()&&opening_wire(edge+"b").empty());
 const std::string legacy(384,char(0xe0));TEST(opening_label(legacy.c_str(),true).size()==opening_text_limit);
 TEST(opening_label((legacy+char(0xe0)).c_str(),true).empty());
 TEST(wrap_opening(edge,9,width).size()>4&&wrap_opening(edge,0,width).empty());
 TEST(wrap("a",0,3,width).empty());TEST(wrap(utf,12,0,width).empty());
 { using oxrmp::dialogue_hud_style::metrics;
   const auto wide=metrics(1920,1080,22,false),replies=metrics(1920,1080,22,true);
   TEST(wide.width()<=460.01f&&wide.left>1410.f&&wide.right<1920.f);
   TEST(replies.width()>wide.width()&&replies.rows(replies.top)>8);
   for(const auto dims:{std::pair<float,float>{1920,1080},{1280,720},{640,480},{3440,1440}}){
     const auto m=metrics(dims.first,dims.second,20,false);
     TEST(m.text_width()>0&&m.right<dims.first&&m.left>=0&&m.rows(m.top)>=2);
     TEST(m.bottom(m.top,m.rows(m.top))<=m.limit&&m.rows(m.limit)==0);
     const auto after=m.bottom(m.top,2)+m.gap;
     TEST(m.rows(after)<m.rows(m.top));
   }
   TEST(metrics(120,80,20,false).rows(0)==0);
   for(const auto dims:{std::pair<float,float>{1920,1080},{1280,720},{640,480},{320,240},{3440,1440}}){
     for(bool watching:{false,true}){
       const auto r=oxrmp::dialogue_hud_style::managed_regions(dims.first,dims.second,20.f,8,watching);
       TEST(r.speech.limit+r.speech.gap<=r.lower.top+.001f);
       TEST(r.lower.limit<=dims.second&&r.lower.rows(r.lower.top)>0);
       TEST(r.speech.bottom(r.speech.top,r.speech.rows(r.speech.top))<=r.lower.top);
     }
   }
 }
 std::cout<<"bounded dialogue labels, Russian legacy/UTF-8, wrapping and notice lifecycle: pass\n";
}
