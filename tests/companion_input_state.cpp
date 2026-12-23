#include "oxrmp/companion_input_wire.hpp"
#include <iostream>
using namespace oxrmp::companion_input;
#define CHECK(b) do{if(!(b)){std::cerr<<"control state "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    Slot s({701,1,1}), other({701,2,1});auto a=s.issue(100),b=other.issue(100);CHECK(a&&b&&a->key.serial!=b->key.serial);
    const Move east{0,80,9000,-100},west{0,-100,-9000,200};
    Input i{*a,1,east};CHECK(!other.move(i,120)&&s.move(i,120)&&!s.move(i,121));
    CHECK(s.take(125)->move->side==80&&!s.take(125)->use);
    CHECK(s.use({*a,1,{}},155)&&!s.use({*a,1,{}},156));
    CHECK(s.take(160)->use&&!s.take(160)->use);
    CHECK(!s.screen({*a,2,{}},161,true)&&!s.screen({*a,2,{}},470,true));
    CHECK(!s.move({*a,2,{100,100,0,0}},201));
    CHECK(s.move({*a,4,west},240)&&!s.move({*a,3,east},267));
    CHECK(!s.take(700)); // disconnected input times out rather than leaving the axis latched
    CHECK(!s.move({*a,5,east},900)); // old queued movement cannot become fresh on arrival
    auto v=s.issue(900);CHECK(v);CHECK(!s.use({*a,2,{}},910));CHECK(s.move({*v,5,east},930));
    CHECK(!s.take(1190));
    // A genuinely delayed reliable Use with a never-seen sequence still
    // expires against host issue time. It cannot consume the newer grant.
    CHECK(!s.use({*a,3,{}},1200)&&!s.take(1200));
    CHECK(s.use({*v,3,{}},1200)&&s.take(1201)->use&&!s.take(1201));
    // Fresh receipt of an unexpired but OLD challenge may not extend its issuer's time budget.
    CHECK(s.move({*v,6,west},1500));CHECK(s.take(1530)&&!s.take(1560));
    auto newer=s.issue(1600);CHECK(newer&&!s.move({*v,7,east},1600));
    s.stop();CHECK(!s.take(1600)&&!s.issue(1601)&&!s.move({*newer,8,east},1602));
    for(const auto op:{Op::permit,Op::move,Op::use,Op::stop}){
        auto f=Packet{op,*newer,op==Op::move||op==Op::use?5u:0u,op==Op::move?west:Move{}};
        auto bytes=wire::encode(f);auto parsed=wire::decode(bytes.data(),bytes.size());
        CHECK(parsed&&parsed->permit==f.permit&&parsed->seq==f.seq&&parsed->op==op&&parsed->axes==f.axes);
        for(std::size_t n=0;n<bytes.size();++n)CHECK(!wire::decode(bytes.data(),n));
        bytes.push_back(0);CHECK(!wire::decode(bytes.data(),bytes.size()));
    }
    std::cout<<"bounded intent state: exact permit, replay/expiry/retire, optional use pulse once\n";
}
