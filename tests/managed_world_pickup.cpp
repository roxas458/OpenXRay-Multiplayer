#include "managed_world_drop.hpp"
#include <iostream>
using namespace oxrmp;
namespace p=managed_supply::world_pickup;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed world pickup "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    p::Journal j;int scene{},server{},registry{},object{},entity{},other{};
    lifetime::Owner bag,placement,wrong;
    const auto now=p::Clock::now();
    const p::Key source{&scene,&server,&registry,&object,&entity,73,4,bag.mark()};
    auto key=j.begin(source,placement.mark(),now);CHECK(key&&j.blocked()&&!j.begin(source,placement.mark(),now));
    CHECK(!j.claim(*key,bag.mark(),now)&&!j.complete_removal(*key,true,now));
    j.removing(&other,73);j.removing(&registry,72);
    CHECK(!j.server_returned(*key,true,now)&&j.state(*key,now)==p::Status::recovery&&j.blocked());
    j.reset_world();auto first=j.begin(source,placement.mark(),now);CHECK(first&&!p::same(*first,*key));
    j.removing(&registry,73);CHECK(j.server_returned(*first,true,now));
    CHECK(!j.complete_removal(*first,true,now)); // mere absence without actual native client destruction is NOT a receipt
    j.destroying(&scene,73,&object);CHECK(!j.complete_removal(*first,false,now));
    CHECK(j.complete_removal(*first,true,now)&&!j.claim(*first,wrong.mark(),now));
    CHECK(j.claim(*first,bag.mark(),now)&&!j.claim(*first,bag.mark(),now));
    CHECK(j.credited(*first,now)&&!j.credited(*first,now)&&!j.blocked());
    auto second=j.begin(source,placement.mark(),now);CHECK(second);
    j.parent_changing(&scene,73);j.removing(&registry,73);CHECK(!j.server_returned(*second,true,now)&&j.blocked());
    j.reset_world();second=j.begin(source,placement.mark(),now);CHECK(second);
    j.removing(&registry,73);CHECK(j.server_returned(*second,true,now));j.destroying(&scene,73,&other);
    CHECK(j.state(*second,now)==p::Status::recovery&&!j.complete_removal(*second,true,now));
    j.reset_world();second=j.begin(source,placement.mark(),now);CHECK(second);j.removing(&registry,73);CHECK(j.server_returned(*second,true,now));
    CHECK(j.state(*second,now+std::chrono::seconds(8))==p::Status::recovery&&j.blocked());
    j.reset_world();auto bandage=source;bandage.kind=personal::Kind::bandage;second=j.begin(bandage,placement.mark(),now);CHECK(second);
    auto wrong_kind=*second;wrong_kind.kind=personal::Kind::medkit;CHECK(!p::same(*second,wrong_kind)&&!j.claim(wrong_kind,bag.mark(),now));
    j.removing(&registry,73);CHECK(j.server_returned(*second,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*second,true,now)&&!j.claim(wrong_kind,bag.mark(),now)&&j.claim(*second,bag.mark(),now)&&j.credited(*second,now));
    auto unsupported=source;unsupported.kind=personal::Kind::bread;CHECK(!j.begin(unsupported,placement.mark(),now));
    j.reset_world();second=j.begin(source,placement.mark(),now);CHECK(second);j.registry_gone(&registry);
    CHECK(j.state(*second,now)==p::Status::recovery);j.reset_world();placement.retire();CHECK(!j.begin(source,placement.mark(),now));
    auto before=personal::managed_starter();auto after=p::project(before);CHECK(after&&after->items[0].id==3&&after->items[0].count==2&&after->money==before.money&&after->health==before.health);
    before.items.erase(before.items.begin());after=p::project(before);CHECK(after&&after->items.front().kind==personal::Kind::medkit&&after->items.front().id==1&&before.items.front().id==4);
    before.items={{3,personal::Kind::medkit,64,1000,0}};CHECK(!p::project(before));
    auto starter=personal::managed_starter();auto supplies=p::project(starter,personal::Kind::bandage);CHECK(supplies&&supplies->items[0]==starter.items[0]&&supplies->items[1].id==4&&supplies->items[1].count==3);
    CHECK(!p::project(starter,personal::Kind::bread));
    auto receipt=managed_supply::world_drop::actual_receipt(p::Status::applied,*supplies);CHECK(receipt.inventory_known&&receipt.medkits==1&&receipt.bandages_known&&receipt.bandages==3);
    before.items.clear();before.money.reset();CHECK(!p::project(before));
    std::cout<<"MANAGED_WORLD_PICKUP_OK exact stock remove edges/one credit/fault fence/inventory projection\n";
}
