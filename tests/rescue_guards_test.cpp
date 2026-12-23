#include "oxrmp/rescue.hpp"
#include <iostream>
using namespace oxrmp;
using V=RescueVerb;using H=rescue::Host;using G=rescue::Guest;using P=rescue::Phase;
#define CHECK(x) do{if(!(x)){std::cerr<<"guard line "<<__LINE__<<'\n';return 1;}}while(false)
struct Fixture{
 H h;G local,remote;std::vector<std::uint64_t> ids{42};
 bool pair(V command,V reply,std::uint64_t t){
  auto batch=h.take();if(batch.size()!=2)return false;
  for(auto& row:batch){auto& g=row.first==1?local:remote;if(row.second.verb!=command||!g.receive(row.second))return false;
   if(reply==V::abort)continue;
   auto f=g.reply(reply,row.first+100);if(!f||!h.receive(row.first,*f,t))return false;
  }return true;
 }
 bool arm(){return h.seal(123,456,55,ids,0)&&pair(V::seal,V::sealed,1)&&pair(V::armed,V::abort,1);}
 bool die(){auto f=remote.reply(V::death,142);return f&&h.receive(42,*f,2);}
};
int main(){
 Fixture a;CHECK(a.arm()&&a.die());a.h.tick({43},3);CHECK(a.h.phase()==P::idle); // same size, new player
 CHECK(a.pair(V::abort,V::abort,3)); // abort for episode 1 can arrive before unsent countdown at episode 0
 auto past=a.remote.current();
 CHECK(!a.h.seal(123,456,55,{43},4));CHECK(a.h.seal(123,456,56,{43},4));CHECK(!a.h.receive(43,past,6));
 Fixture b;CHECK(b.arm()&&b.die()&&b.pair(V::countdown,V::abort,3));b.h.tick(b.ids,3002);
 auto prep=b.h.take();CHECK(prep.size()==2);CHECK(b.local.receive(prep[0].second)&&b.remote.receive(prep[1].second));
 CHECK(!b.remote.reply(V::ready,999));auto ready=b.remote.reply(V::ready,142);CHECK(ready);
 CHECK(!b.h.receive(999,*ready,3004));auto wrong=*ready;wrong.session++;CHECK(!b.h.receive(42,wrong,3004));
 wrong=*ready;wrong.fingerprint++;CHECK(!b.h.receive(42,wrong,3004));CHECK(b.h.phase()==P::idle);
 auto blocked=b.h.take();CHECK(blocked.size()==2&&blocked[1].second.verb==V::abort&&!blocked[1].second.recovery);
 Fixture c;CHECK(c.arm()&&c.die()&&c.pair(V::countdown,V::abort,3));c.h.tick(c.ids,3002);
 CHECK(c.pair(V::prepare,V::ready,3003));auto commit=c.h.take();CHECK(commit.size()==2);
 CHECK(c.local.receive(commit[0].second));auto loaded=c.local.reply(V::loaded,101);CHECK(loaded&&c.h.receive(1,*loaded,3004));
 c.h.tick(c.ids,63005);CHECK(c.h.phase()==P::recovery);
 auto uncertain=c.h.take();CHECK(uncertain.size()==2&&uncertain[0].second.recovery);
 auto not_on_disk=c.remote.reply(V::missing,0);CHECK(not_on_disk); // closed before post-commit abort, never received a COMMIT
 CHECK(c.remote.receive(uncertain[1].second)&&c.remote.recovery());
 CHECK(!c.remote.receive(commit[1].second));CHECK(!c.h.seal(123,456,56,c.ids,63006));
 Fixture d;CHECK(d.arm());auto missing=d.remote.reply(V::missing,0);CHECK(missing&&d.h.receive(42,*missing,5));
 CHECK(d.h.phase()==P::idle);CHECK(!d.h.receive(42,*missing,6));
 std::cout<<"bounded prepare, invalid seat, unconsumed countdown and postcommit recovery guards passed\n";
}
