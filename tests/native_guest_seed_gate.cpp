#include "native_guest_seed_gate.hpp"
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace gs=native_guest_seed;
#define CHECK(x) do{if(!(x)){std::cerr<<"native seed line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
struct Body{};
int main(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"native-seed"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=71;
    int server{},scene{},story{},foreign{};const observer_control::Scope scope{&server,&scene,&story,epoch,3,level};
    lifetime::Owner socket,other_socket;
    CHECK(!lifetime::Mark{}.same_retirement_origin(lifetime::Mark{}));
    bootstrap::Offer offer{{99,epoch,2,1},profile,{epoch,level,821,45000,1},0,0,123,{700,414},bootstrap::Basis::live_after_save};
    observer_control::Links links{};links.world=3;links.size=1;links.members[0]={offer,socket.mark(),3};
    observer_control::Book<Body> book,other;auto make=[](const auto&){return std::make_unique<Body>();};
    CHECK(book.sync(scope,links,make)==1&&other.sync(scope,links,make)==1);
    auto lease=book.lease(offer.token),wrong=other.lease(offer.token);CHECK(lease&&wrong&&!lease->same_lifetime(*wrong));
    gs::Seeds samples;const gs::Seed at{{{120,0,450},9000,1000},-500};
    CHECK(!samples.current(scope,*lease,100)); // no host collision/feedback sample yet
    CHECK(samples.record(scope,*lease,at,100));
    auto fresh=samples.current(scope,*lease,249);CHECK(fresh&&fresh->body.position==at.body.position&&fresh->pitch==-500);
    const auto sampled=samples.current_sample(scope,*lease,249);CHECK(sampled&&sampled->sampled_ms==100&&sampled->seed.body==at.body);
    CHECK(!samples.current_sample(scope,*lease,250)&&!samples.current(scope,*lease,250)&&!samples.current(scope,*lease,99));
    CHECK(!samples.current(scope,*wrong,101)&&!samples.record(scope,*wrong,at,101)); // exact private Body lease, not equal token
    auto bad=at;bad.pitch=9000;CHECK(!samples.record(scope,*lease,bad,102));
    CHECK(!samples.current(scope,*lease,102)); // refused/invalid native feedback retires old sample
    CHECK(samples.record(scope,*lease,at,103));
    CHECK(!samples.record(scope,*lease,at,102)&&!samples.current(scope,*lease,103)); // monotonic owner clock only
    CHECK(samples.record(scope,*lease,at,104));samples.forget(*lease);CHECK(!samples.current(scope,*lease,104)&&!samples.current_sample(scope,*lease,104));
    CHECK(samples.record(scope,*lease,at,105));
    auto changed=scope;changed.story=&foreign;CHECK(!samples.current(changed,*lease,105));
    bool threaded=true;std::thread t([&]{threaded=samples.current(scope,*lease,105).has_value()||samples.record(scope,*lease,at,106);});t.join();
    CHECK(!threaded&&samples.current(scope,*lease,106));
    book.clear();CHECK(!lease->alive()&&!samples.current(scope,*lease,106));
    // Same physical peer and Offer token but a new exact native body cannot
    // inherit the previous sample, even with a still-live socket mark.
    CHECK(book.sync(scope,links,make)==1);auto replaced=book.lease(offer.token);CHECK(replaced&&!samples.current(scope,*replaced,107));
    CHECK(samples.record(scope,*replaced,at,107)&&samples.current(scope,*replaced,107));
    samples.clear();CHECK(!samples.current(scope,*replaced,108));
    CHECK(samples.record(scope,*replaced,at,109));
    auto other_offer=offer;other_offer.token.peer=3;other_offer.token.serial=2;links.size=2;links.members[1]={other_offer,other_socket.mark(),3};
    CHECK(book.sync(scope,links,make)==2);auto second=book.lease(other_offer.token);CHECK(second);
    auto second_at=at;second_at.body.position[0]=999;CHECK(samples.record(scope,*second,second_at,110));
    CHECK(samples.current(scope,*replaced,110)->body.position[0]==120&&samples.current(scope,*second,110)->body.position[0]==999);
    gs::Handoff handoff;lifetime::Owner role,other_role;
    CHECK(!handoff.held(*replaced)&&!handoff.solved(scope,*replaced,110));
    const auto initial=*samples.current_sample(scope,*replaced,110);
    CHECK(handoff.begin(scope,*replaced,role.mark(),initial,110)&&handoff.held(*replaced)&&!handoff.solved(scope,*replaced,110));
    CHECK(!handoff.begin(scope,*replaced,other_role.mark(),initial,110)&&!handoff.begin(scope,*second,role.mark(),initial,110));
    CHECK(!handoff.record(scope,*replaced,other_role.mark(),{at,1,true,Direction::forward},111));
    CHECK(handoff.record(scope,*replaced,role.mark(),{at,1,true,Direction::forward},111));
    auto solved=handoff.solved(scope,*replaced,112);CHECK(solved&&solved->solved.step==1&&solved->solved.seed.body==at.body);
    CHECK(!handoff.record(scope,*replaced,role.mark(),{second_at,1,true,Direction::right},112)); // cannot replace an actual solved step
    CHECK(handoff.solved(scope,*replaced,260)&&!handoff.solved(scope,*replaced,261));
    // Rejection withdraws actual rendering/control before Book destruction
    // but does not forge the still-live Registry role's retirement.
    bool withdrawn=false;
    handoff.withdraw([&](const auto& exact){withdrawn=exact.same_lifetime(*replaced);});
    CHECK(withdrawn&&!handoff.solved(scope,*replaced,112)&&!handoff.clear());
    CHECK(!handoff.live(scope,*replaced)&&!handoff.record(scope,*replaced,role.mark(),{at,2,false,Direction::forward},112));
    links.members[0]=links.members[1];links.size=1;
    CHECK(book.sync(scope,links,make)==1&&!replaced->alive()&&second->alive());
    CHECK(replaced->control_lifetime().alive()&&!replaced->body_lifetime().alive());
    CHECK(!handoff.clear()&&!handoff.available(*second)); // Book alone is not the native inverse
    // An identically named expired lease from another Book cannot retire it.
    other.clear();
    CHECK(!wrong->alive()&&!replaced->same_retirement_lifetime(*wrong)&&!handoff.retire(*wrong,role.mark()));
    CHECK(handoff.retire(*replaced,role.mark())&&handoff.held(*replaced)&&!handoff.solved(scope,*replaced,112));
    role.retire();
    CHECK(!handoff.clear()&&!handoff.available(*second)); // old immutable control offer still lives
    socket.retire();
    CHECK(replaced->same_retirement_lifetime(*replaced)&&!replaced->same_lifetime(*replaced));
    CHECK(handoff.available(*second)&&!handoff.available(*replaced)&&handoff.clear());
    const auto second_seed=samples.current_sample(scope,*second,113);
    CHECK(second_seed&&handoff.begin(scope,*second,other_role.mark(),*second_seed,113));
    CHECK(handoff.held(*second)&&!handoff.live(scope,*replaced));
    std::cout<<"NATIVE_GUEST_SEED_OK exact private native body scope/lease, fresh validated feedback, no stale/foreign pose\n";
}
