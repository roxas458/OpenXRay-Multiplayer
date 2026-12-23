#include "oxrmp/rescue.hpp"
#include "oxrmp/protocol.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed: "<<__LINE__<<" "<<#x<<"\n";return 1;} } while(false)
int main(){
 using V=RescueVerb; using P=rescue::Phase;
 rescue::Host h; rescue::Guest guests[3]; const std::vector<std::uint64_t> ids{2,3};
 CHECK(!h.seal(123,456,1,{2,2},1)); CHECK(h.seal(123,456,1,ids,1));
 auto run=[&](V verb,V reply,std::uint64_t now){
  auto q=h.take(); if(q.size()!=3)return false;
  for(auto& row:q){auto id=row.first;auto& g=guests[id-1];
   if(row.second.verb!=verb||!g.receive(row.second)||g.receive(row.second))return false;
   if(reply==V::abort)continue;
   auto f=g.reply(reply,100+id); if(!f||!h.receive(id,*f,now)||h.receive(id,*f,now))return false;
  } return true;
 };
 CHECK(run(V::seal,V::sealed,2)); CHECK(run(V::armed,V::abort,3)); CHECK(h.phase()==P::armed);
 auto d=guests[1].reply(V::death,102); CHECK(d&&h.receive(2,*d,10)); CHECK(!h.receive(3,*d,10));CHECK(!h.receive(2,*d,10));
 CHECK(run(V::countdown,V::abort,11));h.tick(ids,3011);CHECK(run(V::prepare,V::ready,3012));
 CHECK(run(V::commit,V::loaded,3013)); CHECK(run(V::finish,V::abort,3014));
 CHECK(h.phase()==P::armed&&!h.receive(2,*d,3015));
 auto d2=guests[2].reply(V::death,103); CHECK(d2&&h.receive(3,*d2,4000));CHECK(run(V::countdown,V::abort,4001));
 h.tick(ids,7001);CHECK(run(V::prepare,V::ready,7002));auto cmds=h.take();CHECK(cmds.size()==3);
 h.tick({2},7003);CHECK(h.phase()==P::recovery);CHECK(!h.seal(123,456,2,{2},7004));
 rescue::Host timeout;CHECK(timeout.seal(123,456,1,ids,4));timeout.take();timeout.tick(ids,100004);CHECK(timeout.phase()==P::idle);
 auto cancelled=timeout.take();CHECK(cancelled.size()==3&&cancelled.front().second.verb==V::abort);
 CHECK(!timeout.seal(123,456,1,ids,100005));CHECK(timeout.seal(123,456,2,ids,100006));
 auto seal=timeout.take()[0].second;Message m{Kind::rescue_command,1};m.rescue=seal;
 auto bytes=encode(m);CHECK(!bytes.empty());auto decoded=decode(bytes.data(),bytes.size());CHECK(decoded&&decoded->rescue.roster==seal.roster);
 for(size_t n=0;n<bytes.size();++n)CHECK(!decode(bytes.data(),n));
 bytes.push_back(0);CHECK(!decode(bytes.data(),bytes.size()));m.id=2;CHECK(encode(m).empty());m.kind=Kind::rescue_reply;CHECK(encode(m).empty());
 std::cout<<"v16 immutable per-member seal, two deaths, quorum, stale/partial/timeout and wire passed\n";
}
