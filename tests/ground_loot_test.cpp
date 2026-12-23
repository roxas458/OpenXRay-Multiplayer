#include "oxrmp/protocol.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(x) do{if(!(x)){std::cerr<<"ground loot line "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
 using namespace ground_loot;
 const Drop a{1,section_id("medkit"),{100,-40,200}},b{2,section_id("bandage"),{300,0,0}};
 Frame f{7,29,1,2,{a,b}};
 Message m{Kind::ground_snapshot,1};m.ground=f;
 const auto bytes=encode(m);CHECK(bytes.size()==12+8+4+4+8+1+2*24);
 auto parsed=decode(bytes.data(),bytes.size());CHECK(parsed&&parsed->ground.drops==f.drops);
 for(std::size_t n=0;n<bytes.size();++n)CHECK(!decode(bytes.data(),n));
 auto extra=bytes;extra.push_back(0);CHECK(!decode(extra.data(),extra.size()));
 m.ground.drops={a,a};CHECK(encode(m).empty());m.ground.drops={b,a};CHECK(encode(m).empty());
 m.ground=f;m.ground.drops[0].section=section_id("story_note");CHECK(encode(m).empty());
 m.ground=f;m.kind=Kind::ground_report;m.id=3;CHECK(encode(m).empty());m.id=2;CHECK(!encode(m).empty());
 Message gate{Kind::ground_gate,1};gate.ground={7,29,0,0,{}};CHECK(encode(gate).size()==24);
 Book book;CHECK(book.accept(f,{0,0,0},true));CHECK(!book.accept(f,{0,0,0},true));
 f.revision++;f.drops={b};CHECK(book.accept(f,{900000,0,0},false));
 f.revision++;f.drops={a,b};CHECK(book.accept(f,{0,0,0},true)&&book.rows()==List{b}); // cannot revive a retired token
 f.revision++;f.drops={Drop{3,section_id("antirad"),{9000,0,0}}};CHECK(book.accept(f,{0,0,0},true)&&book.rows().empty()); // invalid new origin never pins previous item
 f.revision++;CHECK(book.accept(f,{9000,0,0},false)&&book.rows().empty());f.revision++;CHECK(book.accept(f,{9000,0,0},true)&&book.rows()==f.drops);
 f.revision++;f.drops[0].section=section_id("bandage");CHECK(book.accept(f,{9000,0,0},true)&&book.rows().front().section==section_id("antirad"));
 f.revision++;f.drops={};CHECK(book.accept(f,{0,0,0},false));
 std::cout<<"bounded snapshot, proximity, removal and incarnation gates passed\n";
}
