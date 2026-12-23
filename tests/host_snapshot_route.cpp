#include "host_snapshot_route.hpp"
#include <iostream>
using namespace oxrmp;
namespace route=host_snapshot_route;
#define REQUIRE(c) do{if(!(c)){std::cerr<<"route "<<__LINE__<<": " #c "\n";return 1;}}while(false)
// Implementation injection for this executable only. Real adapters call this
// same getter: it returns a pointer-free CSE captured under the origin mutex.
static std::optional<stock_probe::Sample> sample;
std::optional<stock_probe::Sample> oxrmp::stock_probe::current() noexcept{return sample;}
int main(){
    party_profile::World world{{11,12},{13,14}};
    Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"t"),wire_version};
    entity_probe::Source src{world,{81,82},{25,campaign_level_id(profile.adapter),73,1024,5}};
    entity_probe::Stalker dog{};dog.ordinal=3;dog.entity=43;dog.spawn=27;dog.graph=9;dog.node=77;dog.class_id=111;dog.level=2;dog.section="test_stalker";dog.values[7]=85.f;
    bootstrap::Offer fox{{52,25,2,100},profile,src.base,0,0,6,src.campaign,bootstrap::Basis::live_after_save};
    auto owl=fox;owl.token.peer=3;owl.token.serial=101;
    auto fox_socket=std::make_shared<route::Link>();auto owl_socket=std::make_shared<route::Link>();
    route::Host host;REQUIRE(host.install(52,profile,src));REQUIRE(host.bind(fox_socket,fox)&&host.bind(owl_socket,owl));
    auto wrong_offer=owl;wrong_offer.token.peer=4;wrong_offer.token.serial=102;
    auto third=std::make_shared<route::Link>();auto candidate=wrong_offer;candidate.base.receipt++;REQUIRE(!host.bind(third,candidate));
    candidate=wrong_offer;candidate.token.epoch++;REQUIRE(!host.bind(third,candidate));
    candidate=wrong_offer;candidate.token.session++;REQUIRE(!host.bind(third,candidate));
    candidate=wrong_offer;candidate.target.adapter="openxray16:jupiter";REQUIRE(!host.bind(third,candidate));
    candidate=wrong_offer;candidate.campaign[0]++;REQUIRE(!host.bind(third,candidate));
    candidate=wrong_offer;candidate.basis=bootstrap::Basis::checkpoint_bound;REQUIRE(!host.bind(third,candidate));
    sample=stock_probe::Sample{src,dog};auto capture=host.capture();REQUIRE(capture);
    auto fx=host.for_peer(fox_socket,*capture);auto ow=host.for_peer(owl_socket,*capture);REQUIRE(fx&&ow);
    REQUIRE(fx->offer().token==fox.token&&ow->offer().token==owl.token);
    REQUIRE(host.still_current(fox_socket,*fx)&&!host.still_current(owl_socket,*fx));
    unsigned reads=0;
    REQUIRE(host.visit(fox_socket,*fx,[&](const auto& t,const auto& r){if(t==fox.token&&r.ordinal==dog.ordinal)++reads;}));
    REQUIRE(!host.visit(owl_socket,*fx,[&](const auto&,const auto&){++reads;}));REQUIRE(reads==1);
    auto other_socket=std::make_shared<route::Link>();REQUIRE(!host.bind(other_socket,fox)); // cannot claim another connection's slot
    REQUIRE(!host.for_peer(other_socket,*capture));REQUIRE(!host.bind(fox_socket,owl));
    sample->row.values[0]=23;REQUIRE(!host.still_current(fox_socket,*fx)); // queued stale pose dropped
    capture=host.capture();fx=host.for_peer(fox_socket,*capture);REQUIRE(fx);
    auto stale=*capture;
    auto wrong=[&](auto change){
        sample=stock_probe::Sample{src,dog};sample->row.values[0]=23;change(*sample);
        return !host.for_peer(fox_socket,stale)&&!host.still_current(fox_socket,*fx);
    };
    REQUIRE(wrong([](auto& n){++n.source.base.receipt;}));REQUIRE(wrong([](auto& n){++n.source.base.generation;}));
    REQUIRE(wrong([](auto& n){++n.source.campaign[0];}));REQUIRE(wrong([](auto& n){++n.source.world.spawn[0];}));
    REQUIRE(wrong([](auto& n){++n.source.world.graph[0];}));REQUIRE(wrong([](auto& n){++n.row.ordinal;}));
    REQUIRE(wrong([](auto& n){++n.row.spawn;}));REQUIRE(wrong([](auto& n){++n.row.class_id;}));
    REQUIRE(wrong([](auto& n){n.row.section="other";}));
    sample->source=src;
    sample->row=dog;sample->row.values[0]=23;REQUIRE(host.for_peer(fox_socket,stale));
    REQUIRE(host.leave(fox_socket));REQUIRE(!host.still_current(fox_socket,*fx));
    auto late=fox;late.token.serial=102;REQUIRE(!host.bind(other_socket,fox));REQUIRE(host.bind(other_socket,late));
    REQUIRE(!host.still_current(other_socket,*fx)); // recycled peer id, prior ticket/socket
    sample.reset();REQUIRE(!host.capture()&&!host.for_peer(owl_socket,stale)); // origin revoked
    sample=stock_probe::Sample{src,dog};host.fence();REQUIRE(!host.for_peer(owl_socket,stale));
    REQUIRE(!host.install(52,profile,src)&&!host.install(54,profile,src));
    auto newer=src;++newer.base.generation;++newer.base.receipt;
    auto foreign=newer;++foreign.campaign[0];REQUIRE(!host.install(52,profile,foreign));
    REQUIRE(host.install(52,profile,newer));REQUIRE(!host.bind(owl_socket,owl)); // old image and ticket
    auto reused=owl;reused.base=newer.base;REQUIRE(!host.bind(owl_socket,reused)); // same old ticket serial
    reused.token.serial=103;REQUIRE(host.bind(owl_socket,reused));
    sample=stock_probe::Sample{newer,dog};REQUIRE(!host.for_peer(owl_socket,stale));
    auto valid=host.capture();REQUIRE(valid&&host.for_peer(owl_socket,*valid));
    route::Host other;REQUIRE(other.install(52,profile,newer)&&other.bind(other_socket,reused));
    REQUIRE(!other.for_peer(other_socket,*valid)); // distinct endpoint lifetime, identical metadata
    std::cout<<"one fixture sample -> two distinct current link/ticket views; stale sample origin, socket, delayed pose and session fail closed\n";
}
