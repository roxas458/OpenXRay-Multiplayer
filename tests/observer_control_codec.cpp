#include "oxrmp/observer_control.hpp"
#include <iostream>
using namespace oxrmp;
using namespace companion_input;
#define CHECK(x) do{if(!(x)){std::cerr<<"observer codec "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token t{123,UINT64_C(0x100000001),4,99};const Permit p{{123,55,1},2}; // outer epoch is never truncated
    const observer_control::Frame f{t,{Op::feedback,p,7,{},{{-100,2000,300},-12000,1000}},-4100};
    auto b=observer_control::wire::encode(f);auto d=observer_control::wire::decode(b.data(),b.size());
    CHECK(b.size()==86&&d&&d->token==t&&d->input.body==f.input.body&&d->input.seq==7&&d->input.permit==p&&d->pitch==-4100);
    for(std::size_t n=0;n<b.size();++n){CHECK(!observer_control::wire::decode(b.data(),n));}
    b.push_back(0);CHECK(!observer_control::wire::decode(b.data(),b.size()));
    auto wrong=f;wrong.input.permit.key.session++;CHECK(observer_control::wire::encode(wrong).empty());
    wrong=f;wrong.pitch=9000;CHECK(observer_control::wire::encode(wrong).empty());
    CHECK(observer_control::wire::encode({t,{Op::use,p,1,{}}}).empty());
    auto hello=observer_control::wire::encode({t,{Op::hello}});CHECK(hello.size()==40&&observer_control::wire::decode(hello.data(),hello.size()));
    auto move=observer_control::wire::encode({t,{Op::move,p,1,{80,10,18000,-8900}}});CHECK(move.size()==74&&observer_control::wire::decode(move.data(),move.size()));
    // A real channel-two body may arrive before its separate reliable
    // rotating permit. Stage only one next-window observation; no view
    // exists until an independently received exact permit confirms it.
    using namespace std::chrono;
    const auto at=steady_clock::time_point{}+seconds(10);
    observer_control::FeedbackCrossing crossing;
    auto future=f;++future.input.permit.window;++future.input.seq;
    auto other=future;++other.input.permit.key.serial;
    CHECK(!crossing.stage(t,p,false,7,other,at));
    other=future;++other.input.permit.window;CHECK(!crossing.stage(t,p,false,7,other,at));
    other=future;++other.token.peer;CHECK(!crossing.stage(t,p,false,7,other,at));
    CHECK(!crossing.stage(t,p,false,7,f,at));
    CHECK(crossing.stage(t,p,false,7,future,at));
    CHECK(!crossing.stage(t,p,false,7,future,at+milliseconds(100))); // duplicate cannot renew arrival
    auto promoted=crossing.confirm(t,future.input.permit,7,at+milliseconds(150));
    CHECK(promoted&&promoted->sequence==8&&promoted->observation&&promoted->observation->at==at&&promoted->observation->view.body==future.input.body);
    CHECK(!crossing.confirm(t,future.input.permit,7,at+milliseconds(151)));
    observer_control::FeedbackCrossing burst;auto newer=future;++newer.input.seq;++newer.input.body.position[0];
    CHECK(burst.stage(t,p,false,7,future,at)&&burst.stage(t,p,false,7,newer,at+milliseconds(50)));
    CHECK(!burst.stage(t,p,false,7,future,at+milliseconds(70)));
    const auto latest=burst.confirm(t,future.input.permit,7,at+milliseconds(100));
    CHECK(latest&&latest->sequence==9&&latest->observation&&latest->observation->at==at+milliseconds(50)&&latest->observation->view.body==newer.input.body);
    // Expired early feedback is consumed only as a sequence floor after
    // real permit confirmation. It can never become fresh body feedback.
    CHECK(crossing.stage(t,p,false,7,future,at));
    promoted=crossing.confirm(t,future.input.permit,7,at+milliseconds(hold_ms));
    CHECK(promoted&&promoted->sequence==8&&!promoted->observation);
    CHECK(crossing.stage(t,p,false,7,future,at));
    auto wrong_permit=future.input.permit;++wrong_permit.key.serial;
    CHECK(!crossing.confirm(t,wrong_permit,7,at+milliseconds(100)));
    crossing.clear();CHECK(!crossing.confirm(t,future.input.permit,7,at+milliseconds(150)));
    // Initial still-unarmed verified offer can stage window one only;
    // the actual permit is still independently required, not inferred.
    auto first=f;first.input.permit.window=1;first.input.seq=1;
    CHECK(!crossing.stage(t,{},false,0,first,at)&&!crossing.stage(t,{},true,0,f,at));
    CHECK(crossing.stage(t,{},true,0,first,at));
    crossing.clear_for(first.input.permit.key);CHECK(!crossing.confirm(t,first.input.permit,0,at+milliseconds(50)));
    CHECK(crossing.stage(t,{},true,0,first,at));
    promoted=crossing.confirm(t,first.input.permit,0,at+milliseconds(90));
    CHECK(promoted&&promoted->observation&&promoted->observation->at==at);
    std::cout<<"exact pending Offer token envelope, typed axes and bounded host-body feedback only\n";
}
