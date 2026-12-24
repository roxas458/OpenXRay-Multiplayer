#include "guest_story_scope.hpp"
#include <iostream>
#include <thread>
namespace gs=oxrmp::guest_story;using namespace oxrmp;
#define CHECK(x) do{if(!(x)){std::cerr<<"guest story scope "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{11,12},{13,14}};const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"role-guard"),wire_version};
    const auto member=personal::bind_guest(profile,{21,22},{23,24});CHECK(member);
    lifetime::Owner scene_life,actor_life,owner_life,lease_life;
    int scene=0,actor=0,object=0,info_owner=0,inventory=0,native_owner=0,story=0,npc=0;
    const gs::Scope host{gs::Role::host_participant,profile,world,*member,{25,26},7,2,1,71,42,
        scene_life.mark(),actor_life.mark(),owner_life.mark(),lease_life.mark(),&scene,&actor,&object,&info_owner,&inventory,&native_owner};
    gs::Book roles;CHECK(!roles.active()&&!roles.blocked_object(&story)&&!roles.blocked_owner(&info_owner));
    auto yes=[](const gs::Scope&){return true;};auto no=[](const gs::Scope&){return false;};
    auto wrong=host;wrong.native_actor=0;CHECK(!roles.install(wrong,yes)&&!roles.active());
    wrong=host;wrong.native_owner=nullptr;CHECK(!roles.install(wrong,yes));
    wrong=host;wrong.story_player=member->player();CHECK(!roles.install(wrong,yes));
    wrong=host;wrong.lease_life=wrong.actor_life;CHECK(!roles.install(wrong,yes));
    wrong=host;wrong.world.spawn[0]++;CHECK(!roles.install(wrong,yes));
    CHECK(!roles.install(host,no)&&!roles.active());
    auto ticket=roles.install(host,yes);CHECK(ticket&&roles.active()&&roles.blocked_object(&object)&&roles.blocked_owner(&info_owner));
    CHECK(!roles.blocked_object(&story)&&!roles.blocked_object(&npc)&&!roles.blocked_owner(&npc));
    CHECK(!roles.install(host,yes)); // one native owner only until real enrollment supports more
    CHECK(!roles.enter(*ticket,no));
    CHECK(roles.verified(*ticket,yes)&&!roles.verified(*ticket,no));
    CHECK(!roles.verified(*ticket,{}));
    CHECK(roles.enter(*ticket,yes)&&roles.blocked_object(&story)&&roles.blocked_owner(&npc));
    CHECK(!roles.enter(*ticket,yes)&&!roles.release(*ticket,yes)); // no nested or teardown during participant context
    roles.leave(*ticket);CHECK(!roles.blocked_object(&story)&&roles.blocked_object(&object));
    // Foreign stock callback is denied while role is active, no unsafe owner read.
    bool hit=false;std::thread other([&]{hit=roles.blocked_object(&story)&&roles.blocked_owner(&npc);});other.join();CHECK(hit);
    // Expired admission lease cannot fall through to stock actor-0 or reopen
    // the participant context. A live guest object remains blocked until its
    // actual native detach is explicitly witnessed.
    CHECK(!roles.verified(*ticket,[&](const gs::Scope&){lease_life.retire();return true;}));
    CHECK(roles.blocked_object(&object)&&roles.blocked_owner(&info_owner)&&!roles.enter(*ticket,yes)&&!roles.verified(*ticket,yes));
    CHECK(!roles.release(*ticket,no)&&roles.active());
    CHECK(!roles.release(*ticket,yes)); // actor's separate lifetime still alive
    actor_life.retire();CHECK(roles.release(*ticket,yes)&&!roles.active()&&!roles.blocked_object(&object));
    lifetime::Owner new_actor,new_lease;
    auto frontend=host;frontend.role=gs::Role::local_frontend;frontend.actor_life=new_actor.mark();frontend.lease_life=new_lease.mark();
    auto next=roles.install(frontend,yes);CHECK(next&&roles.active()&&roles.blocked_object(&story)&&roles.blocked_owner(&npc));
    CHECK(!roles.release(*ticket,yes)&&!roles.enter(*ticket,yes)&&!roles.verified(*ticket,yes));
    new_actor.retire();CHECK(roles.release(*next,yes)&&!roles.blocked_object(&story));
    std::cout<<"GUEST_STORY_ROLE_CONTRACT_OK explicit actor/owner and context, stale lease quarantined, stock default unchanged\n";
}
