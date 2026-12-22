#include "oxrmp/handoff_wire.hpp"
#include <vector>
#include <limits>
using namespace oxrmp::handoff_wire;
#define CK(x) do{if(!(x))return __LINE__;}while(false)
int main(){
 Packet q{Stage::propose,42,0,1,7,111,oxrmp::handoff::Section::bandage,0x3f123456u,1,1};
 CK(valid(false,1,q)&&!valid(false,7,q)&&!valid(true,1,q));auto t=q;t.tx=17;t.stage=Stage::invite;
 CK(valid(true,7,t)&&!valid(true,1,t)&&!valid(false,7,t));
 std::vector<unsigned char> bytes;
 write(t,[&](std::uint64_t x,unsigned n){while(n--){bytes.push_back(static_cast<unsigned char>(x));x>>=8;}});
 CK(bytes.size()==size);std::size_t p=0;auto r=read([&](unsigned n){std::uint64_t x=0;for(unsigned i=0;i<n;++i)x|=std::uint64_t(bytes[p++])<<(8*i);return x;});
 CK(equivalent(r,t)&&r.stage==t.stage && valid(true,7,r));
 for(unsigned i=0;i<8;++i){auto bad=q;switch(i){case 0:bad.condition=0x7f800000;break;case 1:bad.remaining=0;break;case 2:bad.maximum=0;break;
 case 3:bad.target=1;break;case 4:bad.type=oxrmp::handoff::Section::unknown;break;case 5:bad.token=0;break;case 6:bad.seq=0;break;case 7:bad.tx=99;break;}CK(!valid(false,1,bad));}
 Drum book;auto a=book.propose(q,0,true);CK(a && a->tx && a->stage==Stage::invite && !book.propose(q,2,true));
 auto response=*a;response.stage=Stage::accept;CK(!book.react(response,1,100,true));response.condition--;CK(!book.react(response,7,100,true));response.condition++;
 auto rec=book.react(response,7,100,true);CK(rec&&rec->stage==Stage::recheck&&!book.react(response,7,100,true));
 auto yes=*rec;yes.stage=Stage::verify;CK(!book.react(yes,7,120,true));auto done=book.react(yes,1,120,true);CK(done&&done->stage==Stage::consented&&book.count()==0&&!book.react(yes,1,121,true));
 CK(!book.propose(q,130,true));q.seq++;CK(!book.propose(q,130,false));auto b=book.propose(q,2000,true);CK(b);auto lose=*b;lose.stage=Stage::accept;auto blocked=book.react(lose,7,2100,false);CK(blocked&&blocked->stage==Stage::blocked&&book.count()==0);
 q.seq++;auto c=book.propose(q,4000,true);CK(c);unsigned n=0;book.tick(20000,0,[&](Packet x){if(x.stage==Stage::expired)++n;});CK(n==1&&!book.count());
 q.seq++;auto d=book.propose(q,21000,true);CK(d);book.tick(21001,7,[&](Packet x){if(x.stage==Stage::expired)++n;});CK(n==2&&!book.count());
 q.seq++;auto e=book.propose(q,22000,true);CK(e);auto no=*e;no.stage=Stage::decline;auto stop=book.react(no,7,22200,true);CK(stop&&stop->stage==Stage::declined);
}
