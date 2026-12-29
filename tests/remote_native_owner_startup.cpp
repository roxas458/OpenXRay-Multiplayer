#include "remote_native_owner_group.hpp"
#include "remote_prepared_ruck.hpp"
#include <iostream>
using namespace oxrmp;
namespace rs=remote_native_owner_startup;
#define CHECK(x) do{if(!(x)){std::cerr<<"remote owner group "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"custody"),wire_version};
    const personal::Guid campaign{1,9},first{2,1},second{2,2},third{2,3},unapproved{2,4};
    const auto a=personal::bind_guest(profile,campaign,first),b=personal::bind_guest(profile,campaign,second);
    const auto c=personal::bind_guest(profile,campaign,third),other=personal::bind_guest(profile,campaign,unapproved);
    CHECK(a&&b&&c&&other);
    const std::vector<personal::Guid> approved{first,second,third};
    const personal::CheckpointResult missing{personal::Status::missing,{}};
    const auto new_pristine=rs::group_custody(profile,campaign,*a,approved,missing,true);
    CHECK(new_pristine&&new_pristine->origin==rs::Origin::pristine_first&&!new_pristine->restored);
    const auto transient=remote_prepared_ruck::plan(*a,*new_pristine);
    CHECK(transient&&!transient->returning()&&!transient->expected_revision&&transient->state==personal::managed_armed_starter());
    // Plain pristine condition remains in the source; real first durability
    // is never inferred from this excluded stock trial's state.
    const auto missing_existing=rs::group_custody(profile,campaign,*a,approved,missing,false);
    CHECK(!missing_existing);
    auto sa=personal::managed_armed_starter(),sb=personal::managed_starter();
    sa.money=111;sb.money=222;
    personal::CheckpointResult group{personal::Status::restored,{{*a,4,sa},{*b,7,sb}}};
    // Each live returning member owns its distinct protected-read backoff.
    // One slow local vault/group lock must never consume another's retry,
    // reopen a hard-refused request, or restart the native link deadline.
    using namespace std::chrono;
    const auto t=steady_clock::time_point{};
    rs::CustodyReadRetry busy,second_read,third_read;
    CHECK(busy.due(t)&&second_read.due(t)&&third_read.due(t));
    busy.finish(t,true);second_read.finish(t,false);third_read.finish(t,true);
    CHECK(!busy.due(t+milliseconds(999))&&busy.due(t+seconds(1)));
    CHECK(!second_read.due(t+hours(1))&&third_read.due(t+seconds(1)));
    third_read.finish(t+seconds(1),false);busy.finish(t+seconds(1),true);
    CHECK(!third_read.due(t+hours(1))&&!busy.due(t+milliseconds(2999))&&busy.due(t+seconds(3)));
    busy.finish(t+seconds(3),true);CHECK(busy.due(t+seconds(7)));
    busy.finish(t+seconds(7),true);CHECK(busy.due(t+seconds(15)));
    busy.finish(t+seconds(15),true);CHECK(!busy.due(t+hours(1)));
    rs::CustodyReadRetry replaced;replaced.finish(t,true);replaced.stop();CHECK(!replaced.due(t+hours(1)));
    // A verified immutable disk read can finish after the original short
    // signed stationary pose expires. A later fresh ACK may recheck the
    // same read, with only its real original timestamp. No renewal from
    // cheap protected reads, other peers, clock rollback or a stale frame.
    const auto full_read=t+milliseconds(900);
    CHECK(rs::excluded_image_read_fresh(full_read,t+seconds(1))&&
          rs::excluded_image_read_fresh(full_read,full_read+milliseconds(4999))&&
          !rs::excluded_image_read_fresh(full_read,full_read+seconds(5))&&
          !rs::excluded_image_read_fresh(full_read,t));
    // Actual authenticated transfer readers, not unused invitation slots,
    // keep the pristine first writer open briefly for simultaneous joins.
    CHECK(rs::first_cohort_wait(1,1,0)&&rs::first_cohort_wait(1,1,749)&&!rs::first_cohort_wait(1,1,750));
    CHECK(rs::first_cohort_wait(1,3,200)&&rs::first_cohort_wait(2,3,9999)&&!rs::first_cohort_wait(3,3,9999));
    CHECK(!rs::first_cohort_wait(2,3,10000)); // no indefinite delay by a slow/preflight reader
    CHECK(rs::first_cohort_wait(2,1,10000)&&rs::first_cohort_wait(3,4,10000)); // stale census
    // Two new guests finish stock prep on the same host writer in either
    // order. Admit neither by a fabricated approval, deterministically
    // choose one real trial, and preserve the original participant.
    const pending_inventory::Members original{{*a,4,sa}};
    const auto queued=rs::supplemental_order(original,{*c,*b});
    const auto reverse=rs::supplemental_order(original,{*b,*c});
    CHECK(queued&&reverse&&queued->size()==2&&reverse->size()==2&&
        pending_inventory::same((*queued)[0],*b)&&pending_inventory::same((*reverse)[0],*b)&&
        pending_inventory::same((*queued)[1],*c)&&pending_inventory::same((*reverse)[1],*c));
    CHECK(!rs::supplemental_order(original,{*b,*b})&&!rs::supplemental_order(original,{*a,*c}));
    CHECK(!rs::supplemental_order(original,{*b,*c,*other}));
    auto foreign=personal::bind_guest(profile,personal::Guid{8,9},third);CHECK(foreign);
    CHECK(!rs::supplemental_order(original,{*b,*foreign}));
    auto enrolled_next=original;enrolled_next.push_back({*b,1,personal::managed_armed_starter()});
    const auto next=rs::supplemental_order(enrolled_next,{*c});
    CHECK(next&&next->size()==1&&pending_inventory::same(next->front(),*c));
    CHECK(enrolled_next.front().state==sa&&enrolled_next.front().expected_revision==4);
    enrolled_next.push_back({*c,1,personal::managed_armed_starter()});
    CHECK(!rs::supplemental_order(enrolled_next,{*other}));
    const auto returning_member=rs::group_custody(profile,campaign,*b,approved,group,false);
    CHECK(returning_member&&returning_member->origin==rs::Origin::returning_checkpoint&&returning_member->restored&&
        returning_member->restored->expected_revision==7&&returning_member->restored->state==sb);
    const auto actual_plan=remote_prepared_ruck::plan(*b,*returning_member);
    CHECK(actual_plan&&actual_plan->returning()&&actual_plan->expected_revision==7&&actual_plan->state==sb);
    CHECK(!remote_prepared_ruck::plan(*a,*returning_member));
    const auto returning_a=rs::group_custody(profile,campaign,*a,approved,group,false);
    CHECK(returning_a&&returning_a->restored&&returning_a->restored->state==sa);
    // Actual private active jacket checkpoint keeps its immutable witness;
    // only its pre-body projection is passive, then active native restore
    // must recreate the original rig and PM hand on that rig.
    auto worn=sa;worn.items.push_back({6,personal::Kind::jacket,1,1000,0});
    CHECK(personal::exact_jacket_condition(worn.items.back(),.9999f));
    worn.hand=1;worn.outfit=6;worn.wounds=managed_wound::Snapshot{};
    worn.metabolism=managed_metabolism::Snapshot{managed_metabolism::one,0,managed_metabolism::one,managed_metabolism::one};
    worn.psy_health_bits=managed_metabolism::one;
    worn.native_worn=personal::NativeWornOutfit{6,*worn.items.back().condition_bits,11,22,33,44,55};
    auto equipped_group=group;equipped_group.members[0].state=worn;
    const auto equipped=rs::group_custody(profile,campaign,*a,approved,equipped_group,false);CHECK(equipped);
    const auto equipped_plan=remote_prepared_ruck::plan(*a,*equipped);CHECK(equipped_plan&&equipped_plan->state==worn);
    const auto passive=remote_prepared_ruck::inventory_only(*equipped_plan);
    CHECK(pending_inventory::managed_state(passive)&&!passive.outfit&&!passive.hand&&!passive.native_worn&&!passive.wounds&&passive.items==worn.items);
    CHECK(equipped_plan->state==worn); // pre-body does not mutate durable identity
    // New invitation with old immutable group never silently initializes
    // a third player while existing custody exists.
    CHECK(!rs::group_custody(profile,campaign,*c,approved,group,false));
    CHECK(!rs::group_custody(profile,campaign,*other,approved,group,false));
    auto duplicate=group;duplicate.members[1]=duplicate.members[0];
    CHECK(!rs::group_custody(profile,campaign,*a,approved,duplicate,false));
    auto wrong_member=group;wrong_member.members[1].key=*other;
    CHECK(!rs::group_custody(profile,campaign,*a,approved,wrong_member,false));
    auto unknown_custody=group;unknown_custody.members[0].state.money.reset();
    CHECK(!rs::group_custody(profile,campaign,*a,approved,unknown_custody,false));
    CHECK(!rs::group_custody(profile,campaign,*a,approved,group,true));
    CHECK(!rs::group_custody(profile,campaign,*a,{first,first,second},group,false));
    CHECK(!rs::group_custody(profile,campaign,*a,{second,first},group,false));
    std::cout<<"remote native owner group custody OK\n";
    return 0;
}
