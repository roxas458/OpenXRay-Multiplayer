#include "oxrmp/rescue.hpp"
#include <iostream>
using namespace oxrmp;
using V=RescueVerb;using H=rescue::Host;using G=rescue::Guest;using P=rescue::Phase;
#define CHECK(x) do{if(!(x)){std::cerr<<"fallback line "<<__LINE__<<'\n';return 1;}}while(false)
struct Fixture{
 H h;G local,remote;std::vector<std::uint64_t> ids{42};RescueFrame old{},bad_b{};
 bool apply(V cmd,V reply,std::uint64_t t){
  auto q=h.take();if(q.size()!=2)return false;
  for(auto& row:q){auto& g=row.first==1?local:remote;if(row.second.verb!=cmd||!g.receive(row.second))return false;
   if(reply==V::abort)continue;
   auto f=g.reply(reply,row.first+100);if(!f||!h.receive(row.first,*f,t))return false;
   if(cmd==V::seal&&row.first==42)old=*f;
  }return true;
 }
 bool init(){
  return h.seal(123,456,1,ids,0)&&apply(V::seal,V::sealed,1)&&apply(V::armed,V::abort,1)&&h.seal(123,456,2,ids,2);
 }
 bool b_fails(){
  auto q=h.take();if(q.size()!=2||!local.receive(q[0].second)||!remote.receive(q[1].second))return false;
  auto b=remote.reply(V::sealed,200);if(!b||!h.receive(42,*b,3))return false;
  bad_b=*b;auto no=local.reply(V::missing,0);return no&&h.receive(1,*no,4);
 }
};
int main(){
 Fixture a;CHECK(a.init()&&a.b_fails());CHECK(a.h.phase()==P::sealing&&a.h.current().generation==2&&a.h.current().source_generation==1);
 CHECK(!a.h.receive(42,a.old,5)&&!a.h.receive(42,a.bad_b,5)); // same old files and same B transaction, wrong challenge
 CHECK(a.apply(V::rebind,V::sealed,6)&&a.apply(V::armed,V::abort,7));CHECK(a.h.phase()==P::armed);
 CHECK(rescue::slot_generation(a.remote.current())==1);auto d=a.remote.reply(V::death,142);CHECK(d&&a.h.receive(42,*d,8));
 CHECK(a.apply(V::countdown,V::abort,9));a.h.tick(a.ids,3008);CHECK(a.apply(V::prepare,V::ready,3009));
 CHECK(a.apply(V::commit,V::loaded,3010)&&a.apply(V::finish,V::abort,3011));
 // Even if B was itself a fallback to A, the next failed C must point at A, not B.
 CHECK(a.h.seal(123,456,3,a.ids,3012)&&a.b_fails());CHECK(a.h.current().source_generation==1);
 CHECK(a.apply(V::rebind,V::sealed,3013)&&a.apply(V::armed,V::abort,3014));
 Fixture corrupt;CHECK(corrupt.init()&&corrupt.b_fails());
 auto challenge=corrupt.h.take();CHECK(challenge.size()==2&&corrupt.remote.receive(challenge[1].second));
 CHECK(!corrupt.remote.reply(V::sealed,200));auto missing=corrupt.remote.reply(V::missing,0);
 CHECK(missing&&corrupt.h.receive(42,*missing,6)&&corrupt.h.phase()==P::idle);
 auto closed=corrupt.h.take();CHECK(closed.size()==2&&closed[1].second.verb==V::abort);
 Fixture moved;CHECK(moved.init());moved.h.tick({43},3);CHECK(moved.h.phase()==P::idle);
 auto stop=moved.h.take();CHECK(stop.size()==2&&stop[1].second.verb==V::abort);
 Fixture delayed;CHECK(delayed.init());delayed.h.tick(delayed.ids,60002); // original B never reached native
 CHECK(delayed.apply(V::rebind,V::sealed,60003)&&delayed.apply(V::armed,V::abort,60004));
 std::cout<<"A retained after failed B: new per-slot receipts; rejects stale A/B, changed roster, missing A; rollback then repeated fallback ok\n";
}
