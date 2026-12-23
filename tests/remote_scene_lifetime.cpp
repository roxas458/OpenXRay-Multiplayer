#include "remote_scene_book.hpp"
#include "oxrmp/endpoint.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(v) do{if(!(v)){std::cerr<<"scene ticket "<<__LINE__<<": " #v "\n";return 1;}}while(false)
int main(){
    namespace d=remote_scene::detail;
    const auto world=party_profile::World{{11,12},{31,32}};const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"t"),wire_version};
    registry_origin::Scope base{world,{81,82},{103,campaign_level_id(profile.adapter),73,1024,5}};
    registry_origin::Bound key{base,{7,24,17,AgentKind::stalker,111,"fixture_stalker"}};
    Endpoint server,peer,other;
    std::uint16_t port=42715;while(port<42815&&!server.listen_dropin(port,profile,900))++port;CHECK(port<42815);
    CHECK(!server.dropin_link_lifetime().alive()&&!peer.dropin_link_lifetime().alive());
    CHECK(peer.connect_dropin(port,profile)&&other.connect_dropin(port,profile));auto link=peer.dropin_link_lifetime();
    CHECK(link.alive()&&!link.same(other.dropin_link_lifetime())&&!peer.is_ready()&&!peer.id());
    int level{},list{},source{},target{},unrelated{};
    lifetime::Owner born;
    d::Scope s{{900,103,2,9},key,&peer,&level,&list,24,0,1,link};
    d::Book b;
    auto wrong=s;wrong.local=0;CHECK(!b.expect(wrong,&source,nullptr,born.mark()));wrong=s;wrong.guest=24;CHECK(!b.expect(wrong,&source,nullptr,born.mark()));
    wrong=s;wrong.ticket.epoch++;CHECK(!b.expect(wrong,&source,nullptr,born.mark()));
    CHECK(!b.expect(s,&source,&unrelated,born.mark())&&b.expect(s,&source,nullptr,born.mark()));
    b.created(&list,&source,&target,nullptr);b.before(&list,24,&source,&target,nullptr);CHECK(!b.evidence());
    b.after(&list,24,&target,&target);CHECK(!b.evidence());
    b.completed(&list,&source,&target,&target,true);auto proof=b.evidence();CHECK(proof);
    CHECK(!b.matches(*proof,s,&unrelated,&target,true)&&b.matches(*proof,s,&target,&target,true));
    wrong=s;wrong.ticket.serial++;CHECK(!b.matches(*proof,wrong,&target,&target,true));wrong=s;wrong.origin.origin.ordinal++;CHECK(!b.matches(*proof,wrong,&target,&target,true));
    wrong=s;wrong.origin.scope.base.receipt++;CHECK(!b.matches(*proof,wrong,&target,&target,true));
    wrong=s;wrong.origin.scope.campaign[1]++;CHECK(!b.matches(*proof,wrong,&target,&target,true));
    wrong=s;wrong.link=other.dropin_link_lifetime();CHECK(!b.matches(*proof,wrong,&target,&target,true));
    peer.close();CHECK(!link.alive()&&!b.evidence()&&!b.matches(*proof,s,&target,&target,true));CHECK(peer.connect_dropin(port,profile));
    wrong=s;wrong.link=peer.dropin_link_lifetime();CHECK(wrong.link.alive()&&!b.matches(*proof,wrong,&target,&target,true));
    b.level_gone(&level);s=wrong;CHECK(b.expect(s,&source,nullptr,born.mark()));
    // A matched numeric ID cannot authorize a different CSE or a different object.
    b.created(&list,&source,&target,nullptr);b.before(&list,24,&unrelated,&target,nullptr);
    b.after(&list,24,&target,&target);b.completed(&list,&source,&target,&target,true);
    CHECK(!b.evidence()&&!b.expect(s,&source,nullptr,born.mark()));b.level_gone(&level);
    CHECK(b.expect(s,&source,nullptr,born.mark()));b.created(&list,&source,&target,nullptr);
    b.before(&list,24,&source,&target,nullptr);b.after(&list,24,&target,&target);
    b.completed(&list,&source,&target,&target,false);CHECK(!b.evidence()); // ready-but-Local, not true Remote
    std::cout<<"pending socket lifetimes, exact target birth + final registration, and refusal after role/receipt/connection change\n";
}
