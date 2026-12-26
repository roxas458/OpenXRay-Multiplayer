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
    {
        // Three managed actors protect their own native story boundaries.
        // The ONLY shared identities are the original campaign/scene.
        int story=0;
        gs::Book party_roles;
        std::array<gs::Scope,3> scopes{{host,host,host}};
        std::array<lifetime::Owner,3> actor_marks,owner_marks,lease_marks,role_marks,controller_marks;
        std::array<int,3> bodies{},objects{},owners{},bags{},clients{},rows{};
        std::array<bool,3> motion{{true,true,true}},actions{{true,false,false}};
        std::array<std::optional<gs::native::ManagedEvidence>,3> proofs;
        std::array<std::optional<gs::Book::Ticket>,3> party_tickets;
        const auto yes=[](const gs::Scope&){return true;};
        const auto no=[](const gs::Scope&){return false;};
        for(std::size_t i=0;i<scopes.size();++i){
            auto& sc=scopes[i];const auto b=personal::bind_guest(profile,campaign,{100+i,200+i});CHECK(b);
            sc.member=*b;sc.peer=2+i;sc.native_actor=std::uint16_t(100+i);sc.native_client=std::uint32_t(40+i);
            sc.actor_life=actor_marks[i].mark();sc.owner_life=owner_marks[i].mark();sc.lease_life=lease_marks[i].mark();
            sc.actor=&bodies[i];sc.object=&objects[i];sc.info_owner=&owners[i];sc.inventory=&bags[i];sc.native_owner=&clients[i];
            sc.managed=gs::ManagedIdentity{gs::StoryOwnerKey{campaign},300+i,1,400+i,&rows[i]};
            CHECK(gs::valid(sc));
            proofs[i].emplace(native_guest::Registry::evidence(sc,role_marks[i].mark(),controller_marks[i].mark(),yes,yes,
                [&,i](const auto&){return actions[i];},[&,i](const auto&){return motion[i];}));
        }
        bool reentered=false;
        party_tickets[0]=party_roles.install(scopes[0],[&](const gs::Scope& s){
            reentered=!party_roles.install(scopes[1],yes);return proofs[0]->provisioned(s);
        });
        CHECK(party_tickets[0]&&reentered);
        auto bad=scopes[1];bad.native_actor=scopes[0].native_actor;
        CHECK(gs::valid(bad)&&!party_roles.install(bad,yes));
        bad=scopes[1];bad.peer=scopes[0].peer;CHECK(gs::valid(bad)&&!party_roles.install(bad,yes));
        bad=scopes[1];bad.object=scopes[0].actor;CHECK(gs::valid(bad)&&!party_roles.install(bad,yes));
        bad=scopes[1];bad.actor_life=scopes[0].actor_life;CHECK(gs::valid(bad)&&!party_roles.install(bad,yes));
        bad=scopes[1];bad.scene=&row;CHECK(gs::valid(bad)&&!party_roles.install(bad,yes));
        bad=scopes[1];bad.managed->role=scopes[0].managed->role;CHECK(!party_roles.install(bad,yes));
        for(std::size_t i=1;i<scopes.size();++i){
            party_tickets[i]=party_roles.install(scopes[i],[&,i](const auto& s){return proofs[i]->provisioned(s);});
            CHECK(party_tickets[i]&&party_roles.blocked_object(scopes[i].object)&&party_roles.blocked_owner(scopes[i].info_owner));
        }
        CHECK(party_roles.active()&&!party_roles.blocked_object(&story)&&!party_roles.blocked_owner(&story));
        bad=scopes[1];bad.role=gs::Role::host_participant;bad.managed.reset();bad.story_player={75,76};
        CHECK(gs::valid(bad)&&!party_roles.install(bad,yes));
        // A fourth distinct candidate cannot reserve any native story slot.
        lifetime::Owner extra_actor,extra_owner,extra_lease;
        int extra_body{},extra_object{},extra_info{},extra_bag{},extra_client{},extra_row{};
        bad=scopes[0];const auto fourth=personal::bind_guest(profile,campaign,{700,701});CHECK(fourth);
        bad.member=*fourth;bad.peer=5;bad.native_actor=123;bad.native_client=87;
        bad.actor_life=extra_actor.mark();bad.owner_life=extra_owner.mark();bad.lease_life=extra_lease.mark();
        bad.actor=&extra_body;bad.object=&extra_object;bad.info_owner=&extra_info;bad.inventory=&extra_bag;bad.native_owner=&extra_client;
        bad.managed=gs::ManagedIdentity{gs::StoryOwnerKey{campaign},900,1,901,&extra_row};
        CHECK(gs::valid(bad)&&gs::coexist_managed(scopes[0],bad)&&!party_roles.install(bad,yes));
        for(std::size_t i=0;i<scopes.size();++i){
            CHECK(party_roles.verified(*party_tickets[i],[&,i](const auto& s){return proofs[i]->motion(s);}));
            CHECK(!party_roles.verified(*party_tickets[i],[&,i](const auto& s){return proofs[(i+1)%3]->motion(s);}));
        }
        motion[1]=false;
        CHECK(!party_roles.verified(*party_tickets[1],[&](const auto& s){return proofs[1]->motion(s);}));
        CHECK(party_roles.verified(*party_tickets[2],[&](const auto& s){return proofs[2]->motion(s);}));
        CHECK(!party_roles.enter(*party_tickets[1],[&](const auto& s){return proofs[1]->admitted(s);}));
        CHECK(party_roles.enter(*party_tickets[0],[&](const auto& s){return proofs[0]->admitted(s);}));
        CHECK(party_roles.blocked_object(&story)&&party_roles.blocked_owner(&story));
        CHECK(!party_roles.enter(*party_tickets[2],yes));party_roles.leave(*party_tickets[2]);
        CHECK(party_roles.blocked_object(&story));party_roles.leave(*party_tickets[0]);
        CHECK(!party_roles.blocked_object(&story));
        bool foreign=false;std::thread other([&]{foreign=party_roles.blocked_object(&story)&&!party_roles.verified(*party_tickets[2],yes);});
        other.join();CHECK(foreign);
        // Lease loss retains native exclusion until the real actor lifetime
        // ends and its original registry detach is independently confirmed.
        const auto retired=*party_tickets[1];lease_marks[1].retire();
        CHECK(!party_roles.verified(retired,yes)&&party_roles.blocked_object(scopes[1].object));
        CHECK(!party_roles.release(retired,yes));actor_marks[1].retire();
        CHECK(!party_roles.release(retired,no)&&party_roles.release(retired,yes));
        CHECK(!party_roles.blocked_object(scopes[1].object)&&party_roles.blocked_object(scopes[0].object)&&party_roles.blocked_object(scopes[2].object));
        actor_marks[1]=lifetime::Owner{};lease_marks[1]=lifetime::Owner{};
        scopes[1].actor_life=actor_marks[1].mark();scopes[1].lease_life=lease_marks[1].mark();
        scopes[1].managed->birth=950;scopes[1].managed->role=951;
        party_tickets[1]=party_roles.install(scopes[1],yes);
        CHECK(party_tickets[1]&&!party_tickets[1]->same_claim_id(retired)&&!party_roles.verified(retired,yes));
        CHECK(!party_roles.verified(*party_tickets[1],[&](const auto& s){return proofs[1]->motion(s);}));
        CHECK(party_roles.blocked_object(scopes[1].object)&&party_roles.verified(*party_tickets[2],yes));
        for(std::size_t i=0;i<scopes.size();++i){actor_marks[i].retire();CHECK(party_roles.release(*party_tickets[i],yes));}
        CHECK(!party_roles.active()&&!party_roles.blocked_object(&story));
    }
    std::cout<<"managed native story owner domain, distinct candidate/controller/ACK checks, irreversible weak role loss and actual detach gate\n";
}
