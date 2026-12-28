#include "managed_rejoin.hpp"
#include <iostream>
#include <chrono>
using namespace oxrmp;
using namespace oxrmp::managed_rejoin;
#define CHECK(b) do{if(!(b)){std::cerr<<"managed rejoin "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{11,12},{15,16}};
    const personal::Guid campaign{17,18},player{3,4};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-00000000000000010000000000000002"),wire_version};
    const auto member=personal::bind_guest(profile,campaign,player);CHECK(member);
    const auto old=*dropin_local::describe(profile,world,campaign,{71,campaign_level_id(profile.adapter),9,90,4});
    auto offer=[&](const dropin_local::Manifest& m,std::uint64_t session,std::uint64_t serial){
        return bootstrap::Offer{{session,m.base.epoch,8,serial},m.target,m.base,0,0,15,m.campaign,bootstrap::Basis::live_after_save};
    };
    const auto initial=offer(old,123,1);
    native_guest_role::Scope scope{initial.token,99,1,1,1,{8,9,10,player}};
    const native_guest_role::Frame role{native_guest_role::Op::grant,scope,1,{17,30}};
    const auto home=std::filesystem::temp_directory_path()/("oxrmp-rejoin-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(home));
    struct Cleanup{std::filesystem::path p;~Cleanup(){std::error_code e;std::filesystem::remove_all(p,e);}} cleanup{home};
    const auto dir=home/"transfer";
    CHECK(dropin_local::io::make_private_leaf(dir));
    CHECK(dropin_local::io::write(dir,"campaign.id",dropin_local::format::id(campaign))&&dropin_local::claim(dir,campaign));
    const std::string identity="0000000000000001000000000000000200000000000000030000000000000004";
    CHECK(dropin_local::io::write(home,"guest.member",dropin_local::Bytes(identity.begin(),identity.end())));
    CHECK(!origin(initial,world,*member,dir,29860,{native_guest_role::Op::request,scope,0,{}}));
    auto wrong_role=role;wrong_role.scope.identity.member={7,8};
    CHECK(!origin(initial,world,*member,dir,29860,wrong_role));
    auto source=origin(initial,world,*member,dir,29860,role);CHECK(source);
    auto next=*dropin_local::describe(profile,world,campaign,{71,old.base.level,10,100,5});
    CHECK(!successor(*source,old,*member,dir,29860));
    CHECK(candidate(*source,old,*member,dir,29860)); // only a proposed same-live-baseline probe
    CHECK(!matches(*source,old,initial)); // stale old token
    auto same_live=offer(old,123,2);same_live.token.peer=9;
    CHECK(matches(*source,old,same_live));
    auto stale_peer=same_live;stale_peer.token.peer=initial.token.peer;CHECK(!matches(*source,old,stale_peer));
    auto stale_serial=same_live;stale_serial.token.serial=initial.token.serial;CHECK(!matches(*source,old,stale_serial));
    auto foreign_host=same_live;foreign_host.token.session++;CHECK(!matches(*source,old,foreign_host));
    auto changed_snapshot=same_live;changed_snapshot.checksum++;CHECK(!matches(*source,old,changed_snapshot));
    auto wrong_basis=same_live;wrong_basis.basis=bootstrap::Basis::checkpoint_bound;CHECK(!matches(*source,old,wrong_basis));
    CHECK(successor(*source,next,*member,dir,29860));
    CHECK(!successor(*source,next,*member,dir,29861));
    CHECK(!successor(*source,next,*member,dir.parent_path(),29860));
    auto foreign_member=personal::bind_guest(profile,campaign,{7,8});
    CHECK(!successor(*source,next,*foreign_member,dir,29860));
    auto foreign_world=next;foreign_world.world.graph={99,100};CHECK(!successor(*source,foreign_world,*member,dir,29860));
    CHECK(!matches(*source,next,offer(next,124,2))); // different transport host at same epoch
    CHECK(matches(*source,next,offer(next,123,2)));
    auto target=profile;target.adapter="openxray16:jupiter";
    const auto travel=*dropin_local::describe(target,world,campaign,{72,campaign_level_id(target.adapter),11,101,1});
    CHECK(successor(*source,travel,*member,dir,29860)&&matches(*source,travel,offer(travel,124,1)));
    auto under=target;under.adapter="openxray16:jupiter_underground";
    const auto transit=*dropin_local::describe(under,world,campaign,{72,campaign_level_id(under.adapter),15,101,1});
    CHECK(successor(*source,transit,*member,dir,29860)&&matches(*source,transit,offer(transit,124,1)));
    CHECK(!matches(*source,transit,offer(travel,124,1))); // surface save cannot stand in for the underpass
    CHECK(!matches(*source,travel,offer(travel,123,2))); // stale session after level change
    auto mixed=offer(travel,124,1);mixed.target.adapter=profile.adapter;
    CHECK(!matches(*source,travel,mixed)); // never queue a guest on old map
    auto lab=target;lab.adapter="openxray16:labx8";
    const auto x8=*dropin_local::describe(lab,world,campaign,{72,campaign_level_id(lab.adapter),19,120,1});
    CHECK(successor(*source,x8,*member,dir,29860)&&matches(*source,x8,offer(x8,124,1)));
    CHECK(!matches(*source,x8,offer(transit,124,1)));
    // A genuinely restarted host has a new live session identity but its
    // process-local epoch and writer sequence may be lower than before.
    const auto restarted=*dropin_local::describe(profile,world,campaign,{1,old.base.level,31,91,1});
    auto restarted_offer=offer(restarted,124,1);
    CHECK(!candidate(*source,restarted,*member,dir,29860)&&!matches(*source,restarted,restarted_offer));
    CHECK(explicit_matches(*source,restarted,*member,dir,29860,restarted_offer));
    CHECK(!explicit_matches(*source,old,*member,dir,29860,initial));
    CHECK(!explicit_matches(*source,old,*member,dir,29860,stale_peer));
    CHECK(!explicit_matches(*source,old,*member,dir,29860,stale_serial));
    CHECK(explicit_matches(*source,old,*member,dir,29860,same_live));
    CHECK(!explicit_matches(*source,old,*member,dir,29860,changed_snapshot));
    // Exact bytes can be reserialized identically after process restart;
    // a genuinely NEW live host session is distinct from the old token.
    CHECK(explicit_matches(*source,old,*member,dir,29860,foreign_host));
    CHECK(!matches(*source,old,foreign_host)); // automatic remains fenced
    CHECK(!explicit_matches(*source,restarted,*foreign_member,dir,29860,restarted_offer));
    CHECK(!explicit_matches(*source,restarted,*member,dir,29861,restarted_offer));
    CHECK(!explicit_matches(*source,restarted,*member,dir.parent_path(),29860,restarted_offer));
    auto prior_session=restarted_offer;prior_session.token.session=initial.token.session;
    CHECK(!explicit_matches(*source,restarted,*member,dir,29860,prior_session));
    auto no_checksum=restarted_offer;no_checksum.checksum=0;CHECK(!explicit_matches(*source,restarted,*member,dir,29860,no_checksum));
    auto no_live=restarted_offer;no_live.basis=bootstrap::Basis::checkpoint_bound;CHECK(!explicit_matches(*source,restarted,*member,dir,29860,no_live));
    auto stale_disk=restarted_offer;stale_disk.base=old.base;CHECK(!explicit_matches(*source,restarted,*member,dir,29860,stale_disk));
    ExplicitHistory history;CHECK(!history.prior()&&!history.unavailable());history.remember(*source);
    CHECK(history.prior()&&history.prior()->socket==source->socket&&!history.unavailable());
    personal::CheckpointMember bag{*member,5,personal::managed_starter()};
    bag.state.money=321;bag.state.health=449;bag.state.items.push_back({6,personal::Kind::pm,1,567,6});bag.state.hand=6;bag.state.items.push_back({7,personal::Kind::ammo9x18,23,1000,0});
    bag.state.wounds=managed_wound::Snapshot{};
    bag.state.metabolism=managed_metabolism::capture(.5f,.01f,.75f,.9f);CHECK(bag.state.metabolism);
    CHECK(returning_group({personal::Status::restored,{bag}},*member));
    auto other_bag=bag;other_bag.key=*foreign_member;
    CHECK(!returning_group({personal::Status::restored,{bag,other_bag}},*member));
    CHECK(!returning_group({personal::Status::missing,{}},*member));
    const personal::Store store(home);
    const auto enrolled=store.join(*member,personal::Arrival::first,personal::StarterKit::managed_supplies);
    CHECK(enrolled.status==personal::Status::created&&enrolled.record);
    bag.expected_revision=enrolled.record->revision;
    CHECK(!durable_returning(*source,next));
    CHECK(!durable_returning(*source,old));
    CHECK(store.seal_checkpoint(profile,campaign,{old.base.level,old.base.receipt,old.base.byte_count},{bag}).status==personal::Status::created);
    CHECK(durable_returning(*source,old));
    CHECK(store.seal_checkpoint(profile,campaign,{next.base.level,next.base.receipt,next.base.byte_count},{bag}).status==personal::Status::created);
    CHECK(durable_returning(*source,next)&&!durable_returning(*source,travel));
    CHECK(!explicit_returning(*source,restarted,*member,dir,29860,restarted_offer)); // no fresh starter for returning member
    CHECK(store.seal_checkpoint(profile,campaign,{restarted.base.level,restarted.base.receipt,restarted.base.byte_count},{bag}).status==personal::Status::created);
    CHECK(explicit_returning(*source,restarted,*member,dir,29860,restarted_offer));
    CHECK(explicit_returning(*source,old,*member,dir,29860,foreign_host));
    CHECK(!explicit_returning(*source,old,*member,dir,29860,initial));
    CHECK(!explicit_returning(*source,restarted,*foreign_member,dir,29860,restarted_offer));
    const auto observed=store.load_checkpoint(profile,campaign,{next.base.level,next.base.receipt,next.base.byte_count});
    CHECK(observed.members.size()==1&&observed.members.front().state==bag.state);
    const auto independent=store.join(*member,personal::Arrival::returning);
    CHECK(independent.record&&independent.record->revision==enrolled.record->revision&&independent.record->state==enrolled.record->state);
    bag.state.health=0;CHECK(!returning_group({personal::Status::restored,{bag}},*member));
    Retry retry;CHECK(retry.arm(*source,100)&&retry.live(101));
    CHECK(!retry.arm(*source,101)&&!retry.live(100+timeout_ms));retry.clear();CHECK(!retry.live(102));
    CHECK(retry.arm(*source,200)&&retry.attempt(next,200)&&!retry.attempt(next,201)&&retry.attempt(next,200+retry_ms));
    CHECK(retry.reserve_queue(next,offer(next,123,2),201+retry_ms)&&retry.queue_result(true)&&!retry.reserve_queue(travel,offer(travel,124,1),202+retry_ms));
    CHECK(!retry.live(202+retry_ms));
    CHECK(retry.arm(*source,5000)&&retry.attempt(old,5000)&&!retry.reserve_queue(old,initial,5001));
    CHECK(retry.reserve_queue(old,same_live,5001)&&retry.queue_result(true)&&!retry.reserve_queue(old,same_live,5002));
    // A verified offer can disappear between Ticket::authorize and the
    // real queue's final stock/manifest checks. The rejected attempt burns
    // that exact Probe, not the entire automatic recovery opportunity.
    Retry queue_retry;CHECK(queue_retry.arm(*source,10000)&&queue_retry.attempt(old,10000));
    CHECK(queue_retry.reserve_queue(old,same_live,10001));
    CHECK(!queue_retry.reserve_queue(old,same_live,10002)&&!queue_retry.attempt(old,10000+retry_ms));
    CHECK(queue_retry.queue_result(false)&&queue_retry.live(10003)&&!queue_retry.queue_result(true));
    CHECK(!queue_retry.reserve_queue(old,same_live,10004)); // same spent attempt
    CHECK(queue_retry.attempt(old,10000+retry_ms));
    CHECK(!queue_retry.reserve_queue(old,same_live,10001+retry_ms)); // old exact token cannot return
    auto fresh_probe=same_live;++fresh_probe.token.peer;++fresh_probe.token.serial;
    CHECK(queue_retry.reserve_queue(old,fresh_probe,10002+retry_ms)&&queue_retry.queue_result(false));
    CHECK(queue_retry.attempt(travel,10000+2*retry_ms));
    CHECK(queue_retry.reserve_queue(travel,offer(travel,124,1),10001+2*retry_ms)&&queue_retry.queue_result(true));
    CHECK(!queue_retry.live(10001+2*retry_ms)&&!queue_retry.queue_result(true));
    // Exhausting an old baseline while the native host is loading cannot
    // prevent the later committed map from getting a fresh bounded Probe.
    Retry long_retry;CHECK(long_retry.arm(*source,10000));
    for(unsigned n=0;n<max_attempts;++n)CHECK(long_retry.attempt(old,10000+n*retry_ms));
    CHECK(long_retry.candidate_exhausted()&&!long_retry.global_exhausted());
    const auto later=10000+120000;
    CHECK(!long_retry.attempt(old,later)&&long_retry.attempt(travel,later));
    CHECK(!long_retry.attempt(old,later+retry_ms)&&!long_retry.reserve_queue(old,same_live,later));
    CHECK(long_retry.reserve_queue(travel,offer(travel,124,1),later+1)&&long_retry.queue_result(true));
    Retry invalid;CHECK(invalid.arm(*source,10000)&&invalid.nominate(next));
    invalid.reject_candidate(next);CHECK(!invalid.attempt(next,later)&&invalid.nominate(travel));
    CHECK(!invalid.attempt(next,later)&&invalid.attempt(travel,later));
    std::cout<<"MANAGED_REJOIN_OK stale token/foreign member/epoch/world/map denied; current same-live or newer durable snapshot accepted once\n";
}
