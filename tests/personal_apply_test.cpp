#include "oxrmp/personal_apply.hpp"
#include <iostream>
#include <type_traits>
using namespace oxrmp;
namespace a=personal_apply;
#define CHECK(b) do{if(!(b)){std::cerr<<"personal apply line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    static_assert(!a::native_isolation_available());
    static_assert(!std::is_constructible<a::NativeReceipt>::value&&!std::is_copy_constructible<a::NativeReceipt>::value);
    static_assert(!std::is_convertible<a::FixtureReceipt,a::NativeReceipt>::value);
    auto p=Profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"fox"),wire_version};
    const auto key=*personal::bind_guest(p,{7,8},{9,10}),other=*personal::bind_guest(p,{7,8},{11,12});
    a::Ticket t{p,{77,campaign_level_id(p.adapter),50,1024,3},{7,8},{9,10},789};
    auto foreign=personal::starter();foreign.health=310;foreign.items[3].count=9;
    auto observed=a::Audit{a::Issue::none,foreign};
    auto bytes=personal::encode(key,{4,personal::starter()});
    a::Detached replica(t,observed);
    CHECK(!replica.receipt()&&replica.apply(t,other,bytes)==a::Issue::identity);
    auto wrong=t;wrong.base.generation++;CHECK(replica.apply(wrong,key,bytes)==a::Issue::identity);
    wrong=t;wrong.target.adapter="openxray16:jupiter";CHECK(replica.apply(wrong,key,bytes)==a::Issue::identity);
    CHECK(replica.apply(t,key,personal::encode(other,{4,personal::starter()}))==a::Issue::profile);
    for(auto stop:{a::Step::clear_inherited,a::Step::stage_item,a::Step::stage_loadout,a::Step::verify}){
        CHECK(replica.apply(t,key,bytes,[&](auto step,auto n){return step!=stop||(stop==a::Step::stage_item&&n!=3);})==a::Issue::interrupted);
        CHECK(replica.state()==foreign&&!replica.receipt());
    }
    bool reentrant_rejected=false;
    CHECK(replica.apply(t,key,bytes,[&](auto,auto){reentrant_rejected=replica.apply(t,key,bytes)==a::Issue::closed;return false;})==a::Issue::interrupted);
    CHECK(reentrant_rejected&&!replica.receipt()&&replica.state()==foreign);
    CHECK(replica.state()==foreign&&!replica.receipt());
    CHECK(replica.apply(t,key,bytes)==a::Issue::none&&replica.state()==personal::starter()&&replica.receipt());
    CHECK(replica.receipt()->matches(t,4)&&!replica.receipt()->matches(wrong,4));
    CHECK(replica.apply(t,key,bytes)==a::Issue::closed&&foreign.health==310&&foreign.items[3].count==9);
    a::Detached blocked(t,{a::Issue::protected_item,{}});CHECK(blocked.apply(t,key,bytes)==a::Issue::protected_item&&!blocked.receipt());
    auto empty=personal::State{};empty.health=0;a::Detached rejoin(t,observed);
    CHECK(rejoin.apply(t,key,personal::encode(key,{5,empty}))==a::Issue::none&&rejoin.state()==empty);
    std::cout<<"staged own typed state, rejection paths, exact scope and non-native receipts passed\n";
}
