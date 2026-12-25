#include "managed_supply_debit.hpp"
#include "observer_action_panel.hpp"
#include <iostream>

using namespace oxrmp;
namespace d=managed_supply::debit;
namespace g=native_guest_lifecycle;
namespace oa=observer_action;
#define CHECK(z) do{if(!(z)){std::cerr<<"managed supply debit "<<__LINE__<<": " #z "\n";return 1;}}while(false)
int main(){
    using K=personal::Kind;
    auto before=personal::managed_starter();before.money=481;before.health=423;
    before.items={{3,K::medkit,2,1000,0},{4,K::bandage,1,1000,0},{7,K::medkit,2,1000,0},{9,K::bread,1,1000,0}};
    auto expected=before;expected.items.erase(expected.items.begin());expected.items[1].count=1;
    auto after=d::project(before,K::medkit,3);CHECK(after&&*after==expected);
    CHECK(!d::project(before,K::medkit,0)&&!d::project(before,K::medkit,5)&&!d::project(before,K::pm,1));
    auto passive=before;passive.items.push_back({10,K::pm,1,513,6});
    const auto with_pm=d::project(passive,K::medkit,3);
    CHECK(with_pm&&with_pm->items.back()==passive.items.back()&&!d::project(passive,K::pm,1)&&!d::project(passive,K::ammo9x18,1));
    auto active=passive;active.hand=10;
    const auto active_after=d::project(active,K::medkit,1);
    CHECK(pending_inventory::managed_state(active)&&active_after&&active_after->hand==10&&active_after->items.back()==active.items.back());
    CHECK(!d::project(active,K::pm,1)&&!d::project(active,K::ammo9x18,1));
    auto missing=before;missing.money={};CHECK(!d::project(missing,K::medkit,1));
    auto dead=before;dead.health=0;CHECK(!d::project(dead,K::medkit,1));

    g::Gate gate;int server{},base{},level{},host{},story{},client{},actor{},other_client{},other_actor{};
    lifetime::Owner book,cl,row,other_cl,other_row,bag;
    CHECK(gate.install({&server,&base,&level,&host,&story,0},book.mark(),&actor,[](void*,g::Boundary){return false;}));
    auto c=gate.track_candidate(book.mark(),&client,cl.mark());CHECK(c);
    auto r=gate.track_row(book.mark(),*c,10,&actor,row.mark());CHECK(r);
    const g::Gate::ChildOwner owner{*r,10,&actor,&client};
    auto oc=gate.track_candidate(book.mark(),&other_client,other_cl.mark());CHECK(oc);
    auto other=gate.track_row(book.mark(),*oc,12,&other_actor,other_row.mark());CHECK(other);
    const g::Gate::ChildOwner destination{*other,12,&other_actor,&other_client};
    std::array<int,3> objects{},entities{};std::array<lifetime::Owner,3> life;
    d::Plan plan{K::medkit,3,before,*after,{},bag.mark()};
    for(std::size_t n=0;n<3;++n){
        const auto id=static_cast<std::uint16_t>(21+n);
        auto t=gate.track_child(book.mark(),*r,id,&entities[n],life[n].mark());CHECK(t);
        plan.units.push_back({static_cast<std::uint16_t>(n<2?3:7),id,&objects[n],&entities[n],life[n].mark(),*t});
        CHECK(gate.owns_child(book.mark(),owner,*t,id,&entities[n],life[n].mark()));
        CHECK(!gate.owns_child(book.mark(),destination,*t,id,&entities[n],life[n].mark()));
    }
    CHECK(d::valid(plan)&&d::same(plan,plan));
    auto changed=plan;changed.after.money=482;CHECK(!d::valid(changed));
    changed=plan;changed.units[0].logical=7;CHECK(!d::valid(changed)); // first logical stack must be consumed
    changed=plan;changed.units[1].native=changed.units[0].native;CHECK(!d::valid(changed));
    changed=plan;changed.units[1].birth=changed.units[0].birth;CHECK(!d::valid(changed));
    changed=plan;changed.units[1].object=&actor;CHECK(d::valid(changed)&&!d::same(plan,changed));
    auto& first=plan.units.front();
    auto moved=gate.move_child(book.mark(),owner,destination,first.ticket,first.native,first.entity,first.birth);CHECK(moved);
    CHECK(!gate.owns_child(book.mark(),owner,first.ticket,first.native,first.entity,first.birth)&&
          gate.owns_child(book.mark(),destination,*moved,first.native,first.entity,first.birth));
    auto back=gate.move_child(book.mark(),destination,owner,*moved,first.native,first.entity,first.birth);CHECK(back);
    changed=plan;changed.units.front().ticket=*back;
    CHECK(d::valid(changed)&&!d::same(plan,changed)); // same pointer/ID/birth, stale ownership receipt
    CHECK(gate.untrack_child(book.mark(),*back));life[0].retire();CHECK(!d::valid(plan)&&!d::valid(changed));
    for(std::size_t n=1;n<3;++n)CHECK(gate.untrack_child(book.mark(),plan.units[n].ticket));
    CHECK(gate.untrack_row(book.mark(),*r)&&gate.untrack_row(book.mark(),*other)&&gate.untrack_candidate(book.mark(),*c)&&
        gate.untrack_candidate(book.mark(),*oc)&&gate.close(book.mark()));

    // Existing OA wire holds a single count byte. Only read-only successful
    // inspection can contain a managed stack; all old mutations remain strict.
    const oa::Frame sample{{9,17,2,7},{{9,1,1},2},oa::Op::receipt,{},false,{1,oa::Kind::inspect,oa::Result::inspected,64,true}};
    auto receipt=[&](std::uint8_t n)->std::optional<oa::Frame>{auto f=sample;f.receipt.medkits=n;const auto bytes=oa::wire::encode(f);return oa::wire::decode(bytes.data(),bytes.size());};
    for(std::uint8_t n:{0,1,2,7,64}){auto read=receipt(n);CHECK(read&&read->receipt.medkits==n);}
    CHECK(!receipt(65)&&!receipt(255)&&!oa::valid(oa::Kind::pickup_medkit,{oa::Result::picked_up,2,true})&&
          !oa::valid(oa::Kind::drop_medkit,{oa::Result::dropped,2,true})&&!oa::valid(oa::Kind::inspect,{oa::Result::denied,2,true}));
    static_surface::ActionPanel panel;auto r64=sample.receipt;
    panel.update({static_surface::PairingPhase::paired,r64},static_surface::ActionPanel::Clock::now());
    const auto lines=panel.lines(false,true);
    bool actual=false;
    for(const auto& line:lines){CHECK(line.find("G: drop")==std::string::npos&&line.find("F: pick")==std::string::npos);
        actual|=line.find("result): 64")!=std::string::npos;}
    CHECK(actual);
    std::cout<<"MANAGED_SUPPLY_DEBIT_OK exact logical projection, one-use native births, read-only 64-unit count\n";
}
