#include "oxrmp/protocol.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(x) do{if(!(x)){std::cerr<<"ground loot line "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
 using namespace ground_loot;
 for(const char* name:{"bandage","medkit","antirad","bread","kolbasa","conserva"}){
    const auto* local=local_section(section_id(name));CHECK(local&&std::string_view(local)==name);
 }
 CHECK(!local_section(0)&&!allowed(section_id("story_food"))&&!allowed(section_id("mod_weapon")));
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
 // Lower token is reported continuously, but its independently arriving pose
 // is momentarily too far away; a newer valid drop is not a tombstone for it.
 Book reorder;Drop early{4,section_id("medkit"),{1000,0,0}},later{5,section_id("bread"),{0,0,0}};
 Frame next{7,29,1,2,{early,later}};
 CHECK(reorder.accept(next,{0,0,0},true)&&reorder.rows()==List{later});
 ++next.revision;CHECK(reorder.accept(next,{1000,0,0},true)&&reorder.rows()==next.drops);
 Book missed;next.revision=1;CHECK(missed.accept(next,{0,0,0},true)&&missed.rows()==List{later});
 ++next.revision;next.drops={later};CHECK(missed.accept(next,{1000,0,0},true));
 ++next.revision;next.drops={early,later};CHECK(missed.accept(next,{1000,0,0},true)&&missed.rows()==List{later});
 // A pending token cannot change section while waiting to become visible.
 Book renamed;next.revision=1;CHECK(renamed.accept(next,{0,0,0},true));
 ++next.revision;next.drops.front().section=section_id("bandage");
 CHECK(renamed.accept(next,{1000,0,0},true)&&renamed.rows()==List{later});
 // The local host exact stock observation is not restricted to its own
 // story-actor reach. The peer report path retains the distance restriction.
 Book source;const Drop remote_stock{100,section_id("bandage"),{20000,0,0}};
 Frame stock{1,1,1,1,{remote_stock}};
 CHECK(source.accept_host(stock)&&source.rows()==List{remote_stock});
 stock.revision++;stock.drops.clear();CHECK(source.accept_host(stock)&&source.rows().empty());
 stock.revision++;stock.drops={remote_stock};CHECK(!source.accept_host(stock)&&source.rows().empty());
 stock.drops[0].token++;CHECK(source.accept_host(stock)&&source.rows().size()==1);
 stock.revision++;stock.drops[0].section=section_id("medkit");CHECK(!source.accept_host(stock));
 std::cout<<"bounded snapshot, proximity, removal and incarnation gates passed\n";
}
