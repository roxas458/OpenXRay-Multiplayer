#include "saved_guest_profiles.hpp"
#include "remote_guest_resume.hpp"
#include <iostream>
using namespace oxrmp;
using remote_join_menu::SavedGuestProfiles;
#define CHECK(b) do{if(!(b)){std::cerr<<"saved guest profiles line "<<__LINE__<<"\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{1,2},{3,4}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"picker-fixture"),wire_version};
    const personal::Guid campaign{5,6},first{10,11},second{20,21},third{30,31};
    bootstrap::Offer offer{{1,2,3,4},profile,{2,campaign_level_id(profile.adapter),9876,4096,1},0,0,9876,campaign,bootstrap::Basis::checkpoint_bound};
    checkpoint_transfer::Selection selection{offer};selection.digest[0]=42;selection.content[0]=43;
    CHECK(checkpoint_transfer::valid(selection));
    const std::vector<personal::Guid> all{first,second,third},other{first,third},invalid{first,first};
    SavedGuestProfiles picker;
    CHECK(!picker.begin(1,selection,invalid));
    CHECK(!picker.begin(1,selection,{first})); // no ambiguous picker for one explicitly saved member
    CHECK(picker.begin(1,selection,all));
    CHECK(!picker.has_choice()&&picker.choices(1,selection)==all&&!picker.selected(1,selection,all));
    auto changed=selection;changed.content[0]^=1;
    CHECK(picker.choices(1,changed).empty()&&!picker.choose(1,changed,second,all,true));
    CHECK(!picker.choose(2,selection,second,all,true));
    CHECK(!picker.choose(1,selection,second,all,false));
    CHECK(!picker.choose(1,selection,second,other,true));
    CHECK(!picker.choose(1,selection,campaign,all,true));
    CHECK(picker.choose(1,selection,second,all,true)&&picker.has_choice());
    CHECK(picker.choices(1,selection).empty()&&picker.selected(1,selection,all)==second);
    CHECK(!picker.choose(1,selection,first,all,true)&&!picker.selected(1,selection,other)&&!picker.selected(1,changed,all));
    picker.clear();CHECK(!picker.staged()&&picker.choices(1,selection).empty());
    CHECK(picker.begin(2,selection,all)&&picker.choose(2,selection,third,all,true)&&picker.selected(2,selection,all)==third);
    CHECK(remote_join_menu::profile_display_code({0x123456789abcdef0ull,22})=="123456789ABC");
    const auto member=personal::bind_guest(profile,campaign,first);CHECK(member);
    remote_join_menu::ResumeOrigin origin{"192.168.1.5",29860,offer,world,*member};
    auto next=offer;next.token.serial=5;
    CHECK(origin.candidate(next,world)&&!origin.candidate(offer,world));
    origin.minimum_generation=2;
    CHECK(!origin.candidate(next,world));next.base.generation=2;
    CHECK(origin.candidate(next,world));
    auto travelled=next;travelled.target.adapter="openxray16:jupiter";
    travelled.base.level=campaign_level_id(travelled.target.adapter);
    CHECK(!origin.candidate(travelled,world)); // impossible same native epoch cross-map
    ++travelled.token.epoch;++travelled.base.epoch;
    CHECK(origin.candidate(travelled,world)); // actual newer epoch and promised floor
    --travelled.base.generation;CHECK(!origin.candidate(travelled,world)); // no skipped enrollment generation
    travelled.base.generation=3;travelled.campaign={55,66};
    CHECK(!origin.candidate(travelled,world));
    std::cout<<"SAVED_GUEST_PROFILES_OK\n";
}
