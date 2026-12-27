// Pure local owner-claim fixture. No CActor, solver or gameplay role.
#include "native_host_participant_bank.hpp"
#include <cstdio>
#include <thread>
namespace n=oxrmp::native_guest::participant_ownership;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native host participant owner line %d: %s\n",__LINE__,#x);return 1;}}while(false)
int main(){
    n::Owners<int> owners;
    int server{},scene{},another_scene{},story{},host_client{},another_host{},object[4]{},native_client[4]{},actor[4]{};
    oxrmp::lifetime::Owner registry,another_registry,row[4],client[4];
    const oxrmp::observer_control::Scope scope{&server,&scene,&story,51,7,9};
    auto source=[&](unsigned i){
        oxrmp::native_guest_actor::Observation observation{};
        observation.id=std::uint16_t(24+i);observation.native_client=91+i;observation.body.health=1000;
        observation.birth=101+i;observation.offer={123,51,2+i,1};observation.member={10+i,20+i};observation.world=7;
        return n::Source{scope,observation,&object[i],&native_client[i],&host_client,registry.mark(),row[i].mark(),client[i].mark()};
    };
    auto a=source(0),b=source(1),c=source(2),d=source(3);
    CHECK(owners.claim(&actor[0],a)&&owners.owns_exact(&actor[0],a));
    CHECK(!owners.claim(&actor[0],b));
    auto conflict=b;conflict.identity.id=a.identity.id;CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.identity.native_client=a.identity.native_client;CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.identity.offer.peer=a.identity.offer.peer;CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.identity.member=a.identity.member;CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.identity.birth=a.identity.birth;CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.entity=a.entity;CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.native_client=a.native_client;CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.scope.scene=&another_scene;CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.story_client=&another_host;CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.registry=another_registry.mark();CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.row=a.client;CHECK(!owners.claim(&actor[1],conflict));
    conflict=b;conflict.client=a.row;CHECK(!owners.claim(&actor[1],conflict));
    CHECK(owners.claim(&actor[1],b)&&owners.claim(&actor[2],c)&&!owners.claim(&actor[3],d));
    auto exact=owners.snapshot();CHECK(exact&&(*exact)[0]==&actor[0]&&(*exact)[1]==&actor[1]&&(*exact)[2]==&actor[2]);
    bool foreign=false;std::thread other([&]{foreign=owners.snapshot().has_value()||owners.owns_exact(&actor[0],a)||owners.release(&actor[0]);});other.join();
    CHECK(!foreign&&owners.owns_exact(&actor[0],a)&&!owners.owns_exact(&actor[0],b));
    row[1].retire();CHECK(!owners.owns_exact(&actor[1],b)&&owners.owns_exact(&actor[0],a)&&owners.owns_exact(&actor[2],c));
    CHECK(!owners.claim(&actor[3],d)); // expired logical lifetime cannot free retained native reservation
    CHECK(owners.release(&actor[1])&&!owners.release(&actor[1]));
    CHECK(owners.claim(&actor[3],d)&&owners.owns_exact(&actor[0],a)&&owners.owns_exact(&actor[2],c)&&owners.owns_exact(&actor[3],d));
    CHECK(owners.release(&actor[0])&&owners.release(&actor[2])&&owners.release(&actor[3]));
    d.scope.scene=&another_scene;d.registry=another_registry.mark();
    CHECK(owners.claim(&actor[3],d)&&owners.release(&actor[3]));
    std::puts("native host participant exact claim/retirement bank; no actual actor admission");return 0;
}
