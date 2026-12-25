#include "guest_story_native.hpp"
#include <iostream>
#include <type_traits>
using namespace oxrmp;
namespace gs=guest_story;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed scope line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
namespace oxrmp::native_guest {
// Portable witness double; actual native Registry is the only production
// constructor and must prove genuine native actor/body and current role ACK.
class Registry{
public:
    static gs::native::ManagedEvidence evidence(gs::Scope s,lifetime::Mark role,lifetime::Mark controller,gs::Book::Witness owner,gs::Book::Witness body,gs::Book::Witness action,gs::Book::Witness motion={}){
        return gs::native::ManagedEvidence(std::move(s),role,controller,std::move(owner),std::move(body),std::move(action),std::move(motion));
    }
};
}
int main(){
    const party_profile::World world{{11,12},{13,14}};const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"role-guard"),wire_version};
    const personal::Guid campaign{21,22};const auto member=personal::bind_guest(profile,campaign,{23,24});CHECK(member);
    lifetime::Owner scene_life,actor_life,owner_life,lease_life,role_life,controller_life;
    int scene=0,actor=0,object=0,info_owner=0,inventory=0,native_owner=0,row=0;
    const gs::Scope host{gs::Role::managed_host_participant,profile,world,*member,{},7,2,1,71,42,
        scene_life.mark(),actor_life.mark(),owner_life.mark(),lease_life.mark(),&scene,&actor,&object,&info_owner,&inventory,&native_owner,
        gs::ManagedIdentity{gs::StoryOwnerKey{campaign},13,5,7,&row}};
    CHECK(gs::valid(host)&&gs::host_role(host)&&gs::same_owner_scope(host,host));
    auto wrong=host;wrong.story_player=campaign;CHECK(!gs::valid(wrong));
    wrong=host;wrong.managed->story.campaign={31,32};CHECK(!gs::valid(wrong));
    wrong=host;wrong.managed->row=nullptr;CHECK(!gs::valid(wrong));
    wrong=host;wrong.managed->grant=0;CHECK(!gs::valid(wrong));
    wrong=host;wrong.managed->birth++;CHECK(!gs::same_owner_scope(host,wrong));
    wrong=host;wrong.managed->role++;CHECK(!gs::same_owner_scope(host,wrong));
    wrong=host;wrong.role=gs::Role::host_participant;wrong.story_player={25,26};CHECK(!gs::valid(wrong));
    static_assert(!std::is_constructible_v<gs::native::ManagedEvidence,gs::Scope,lifetime::Mark,lifetime::Mark,gs::Book::Witness,gs::Book::Witness,gs::Book::Witness>);
    bool owner=true,body=false,ack=false;
    auto proof=native_guest::Registry::evidence(host,role_life.mark(),controller_life.mark(),[&](const auto&){return owner;},[&](const auto&){return body;},[&](const auto&){return ack;});
    CHECK(proof.provisioned(host)&&!proof.controller(host)&&!proof.admitted(host));
    gs::Book roles;const auto t=roles.install(host,[&](const auto& s){return proof.provisioned(s);});CHECK(t&&roles.blocked_object(&object)&&roles.blocked_owner(&info_owner));
    body=true;CHECK(proof.controller(host)&&!proof.admitted(host));
    // Full actions and physical movement use independently installed proofs.
    bool paired=true;auto movement=native_guest::Registry::evidence(host,role_life.mark(),controller_life.mark(),[&](const auto&){return owner;},[&](const auto&){return body;},{},[&](const auto&){return paired;});
    CHECK(movement.motion(host)&&!movement.admitted(host)&&!movement.motion(wrong));
    paired=false;CHECK(!movement.motion(host)&&movement.controller(host));paired=true;
    body=false;CHECK(!movement.motion(host));body=true;
    ack=true;CHECK(proof.admitted(host)&&!proof.motion(host)&&!proof.admitted(wrong));
    owner=false;CHECK(!proof.provisioned(host)&&!proof.controller(host)&&!proof.admitted(host));owner=true;
    role_life.retire();CHECK(!movement.motion(host));CHECK(!proof.provisioned(host)&&!proof.admitted(host)&&roles.blocked_object(&object));
    CHECK(!roles.release(*t,[](const auto&){return true;}));actor_life.retire();CHECK(roles.release(*t,[](const auto&){return true;}));
    std::cout<<"managed native story owner domain, distinct candidate/controller/ACK checks, irreversible weak role loss and actual detach gate\n";
}
