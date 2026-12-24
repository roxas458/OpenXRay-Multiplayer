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
    std::cout<<"exact pending Offer token envelope, typed axes and bounded host-body feedback only\n";
}
