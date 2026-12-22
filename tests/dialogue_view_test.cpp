#include "../adapters/openxray16/dialogue_view.hpp"
#include <iostream>
using namespace oxrmp::dialogue_view;
static int check(bool ok,int line){if(!ok)std::cerr<<"dialogue_view_test.cpp:"<<line<<" failed\n";return ok?0:1;}
#define TEST(expr) do{if(check(bool(expr),__LINE__))return 1;}while(false)
int main(){
 const std::string rus="\xc2\xfb\xe1\xee\xf0: \xb8\xe6. 100%"; // CP1251
 const std::string utf="\xd0\x92\xd1\x8b\xd0\xb1\xd0\xbe\xd1\x80: \xd1\x91\xd0\xb6. 100%";
 TEST(label(rus.c_str(),true,96)==utf);
 TEST(label(utf.c_str(),true,96)==utf);
 TEST(label((utf+"\x1b\xff").c_str(),true,96)==utf);
 TEST(for_font(utf,false,true)==rus);TEST(for_font(utf,true,true)==utf);
 TEST(label("\x93" "Hi" "\x94",false,64)=="\xe2\x80\x9cHi\xe2\x80\x9d");
 TEST(label("  NPC\x1b\x14\n%c[red]Speaker  100%\r",true,64)=="NPC Speaker 100%");
 TEST(wire("head\xe2\x80\xae" "end\xe2\x80\x8b")=="headend");
 TEST(wire(std::string("quest\0\n%p %n",12))=="quest %p %n");
 TEST(label(rus.c_str(),true,1).empty());TEST(label(rus.c_str(),true,3)==utf.substr(0,2));
 TEST(valid_utf8(label(std::string(3200,'z').c_str(),false,96)));TEST(label(nullptr,true,96).empty());
 TEST(!valid_utf8("\xc0\xbf"));TEST(!valid_utf8("\xe0\x80\xaf"));TEST(!valid_utf8("\xed\xa0\x80"));TEST(!valid_utf8("\xf4\x90\x80\x80"));
 TEST(for_font("\xf0\x9f\x8e\xae",true,false)=="?");TEST(for_font("\xf0\x9f\x8e\xae",false,false)=="?");
 Notices model;model.add("P1",0);model.add("P2",1);model.add("P3",2);model.add("P4",3);
 TEST(model.items().size()==3&&model.items().front().text=="P2"&&model.items().back().text=="P4");
 TEST(Notices::alpha(model.items().front(),1000)==255);
 TEST(Notices::alpha(model.items().front(),5900)>0&&Notices::alpha(model.items().front(),5900)<255);
 model.expire(6502);TEST(model.items().size()==1&&model.items().front().text=="P4");model.clear();TEST(model.items().empty());
 auto width=[](std::string_view s){float w=0;Rune c=0;for(size_t i=0;i<s.size();){auto n=next(s,i,c);if(!n)return 1000.f;i+=n;++w;}return w;};
 auto lines=wrap("P3: one two three four",8,2,width);
 TEST(lines.size()==2&&lines[0]=="P3: one"&&lines[1]=="two t...");
 for(auto& row:wrap(utf,8,2,width))TEST(valid_utf8(row)&&width(row)<=8);
 TEST(wrap("a",0,3,width).empty());TEST(wrap(utf,12,0,width).empty());
 std::cout<<"bounded dialogue labels, Russian legacy/UTF-8, wrapping and notice lifecycle: pass\n";
}
