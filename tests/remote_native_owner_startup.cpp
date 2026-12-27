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
    const auto returning_member=rs::group_custody(profile,campaign,*b,approved,group,false);
    CHECK(returning_member&&returning_member->origin==rs::Origin::returning_checkpoint&&returning_member->restored&&
        returning_member->restored->expected_revision==7&&returning_member->restored->state==sb);
    const auto actual_plan=remote_prepared_ruck::plan(*b,*returning_member);
    CHECK(actual_plan&&actual_plan->returning()&&actual_plan->expected_revision==7&&actual_plan->state==sb);
    CHECK(!remote_prepared_ruck::plan(*a,*returning_member));
    const auto returning_a=rs::group_custody(profile,campaign,*a,approved,group,false);
    CHECK(returning_a&&returning_a->restored&&returning_a->restored->state==sa);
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
