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
    CHECK(!samples.record(changed,*lease,at,106)&&samples.current(scope,*lease,106)); // independent live seeds survive wrong scene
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
    CHECK(handoff.observed_seed(scope,*replaced,110)->seed.body==initial.seed.body); // only original pre-solver seed
    CHECK(!handoff.begin(scope,*replaced,other_role.mark(),initial,110)&&!handoff.begin(scope,*second,role.mark(),initial,110));
    CHECK(!handoff.record(scope,*replaced,other_role.mark(),{at,1,true,Direction::forward},111));
    CHECK(handoff.record(scope,*replaced,role.mark(),{at,1,true,Direction::forward},111));
    auto solved=handoff.solved(scope,*replaced,112);CHECK(solved&&solved->solved.step==1&&solved->solved.seed.body==at.body);
    CHECK(!handoff.record(scope,*replaced,role.mark(),{second_at,1,true,Direction::right},112)); // cannot replace an actual solved step
    CHECK(handoff.solved(scope,*replaced,260)&&!handoff.solved(scope,*replaced,261));
    CHECK(!samples.current_sample(scope,*replaced,260)&&handoff.observed_seed(scope,*replaced,260)->sampled_ms==111); // actual solved body survives expired wire feedback
    CHECK(!handoff.observed_seed(scope,*replaced,261)); // never fall back to initial older body
    CHECK(handoff.record(scope,*replaced,role.mark(),{second_at,2,false,Direction::right},300));
    const auto local=handoff.observed_seed(scope,*replaced,301);
    CHECK(local&&local->seed.body==second_at.body&&local->sampled_ms==300&&!samples.current_sample(scope,*replaced,301));
    // Rejection withdraws actual rendering/control before Book destruction
    // but does not forge the still-live Registry role's retirement.
    bool withdrawn=false;
    handoff.withdraw([&](const auto& exact){withdrawn=exact.same_lifetime(*replaced);});
    CHECK(withdrawn&&!handoff.solved(scope,*replaced,301)&&!handoff.clear());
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
    // Explicit three-owner test policy. The production default above still
    // refuses a second live managed row while an inverse is in progress.
    lifetime::Owner third_socket,fourth_socket,fifth_socket,party_r1,party_r2,party_r3,party_r4;
    auto third_offer=other_offer;third_offer.token.peer=4;third_offer.token.serial=3;
    auto fourth_offer=other_offer;fourth_offer.token.peer=5;fourth_offer.token.serial=4;
    auto fifth_offer=other_offer;fifth_offer.token.peer=6;fifth_offer.token.serial=5;
    links.members[1]={third_offer,third_socket.mark(),3};
    links.members[2]={fourth_offer,fourth_socket.mark(),3};
    links.members[3]={fifth_offer,fifth_socket.mark(),3};links.size=4;
    CHECK(book.sync(scope,links,make)==4);auto third=book.lease(third_offer.token),fourth=book.lease(fourth_offer.token),fifth=book.lease(fifth_offer.token);
    CHECK(third&&fourth&&fifth&&second->alive());
    const auto member1=personal::bind_guest(profile,other_offer.campaign,{5,2}),member2=personal::bind_guest(profile,other_offer.campaign,{5,3}),
        member3=personal::bind_guest(profile,other_offer.campaign,{5,4}),foreign_member=personal::bind_guest(profile,other_offer.campaign,{5,5});
    CHECK(member1&&member2&&member3&&foreign_member);
    const managed_guest_party::Roster roster{*member1,{*member1,*member2,*member3}};
    const managed_guest_party::Roster reordered{*member1,{*member3,*member1,*member2}};
    const managed_guest_party::Roster wrong_primary{*member2,roster.members},changed_member{*member1,{*member1,*member2,*foreign_member}},
        duplicate{*member1,{*member1,*member1,*member2}};
    // A resumed host with one existing participant can append two exact
    // later approved guests. A lower-sorting GUID must not change the live
    // primary, either prior slot or the original input roster. A denied
    // Endpoint append can discard the candidate without altering the old.
    const managed_guest_party::Roster resumed{*member2,{*member2}};
    const auto candidate=managed_guest_party::append_preserving(resumed,*member1);
    CHECK(candidate&&resumed.members.size()==1&&candidate->members.size()==2&&
          observer_action::same(candidate->primary,*member2)&&observer_action::same(candidate->members[0],*member2)&&
          observer_action::same(candidate->members[1],*member1));
    auto live_roster=resumed;CHECK(!managed_guest_party::contains(live_roster,*member1)); // refusal keeps exact old source
    live_roster.members=candidate->members;
    const auto third_approved=managed_guest_party::append_preserving(live_roster,*member3);
    CHECK(third_approved&&observer_action::same(third_approved->primary,*member2)&&
          observer_action::same(third_approved->members[0],*member2)&&observer_action::same(third_approved->members[1],*member1)&&
          observer_action::same(third_approved->members[2],*member3));
    const auto other_campaign_member=personal::bind_guest(profile,{9,7},{5,6});CHECK(other_campaign_member);
    CHECK(!managed_guest_party::append_preserving(live_roster,*member1)&&
          !managed_guest_party::append_preserving(live_roster,*other_campaign_member)&&
          !managed_guest_party::append_preserving(*third_approved,*foreign_member)&&
          !managed_guest_party::append_preserving(duplicate,*member3));
    gs::Handoff party;const gs::Sample initial_party{at,400};
    CHECK(!party.available(*second,&*member1)&&!party.configure_party(scope,duplicate));
    CHECK(party.configure_party(scope,roster)&&!party.available(*second)&&!party.available(*second,&*foreign_member));
    CHECK(party.begin(scope,*second,party_r1.mark(),initial_party,401,&*member1)&&party.begin(scope,*third,party_r2.mark(),initial_party,401,&*member2));
    CHECK(party.configure_party(scope,reordered)&&!party.configure_party(scope,wrong_primary)&&!party.configure_party(scope,changed_member));
    CHECK(!party.available(*fifth,&*member2)); // second socket cannot impersonate an occupied stable member
    CHECK(!party.begin(scope,*fourth,party_r2.mark(),initial_party,401,&*member3)&&!party.begin(scope,*fourth,third->control_lifetime(),initial_party,401,&*member3));
    CHECK(party.begin(scope,*fourth,party_r3.mark(),initial_party,401,&*member3)&&!party.available(*fifth,&*foreign_member)); // three independent local handoff slots
    CHECK(party.record(scope,*second,party_r1.mark(),{at,1,true,Direction::forward},402));
    CHECK(party.record(scope,*third,party_r2.mark(),{second_at,1,false,Direction::right},402));
    CHECK(party.record(scope,*fourth,party_r3.mark(),{at,10,false,Direction::left},402));
    CHECK(!party.record(scope,*third,party_r1.mark(),{at,2,false,Direction::forward},403));
    CHECK(party.solved(scope,*second,403)->solved.seed.body==at.body&&party.solved(scope,*third,403)->solved.seed.body==second_at.body&&party.solved(scope,*fourth,403)->solved.step==10);
    CHECK(!party.retire(*third,party_r1.mark())&&party.retire(*third,party_r2.mark())&&!party.solved(scope,*third,403));
    CHECK(party.solved(scope,*second,403)&&party.solved(scope,*fourth,403)&&!party.available(*fifth,&*member2)&&!party.clear());
    links.members[1]=links.members[3];links.size=3;CHECK(book.sync(scope,links,make)==3&&!third->alive());
    CHECK(!party.available(*fifth,&*member2));party_r2.retire();CHECK(!party.available(*fifth,&*member2)); // exact control still lives
    third_socket.retire();CHECK(party.available(*fifth,&*member2)&&!party.available(*fifth,&*member1));
    CHECK(party.begin(scope,*fifth,party_r4.mark(),initial_party,405,&*member2)&&party.record(scope,*fifth,party_r4.mark(),{at,1,false,Direction::right},405));
    CHECK(!party.live(scope,*third)&&party.solved(scope,*second,406)&&party.solved(scope,*fourth,406)&&party.solved(scope,*fifth,406));
    unsigned sealed=0;bool live_controls=true;party.withdraw([&](const auto& owner){live_controls=live_controls&&owner.alive();++sealed;});CHECK(sealed==3&&live_controls&&!party.clear()); // preserves all deferred inverses
    CHECK(party.retire(*second,party_r1.mark())&&party.retire(*fourth,party_r3.mark())&&party.retire(*fifth,party_r4.mark()));
    party_r1.retire();party_r3.retire();party_r4.retire();book.clear();CHECK(!party.clear());
    other_socket.retire();fourth_socket.retire();fifth_socket.retire();CHECK(party.clear());
    std::cout<<"NATIVE_GUEST_SEED_OK exact private native body scope/lease, fresh validated feedback, no stale/foreign pose\n";
}
