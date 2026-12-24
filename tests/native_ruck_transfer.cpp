#include "native_ruck_transfer.hpp"
#include <iostream>
using namespace oxrmp;
namespace tr=native_item_move;namespace li=live_inventory;namespace p=personal;namespace gs=guest_story;
#define CHECK(x) do{if(!(x)){std::cerr<<"ruck transfer line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
struct Bag{};struct Obj{};struct Client{};struct Item{};
int main(){
    Bag a,b;Obj pa,pb;Client ca,cb;Item kit,other;
    std::vector<Item*> aa{&other,&kit},ar{&kit,&other},ba{},br{};std::vector<std::uint16_t> sa{10,31},sb{};
    Bag* inv=&a;Obj* parent=&pa;Client* owner=&ca;std::uint16_t pid=71;float aw=3,bw=0;std::uint32_t af=1,bf=1;
    using Tx=tr::NativeFields<std::vector<Item*>,std::vector<std::uint16_t>,Bag,Obj,Client,Item>;
    Tx::Refs refs{aa,ar,ba,br,sa,sb,&kit,31,inv,&a,&b,parent,&pa,&pb,pid,71,72,owner,&ca,&cb,aw,bw,2.f,1.f,af,bf,7};
    auto t=Tx::prepare(refs);CHECK(t&&t->before());CHECK(inv==&a&&parent==&pa&&pid==71&&owner==&ca&&aa.size()==2&&ba.empty());
    CHECK(t->commit()&&t->after()&&!t->commit());
    CHECK(inv==&b&&parent==&pb&&pid==72&&owner==&cb&&aw==2&&bw==1&&af==7&&bf==7);
    CHECK(aa==std::vector<Item*>{&other}&&ar==std::vector<Item*>{&other}&&sa==std::vector<std::uint16_t>{10});
    CHECK(ba==std::vector<Item*>{&kit}&&br==std::vector<Item*>{&kit}&&sb==std::vector<std::uint16_t>{31});
    CHECK(t->rollback()&&!t->commit()&&!t->rollback());CHECK(inv==&a&&parent==&pa&&pid==71&&owner==&ca&&aw==3&&bw==0&&af==1&&bf==1);
    t=Tx::prepare(refs);CHECK(t);aa.push_back(&kit);CHECK(!t->commit());aa.pop_back();CHECK(inv==&a&&owner==&ca);
    t=Tx::prepare(refs);CHECK(t&&t->commit());pid=99;CHECK(!t->rollback()); // external divergence, caller must fence; never guessing old owner
    pid=72;CHECK(t->rollback());
    sb.push_back(31);CHECK(!Tx::prepare(refs));sb.clear();
    refs.to_inventory=&a;CHECK(!Tx::prepare(refs));refs.to_inventory=&b;
    const party_profile::World world{{11,12},{13,14}};const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"ruck-transfer"),wire_version};
    const auto ma=p::bind_guest(profile,{9,10},{15,16}),mb=p::bind_guest(profile,{9,10},{17,18});CHECK(ma&&mb);
    lifetime::Owner scene,al,ao,ak,bl,bo,bk,cl;int sc=0,a0=0,a1=0,a2=0,b0=0,b1=0,b2=0,entity=0,ob=0;
    const gs::Scope sa0{gs::Role::host_participant,profile,world,*ma,{19,20},21,2,1,71,42,scene.mark(),al.mark(),ao.mark(),ak.mark(),&sc,&a0,&a0,&a1,&a2,&ca};
    const gs::Scope sb0{gs::Role::host_participant,profile,world,*mb,{19,20},21,3,1,72,43,scene.mark(),bl.mark(),bo.mark(),bk.mark(),&sc,&b0,&b0,&b1,&b2,&cb};
    const li::Map am{al.mark(),{{7,31,cl.mark(),&ob,&entity}}},bm{bl.mark(),{}};
    const p::State aps{990,0,0,0,{{7,p::Kind::medkit,1,1000,0}}},bps{980,0,0,0,{}};
    auto p0=tr::plan(sa0,sb0,am,bm,aps,bps,31);CHECK(p0&&p0->from.children.empty()&&p0->to.children.size()==1&&p0->to.children[0].birth.same(cl.mark())&&p0->to.children[0].entity==&entity);
    CHECK(p0->from_state.items.empty()&&p0->to_state.items.size()==1&&p0->to_state.items.front().kind==p::Kind::medkit&&p0->to_state.health==980);
    auto wrong=sb0;wrong.generation=3;CHECK(!tr::plan(sa0,wrong,am,bm,aps,bps,31));
    auto wrong_map=bm;wrong_map.children=am.children;CHECK(!tr::plan(sa0,sb0,am,wrong_map,aps,bps,31));
    auto weapon=aps;weapon.items.front().kind=p::Kind::pm;CHECK(!tr::plan(sa0,sb0,am,bm,weapon,bps,31));
    tr::ReplicaGate replica;CHECK(replica.idle()&&replica.stage(7)&&replica.waiting()&&!replica.idle()&&!replica.stage(8));
    CHECK(!replica.confirm(6)&&replica.confirm(7)&&replica.idle()&&!replica.confirm(7));
    CHECK(replica.stage(8));replica.fence();CHECK(!replica.idle()&&!replica.confirm(8));
    tr::OneUse request;CHECK(request.begin(1,tr::Op::take)==tr::Status::unsupported_physics);CHECK(request.begin(1,tr::Op::transfer)==tr::Status::replayed);
    CHECK(request.begin(2,tr::Op::transfer)==tr::Status::prepared);request.fence();CHECK(request.begin(3,tr::Op::transfer)==tr::Status::fenced);
    cl.retire();CHECK(!tr::plan(sa0,sb0,am,bm,aps,bps,31));
    std::cout<<"NATIVE_RUCK_TRANSFER_OK exact same data, one-use swap and safe inverse, distinct mapped profiles, unsupported physical drop fenced\n";
}
