#include "oxrmp/journal.hpp"
#include "oxrmp/protocol.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
 JournalKey first{88,100,0},repeat{88,200,0},sameTick{88,200,1};
 JournalRow r{first,0,QuestPhase::active,true,"\xd0\x94\xd0\xbe\xd0\xbb\xd0\xb3","Go to the ship"};
 auto obj=r;obj.objective=1;obj.phase=QuestPhase::completed;obj.title="";auto again=r;again.key=repeat;auto twin=again;twin.key=sameTick;
 JournalBook b{0,2,{r,obj,again,twin}};CHECK(valid_journal(b));
 auto dup=b;dup.rows.push_back(r);CHECK(!valid_journal(dup));dup=b;dup.rows[1].objective=2;CHECK(!valid_journal(dup));
 dup=b;dup.rows[0].title.assign(journal_title_max+1,'x');CHECK(!valid_journal(dup));
 dup=b;dup.rows[0].description="bad\ncontrol";CHECK(!valid_journal(dup));
 JournalStore host; CHECK(host.observe(b));CHECK(!host.observe(b));auto original=host.book();
 auto h=journal_plan(91,{},original);CHECK(h.count==4&&!h.prefix&&!h.suffix&&h.level==91);
 JournalReceiver guest;CHECK(!guest.begin(90,h));CHECK(guest.begin(91,h));CHECK(!guest.book());
 for(unsigned i=0;i<4;i++){JournalPiece row{91,1,static_cast<std::uint16_t>(i),b.rows[i]};
   Message m{Kind::journal_row,1};m.journal_piece=row;auto wire=encode(m);CHECK(!wire.empty());auto d=decode(wire.data(),wire.size());CHECK(d&&d->journal_piece.row==row.row);
   CHECK(!decode(wire.data(),wire.size()-1));m.id=2;CHECK(encode(m).empty());
   if(i==1){CHECK(!guest.append(92,row));}CHECK(guest.append(91,row));if(i<3)CHECK(!guest.book());}
 CHECK(guest.book()->rows==b.rows&&!guest.begin(91,h));
 b.rows[1].description="\xd0\x9d\xd0\xb0\xd0\xb9\xd1\x82\xd0\xb8\x20\xd1\x82\xd0\xb0\xd0\xb9\xd0\xbd\xd0\xb8\xd0\xba";CHECK(host.observe(b));auto h2=journal_plan(91,original,host.book());CHECK(h2.prefix==1&&h2.suffix==2);
 CHECK(guest.begin(91,h2));CHECK(guest.book()->revision==1);CHECK(!guest.append(91,{91,1,1,b.rows[1]}));CHECK(guest.append(91,{91,2,1,b.rows[1]}));CHECK(guest.book()->revision==2&&guest.book()->rows==b.rows);
 auto old=host.book(); b.rows.clear();CHECK(host.observe(b));auto h3=journal_plan(91,old,host.book());CHECK(guest.begin(91,h3));CHECK(guest.book()->rows.empty());CHECK(guest.book()->omitted==2);
 Message header{Kind::journal_header,1};header.journal_header=h3;auto v=encode(header);CHECK(v.size()>12&&decode(v.data(),v.size()));header.journal_header.prefix=9;CHECK(encode(header).empty());
 JournalReceiver late;CHECK(!late.begin(91,h2));CHECK(late.begin(91,journal_plan(91,{},host.book())));CHECK(late.book()->rows.empty());
 return 0;
}
