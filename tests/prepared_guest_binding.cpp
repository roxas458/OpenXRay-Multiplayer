#include "prepared_guest_binding.hpp"
#include <iostream>
#include <stdexcept>
using namespace oxrmp;
namespace pg=guest_actor::binding;
namespace ng=native_guest_actor;
#define CHECK(b) do{if(!(b))throw std::runtime_error(std::string("prepared binding line ")+std::to_string(__LINE__)+": " #b);}while(false)

int main()try{
    lifetime::Owner link,scene,actor,other_link,other_scene,other_actor;
    int level{},other_level{};
    const party_profile::World world{{11,12},{15,16}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"binding"),wire_version};
    const personal::Guid campaign{700,414},member{5,17};
    const auto local=personal::bind_guest(profile,campaign,member);
    CHECK(local);
    const bootstrap::Offer offer{{44,71,2,7},profile,{71,campaign_level_id(profile.adapter),821,45000,1},0,0,85,campaign,bootstrap::Basis::live_after_save};
    const ng::View host{{17,91,{{-300,200,101},9000,1000},-500,3,offer.token,member,5},16,1};
    const pg::Scope good{offer,world,"zaton",*local,link.mark(),scene.mark(),&level,16,host};
    CHECK(pg::valid(good));
    auto transit=good;transit.level="jupiter_underground";
    transit.offer.target.adapter="openxray16:"+transit.level;
    transit.offer.base.level=campaign_level_id(transit.offer.target.adapter);
    CHECK(pg::valid(transit));
    auto mismatch=transit;mismatch.level="jupiter";CHECK(!pg::valid(mismatch));
    for(const char* alias:{"JUPITER_UNDERGROUND","jupiter_underground/", "agroprom_underground","../jupiter_underground"}){
        auto unknown=transit;unknown.level=alias;unknown.offer.target.adapter="openxray16:"+unknown.level;
        unknown.offer.base.level=campaign_level_id(unknown.offer.target.adapter);
        CHECK(!pg::valid(unknown));
    }
    // Initial acceptance cannot be manufactured from missing map/socket,
    // a personal state from another campaign, or a stale actor birth.
    auto invalid=[&](pg::Scope s){
        pg::Fence f;CHECK(!f.begin(s,actor.mark())&&f.retired()&&!f.begin(good,actor.mark()));
    };
    auto bad=good;bad.level_instance=nullptr;invalid(bad);
    bad=good;bad.socket={};invalid(bad);
    bad=good;bad.scene={};invalid(bad);
    bad=good;bad.world.spawn[0]++;invalid(bad);
    bad=good;bad.level="jupiter";invalid(bad);
    bad=good;bad.host.grant=0;invalid(bad);
    bad=good;bad.host.grant++;invalid(bad);
    bad=good;bad.scene=bad.socket;invalid(bad);
    bad=good;bad.host.sequence=0;invalid(bad);
    bad=good;bad.host.offer.serial++;invalid(bad);
    bad=good;bad.host.member={88,4};invalid(bad);
    bad=good;bad.host.id=UINT16_MAX;invalid(bad);
    bad=good;bad.host.body.health=0;invalid(bad);
    bad=good;bad.offer.basis=bootstrap::Basis::checkpoint_bound;invalid(bad);
    bad=good;bad.member=*personal::bind_guest(profile,{9,6},member);invalid(bad);
    pg::Fence no_actor;CHECK(!no_actor.begin(good,{})&&no_actor.retired());
    pg::Fence alias;CHECK(!alias.begin(good,scene.mark())&&alias.retired());

    // A repeated getter is fine, an accepted new sample may move the host
    // body, but the same sequence cannot acquire a different pose/owner.
    pg::Fence live;CHECK(live.begin(good,actor.mark())&&live.refresh(good,actor.mark()));
    auto move=good;move.host.sequence=2;move.host.body.position[0]=100;move.host.pitch=400;
    CHECK(live.refresh(move,actor.mark())&&live.refresh(move,actor.mark()));
    CHECK(!live.refresh(good,actor.mark())&&live.retired()&&!live.begin(move,actor.mark()));

    auto withdraw=[&](pg::Scope replacement,const lifetime::Mark& actual){
        pg::Fence f;CHECK(f.begin(good,actor.mark()));
        CHECK(!f.refresh(replacement,actual)&&f.retired()&&!f.refresh(good,actor.mark()));
    };
    bad=good;bad.host.body.position[0]++;withdraw(bad,actor.mark());
    bad=good;bad.host.pitch++;withdraw(bad,actor.mark());
    bad=good;bad.host.sequence++;bad.host.id++;withdraw(bad,actor.mark());
    bad=good;bad.host.sequence++;bad.host.native_client++;withdraw(bad,actor.mark());
    bad=good;bad.host.sequence++;bad.host.birth++;withdraw(bad,actor.mark());
    bad=good;bad.host.sequence++;bad.host.world=7;withdraw(bad,actor.mark());
    bad=good;bad.host.sequence++;bad.host.grant++;withdraw(bad,actor.mark());
    bad=good;bad.offer.checksum++;withdraw(bad,actor.mark());
    bad=good;bad.offer.token.serial++;bad.host.offer=bad.offer.token;withdraw(bad,actor.mark());
    bad=good;bad.socket=other_link.mark();withdraw(bad,actor.mark());
    bad=good;bad.scene=other_scene.mark();withdraw(bad,actor.mark());
    bad=good;bad.level_instance=&other_level;withdraw(bad,actor.mark());
    withdraw(good,other_actor.mark());
    pg::Fence dead;CHECK(dead.begin(good,actor.mark()));link.retire();
    CHECK(!dead.refresh(good,actor.mark())&&dead.retired());
    // A resource is not a host identity; explicit revocation is irreversible.
    auto fresh=good;fresh.socket=other_link.mark();
    pg::Fence fence;CHECK(fence.begin(fresh,actor.mark()));
    fence.retire();CHECK(fence.retired()&&!fence.refresh(fresh,actor.mark()));
    pg::Fence gone;CHECK(gone.begin(fresh,actor.mark()));actor.retire();
    CHECK(!gone.refresh(fresh,actor.mark())&&gone.retired());
    std::cout<<"prepared guest scope/fence: exact offer, native owner birth, local map/socket/resource lifetimes; no admission\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
