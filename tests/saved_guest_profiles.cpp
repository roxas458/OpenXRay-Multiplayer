#include "saved_guest_profiles.hpp"
#include "remote_guest_resume.hpp"
#include <iostream>
#include <array>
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
    // Fast refusals used to exhaust all 60 probes before the allowed stock
    // map load and writer could finish. No real clock, sleeps or networking.
    {
        namespace timing=managed_rejoin_timing;
        using Ms=std::chrono::milliseconds;
        const auto start=remote_join_menu::ResumeOrigin::Clock::time_point{}+Ms(1000);
        auto rapid=origin;
        CHECK(rapid.begin_retry(start));
        auto first_after_ready=timing::guest_wait_ms;
        for(unsigned used=0;used<timing::total_attempts;++used){
            const auto open=timing::remote_probe_offset_ms(used);
            if(used){
                CHECK(rapid.waiting_probe_slot(start+Ms(open-1))&&!rapid.next_attempt(start+Ms(open-1),true,true));
                CHECK(rapid.retry_attempts==used&&rapid.retry_deadline==start+Ms(timing::guest_wait_ms));
            }
            CHECK(!rapid.waiting_probe_slot(start+Ms(open))&&rapid.next_attempt(start+Ms(open),true,true));
            if(open>=timing::native_load_ms+timing::host_export_ms&&open<first_after_ready)first_after_ready=open;
        }
        CHECK(first_after_ready<timing::native_load_ms+timing::host_export_ms+10000);
        CHECK(!rapid.next_attempt(start+Ms(timing::guest_wait_ms-1),true,true)&&!rapid.retry_live(rapid.retry_deadline));
    }
    {
        namespace timing=managed_rejoin_timing;using Ms=std::chrono::milliseconds;
        const auto start=remote_join_menu::ResumeOrigin::Clock::time_point{}+Ms(1000);
        const auto b2=personal::bind_guest(profile,campaign,second),b3=personal::bind_guest(profile,campaign,third);
        CHECK(b2&&b3);
        std::array<remote_join_menu::ResumeOrigin,3> pending{{origin,
            {"192.168.1.5",29860,offer,world,*b2},{"192.168.1.5",29860,offer,world,*b3}}};
        // Actual native admission of three guests may overlap protected
        // credential store contention and network adapter recovery.
        const std::uint64_t vault_ready[]{11000,26000,90000};
        const std::uint64_t route_ready[]{120000,4000,160000};
        std::array<unsigned,3> dials{};
        std::array<std::uint64_t,3> first_dial{};
        for(auto& peer:pending)CHECK(peer.begin_retry(start));
        for(std::uint64_t elapsed=0;elapsed<timing::guest_wait_ms;elapsed+=timing::probe_retry_ms){
            const auto stamp=start+Ms(elapsed);
            for(unsigned k=0;k<pending.size();++k){
                auto& peer=pending[k];const auto before=peer.retry_attempts;
                const bool durable=elapsed>=vault_ready[k],route=elapsed>=route_ready[k];
                if(peer.next_attempt(stamp,durable,route)){
                    CHECK(durable&&route&&peer.retry_attempts==before+1);
                    if(!dials[k])first_dial[k]=elapsed;
                    ++dials[k];
                }else if(!durable||!route)CHECK(peer.retry_attempts==before);
                CHECK(peer.retry_deadline==start+Ms(timing::guest_wait_ms));
            }
        }
        for(unsigned k=0;k<pending.size();++k){
            CHECK(dials[k]>0&&dials[k]==pending[k].retry_attempts&&dials[k]<=timing::total_attempts);
            CHECK(!pending[k].next_attempt(pending[k].retry_deadline,true,true));
        }
        CHECK(first_dial[0]==120000&&first_dial[1]==26000&&first_dial[2]==160000);
        CHECK(timing::credential_retry_delay_ms(1)==1000&&timing::credential_retry_delay_ms(2)==1000&&
            timing::credential_retry_delay_ms(3)==10000&&timing::credential_retry_delay_ms(UINT32_MAX)==10000);
        // The signed pending supplemental notice only lasts ten seconds.
        // Concurrent protected-store contention may outlast the first three
        // attempts, but not every later paced attempt inside that deadline.
        CHECK(timing::pending_credential_retry_delay_ms()==1000);
        std::array<unsigned,3> acknowledged{};
        const std::array<unsigned,3> vault_ready{4000,7000,9000};
        for(unsigned t=0;t<10000;t+=timing::pending_credential_retry_delay_ms()){
            for(unsigned k=0;k<vault_ready.size();++k)if(!acknowledged[k]&&t>=vault_ready[k])acknowledged[k]=t;
        }
        CHECK(acknowledged==vault_ready);

    }
    // Simultaneous late guests receive independent notices for the same
    // next genuine writer. Only one becomes enrolled there; the other
    // follows the next verified generation without restarting its budget.
    {
        const auto b=personal::bind_guest(profile,campaign,second),c=personal::bind_guest(profile,campaign,third);
        CHECK(b&&c);auto base_b=offer,base_c=offer;base_b.token.peer=3;base_c.token.peer=4;
        remote_join_menu::ResumeOrigin rb{"192.168.1.5",29860,base_b,world,*b};
        remote_join_menu::ResumeOrigin rc{"192.168.1.5",29860,base_c,world,*c};
        rb.minimum_generation=rc.minimum_generation=2;
        using Ms=std::chrono::milliseconds;
        const auto start=remote_join_menu::ResumeOrigin::Clock::time_point{}+Ms(1000);
        CHECK(rb.begin_retry(start)&&rc.begin_retry(start)&&rb.next_attempt(start,true,true)&&rc.next_attempt(start,true,true));
        auto next_b=base_b,next_c=base_c;++next_b.token.serial;++next_c.token.serial;
        next_b.base.generation=next_c.base.generation=2;
        CHECK(rb.note_candidate(next_b,world,*b,start)&&rc.note_candidate(next_c,world,*c,start));
        CHECK(!rc.observed_candidate(next_b,world,*c,start)&&!rc.observed_candidate(next_c,world,*b,start));
        remote_join_menu::ResumeOrigin rc_trial{"192.168.1.5",29860,next_c,world,*c};
        CHECK(rc_trial.inherit_retry(rc,start+Ms(3000)));rc_trial.minimum_generation=3;
        CHECK(!rc_trial.candidate(next_c,world)&&!rc_trial.candidate(next_b,world));
        auto last=next_c;++last.token.serial;++last.base.generation;
        CHECK(rc_trial.candidate(last,world)&&rc_trial.next_attempt(start+Ms(3000),true,true)&&
            rc_trial.note_candidate(last,world,*c,start+Ms(3000)));
        CHECK(rc_trial.retry_deadline==rc.retry_deadline&&rc_trial.retry_attempts==2&&rb.retry_attempts==1);
    }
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
    travelled.campaign=campaign;
    const auto now=remote_join_menu::ResumeOrigin::Clock::time_point{}+std::chrono::seconds(1);
    CHECK(origin.begin_retry(now)&&origin.next_attempt(now,true,true));
    const auto original_deadline=origin.retry_deadline;
    auto stale=next;CHECK(origin.candidate(stale,world));
    CHECK(origin.note_candidate(travelled,world,*member,now));
    CHECK(origin.observed_candidate(travelled,world,*member,now)&&!origin.candidate(travelled,world)&&!origin.candidate(stale,world));
    auto newer=travelled;++newer.token.serial;++newer.base.generation;
    CHECK(origin.candidate(newer,world));
    auto retry=origin;
    CHECK(retry.begin_retry(now+std::chrono::seconds(10))&&retry.retry_deadline==original_deadline&&retry.retry_attempts==1);
    CHECK(retry.next_attempt(now+std::chrono::seconds(10),true,true)&&retry.retry_attempts==2&&retry.note_candidate(newer,world,*member,now+std::chrono::seconds(10)));
    CHECK(!retry.candidate(travelled,world));
    remote_join_menu::ResumeOrigin replacement{"192.168.1.5",29860,newer,world,*member};
    CHECK(replacement.inherit_retry(retry,now+std::chrono::seconds(11))&&replacement.retry_deadline==original_deadline&&replacement.retry_attempts==2);
    CHECK(!replacement.begin_retry(original_deadline)&&!replacement.next_attempt(original_deadline,true,true));
    replacement.reset_retry();
    CHECK(replacement.begin_retry(original_deadline)&&replacement.retry_deadline>original_deadline&&replacement.retry_attempts==0);

    std::cout<<"SAVED_GUEST_PROFILES_OK\n";
}
