#include "oxrmp/journal.hpp"
#include "oxrmp/remote_native_journal.hpp"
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
 // A delayed row from the pre-load epoch can have the same level, revision, index and key.
 JournalBook scoped;scoped.rows={r};JournalStore st;CHECK(st.observe(scoped,3));
 JournalReceiver mir;auto sh=journal_plan(91,{},st.book());CHECK(sh.epoch==3&&!mir.begin(91,sh,1));
 CHECK(mir.begin(91,sh,3)&&!mir.complete_book());
 JournalPiece stale{91,1,0,r,1},good{91,1,0,r,3};
 CHECK(!mir.append(91,stale,3)&&!mir.append(91,stale,1)&&!mir.append(91,good,1));
 CHECK(mir.append(91,good,3)&&mir.complete_book()&&mir.complete_book()->epoch==3);
 Message frame{Kind::journal_row,1};frame.journal_piece=good;auto raw=encode(frame);
 CHECK(raw.size()>4&&decode(raw.data(),raw.size())->journal_piece.epoch==3);
 raw[raw.size()-4]=2;CHECK(!decode(raw.data(),raw.size()));
 frame.kind=Kind::journal_header;frame.journal_header=sh;raw=encode(frame);
 CHECK(raw.size()>4&&decode(raw.data(),raw.size())->journal_header.epoch==3);
 CHECK(!decode(raw.data(),raw.size()-4)); // a previous generation-less packet isn't a baseline
 JournalStore later;CHECK(later.observe(scoped,5));CHECK(!valid_journal_header(journal_plan(91,st.book(),later.book())));
 // The authenticated active native journal accepts only typed complete
 // parts for the exact role world/token, never arbitrary quest commands.
 namespace rj=remote_native_journal;namespace oj=observer_journal;namespace nr=native_guest_role;
 const nr::Frame ack{nr::Op::acknowledge,{{1,2,3,4},5,3,9,10,{11,12,13,{14,15}}},16,{17,18}};
 const bootstrap::Token checkpoint{90,2,4,8};rj::Frame subscribe{rj::Op::subscribe,checkpoint,ack.scope.token,44,1,ack};subscribe.tag.fill(0x5a);
 const auto sub=rj::wire::encode(subscribe);CHECK(rj::wire::decode(sub.data(),sub.size())&&!rj::host_to_guest(subscribe.op));
 // The original ordered ACK and subsequent read reach the host after
 // expiry. Consume only the read serial, do not revoke or install the role.
 namespace motion=remote_native_motion;using Ms=std::chrono::milliseconds;
 using Decision=rj::Admission;using Time=motion::Clock::time_point;
 struct Sample{nr::Frame frame;Time at;};
 for(const int rtt:{180,200}){
   const Time sent{Ms(1000)};const auto delayed=sent+Ms(700+rtt/2);
   std::array<std::optional<Sample>,motion::active_feedback_receipts> ring{};
   auto first_grant=ack;first_grant.op=nr::Op::grant;ring[0]=Sample{first_grant,sent};
   auto next=ack;++next.sequence;++next.solved.step;++next.scope.actor_sequence;++next.scope.game_sequence;
   auto next_grant=next;next_grant.op=nr::Op::grant;ring[1]=Sample{next_grant,delayed};
   auto admit=[&](const nr::Frame& wanted,const std::optional<nr::Frame>& installed,std::uint64_t serial,
                   std::uint64_t seen,const std::optional<nr::Frame>& floor){
     return rj::read_admission(wanted,installed,next.scope,next.solved,ack.sequence,next.sequence,
        installed?installed->sequence:0,ring,delayed+Ms(rtt/2),serial,seen,floor);
   };
   CHECK(admit(ack,{},1,0,{})==Decision::consumed);
   CHECK(admit(next,{},2,1,{})==Decision::invalid); // issued, not confirmed
   CHECK(admit(next,next,2,1,{})==Decision::attach);
   CHECK(admit(next,next,2,2,next)==Decision::consumed);
   CHECK(admit(next,next,3,2,next)==Decision::consumed); // no rebase, no cursor reset
   CHECK(admit(next,next,5,2,next)==Decision::invalid);
   auto other=ack;other.scope.identity.member[0]++;CHECK(admit(other,next,3,2,next)==Decision::invalid);
   other=ack;other.scope.world+=2;CHECK(admit(other,next,3,2,next)==Decision::invalid);
   other=ack;other.sequence+=5;CHECK(admit(other,next,3,2,next)==Decision::invalid);
   other=ack;other.solved.step--;CHECK(admit(other,next,3,2,next)==Decision::invalid);
   CHECK(!rj::waiting_for_read(0,sent,sent)&&rj::waiting_for_read(1,sent,sent+Ms(749)));
   CHECK(!rj::waiting_for_read(1,sent,sent+Ms(750))&&rj::waiting_for_read(1,sent,sent-Ms(1)));
   auto retry=subscribe;retry.serial=2;retry.ack=next;
   auto bytes=rj::wire::encode(retry);auto decoded=rj::wire::decode(bytes.data(),bytes.size());
   CHECK(decoded&&decoded->serial==2&&decoded->ack.sequence==next.sequence);
 }
 oj::Frame part;part.token=ack.scope.token;part.sequence=1;part.part=oj::Part::header;part.header=sh;
 rj::Frame signed_header{rj::Op::part,checkpoint,ack.scope.token,44,1,ack};signed_header.journal=part;signed_header.tag.fill(0x5a);
 const auto signed_bytes=rj::wire::encode(signed_header);const auto decoded_header=rj::wire::decode(signed_bytes.data(),signed_bytes.size());
 CHECK(decoded_header&&decoded_header->journal&&decoded_header->journal->header.epoch==3&&rj::host_to_guest(decoded_header->op));
 for(std::size_t n=0;n<signed_bytes.size();++n)CHECK(!rj::wire::decode(signed_bytes.data(),n));
 auto wrong=signed_header;wrong.journal->header.omitted=1;CHECK(rj::wire::encode(wrong).empty());
 wrong=signed_header;wrong.journal->header.epoch=5;CHECK(rj::wire::encode(wrong).empty());
 wrong=signed_header;wrong.journal->sequence=2;CHECK(rj::wire::encode(wrong).empty());
 wrong=signed_header;wrong.native=checkpoint;CHECK(rj::wire::encode(wrong).empty());
 part.part=oj::Part::row;part.sequence=2;part.row=good;signed_header.serial=2;signed_header.journal=part;
 const auto row_bytes=rj::wire::encode(signed_header);const auto decoded_row=rj::wire::decode(row_bytes.data(),row_bytes.size());
 CHECK(decoded_row&&decoded_row->journal&&decoded_row->journal->row.row==r);
 part.part=oj::Part::withdraw;part.sequence=3;signed_header.serial=3;signed_header.journal=part;
 const auto withdrawal=rj::wire::encode(signed_header);CHECK(rj::wire::decode(withdrawal.data(),withdrawal.size()));
 // Long late-join histories and objective changes share the same exact
 // revision and logical sequence, even though eight rows share one packet.
 JournalBook complete{}; for(unsigned i=0;i<400;++i){
   auto row=r;row.key={std::uint64_t(700+i),std::uint64_t(i+1),0};
   row.phase=i%3==0?QuestPhase::active:i%3==1?QuestPhase::completed:QuestPhase::failed;
   complete.rows.push_back(row);row.objective=1;complete.rows.push_back(row);
 }
 JournalStore large;CHECK(large.observe(complete,3));
 JournalReceiver target;CHECK(target.begin(91,journal_plan(91,{},large.book()),3));
 rj::Frame run{rj::Op::rows,checkpoint,ack.scope.token,44,2,ack};run.tag.fill(0x5a);
 for(std::size_t offset=0;offset<complete.rows.size();offset+=journal_run_max){
   run.serial=offset+2;run.run.clear();
   for(std::size_t i=offset;i<std::min(offset+journal_run_max,complete.rows.size());++i)
     run.run.push_back({91,1,std::uint16_t(i),complete.rows[i],3});
   auto packet=rj::wire::encode(run);const auto decoded=rj::wire::decode(packet.data(),packet.size());
   CHECK(decoded&&decoded->run.size()==run.run.size()&&rj::host_to_guest(decoded->op));
   auto bad=run;bad.run.back().epoch=5;CHECK(rj::wire::encode(bad).empty());
   bad=run;bad.run.back().index++;CHECK(rj::wire::encode(bad).empty());
   bad=run;bad.serial=UINT32_MAX;CHECK(rj::wire::encode(bad).empty());
   CHECK(!target.append_run(91,bad.run,5));
   if(offset==0){bad=run;bad.run.back().revision=2;CHECK(!target.append_run(91,bad.run,3));}
   CHECK(target.append_run(91,decoded->run,3));CHECK(!target.append_run(91,decoded->run,3));
   if(offset+journal_run_max<complete.rows.size())CHECK(!target.complete_book());
 }
 CHECK(target.complete_book()&&target.complete_book()->rows==complete.rows);
 // A new task phase after the front of a long history must not cause
 // the host to resubmit the same confirmed prefix forever.
 const auto first_edition=large.book();
 JournalReceiver busy;CHECK(busy.begin(91,journal_plan(91,{},first_edition),3));
 for(std::size_t k=0;k<200;++k)CHECK(busy.append(91,{91,1,std::uint16_t(k),complete.rows[k],3},3));
 complete.rows[300].phase=QuestPhase::failed;
 CHECK(large.observe(complete,3));
 const auto rebase=journal_pending_plan(91,first_edition,large.book(),200);
 CHECK(rebase.base==1&&rebase.prefix==200&&rebase.revision==2&&!rebase.suffix);
 CHECK(!busy.begin(91,rebase,3)); // ordinary legacy receiver cannot accept a partial base
 auto forged=rebase;forged.prefix=201;CHECK(!busy.begin(91,forged,3,true));
 forged=rebase;forged.epoch=5;CHECK(!busy.begin(91,forged,5,true));
 CHECK(busy.begin(91,rebase,3,true)&&!busy.complete_book());
 for(std::size_t k=200;k<complete.rows.size();++k)CHECK(busy.append(91,{91,2,std::uint16_t(k),complete.rows[k],3},3));
 CHECK(busy.complete_book()&&busy.complete_book()->rows==complete.rows);
 return 0;
}
