#include "oxrmp/party_profile.hpp"
#include <cassert>
#include <iostream>
using namespace oxrmp;
#define CHECK(x) do{if(!(x)){std::cerr<<"profile failed line "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
 party_profile::World a{{0x1234,8},{7,0x9999}};
 const auto label=std::string(54,'a');Profile host{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(a,label),wire_version};
 CHECK(host.manifest.size()==128&&party_profile::is_campaign(host));
 Session party(host,2); CHECK(party.join(1,host)==Admission::accepted);
 auto other=host;other.manifest="cop-local-test";CHECK(!party_profile::is_campaign(other)&&party.join(2,other)==Admission::incompatible);
 other=host;other.adapter="openxray16:jupiter";CHECK(party.join(2,other)==Admission::incompatible);
 auto b=a;b.spawn[1]++;other=host;other.manifest=party_profile::manifest(b,label);CHECK(party.join(2,other)==Admission::incompatible);
 b=a;b.graph[0]++;other.manifest=party_profile::manifest(b,label);CHECK(party.join(2,other)==Admission::incompatible);
 b=a;b.graph={};CHECK(party_profile::manifest(b,"p").empty());b=a;b.spawn={};CHECK(party_profile::manifest(b,"p").empty());
 CHECK(party_profile::manifest(a,label+'a').empty()&&party_profile::manifest(a,"").empty()&&party_profile::manifest(a,"p:z").empty());
 other=host;other.protocol=15;CHECK(!party_profile::is_campaign(other));other=host;other.game=Game::clear_sky;CHECK(!party_profile::is_campaign(other));
 other=host;other.manifest.replace(8,32,32,'0');CHECK(!party_profile::is_campaign(other));other=host;other.manifest[8]='G';CHECK(!party_profile::is_campaign(other));
 other=host;other.adapter="openxray16:";CHECK(!party_profile::is_campaign(other));
 std::cout<<"party profile: two exact GUIDs, namespace, role and level separated\n";
}
