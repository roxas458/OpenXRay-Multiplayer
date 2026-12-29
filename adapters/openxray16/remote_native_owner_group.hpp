#pragma once
#include "pending_inventory_activation.hpp"
#include <algorithm>
#include <chrono>
#include <optional>

// Pure interpretation of an independently read immutable common-save group.
// No store writes, starter kit or actor. An approved identity without current
// group custody is not a returning member and never becomes a fresh profile.
namespace oxrmp::remote_native_owner_startup {
enum class Origin {pristine_first,returning_checkpoint,supplemental_trial};
struct Custody {
    Origin origin;
    std::optional<personal::CheckpointMember> restored;
};
// A transiently busy protected local read must not permanently strand one
// member while another three-way admission succeeds. This clock is local to
// the existing exact NativeRequest. It neither keeps that request alive nor
// recycles a rejected/corrupt group's source. Bound expensive attempts and
// leave the original native request/link deadline untouched.
class CustodyReadRetry final {
    using Clock=std::chrono::steady_clock;
    static constexpr unsigned limit=5;
    unsigned attempts_{};
    std::optional<Clock::time_point> next_;
public:
    bool due(Clock::time_point now)const noexcept{
        return !attempts_||(attempts_<limit&&next_&&now>=*next_);
    }
    void finish(Clock::time_point now,bool unavailable)noexcept{
        if(!due(now))return;
        ++attempts_;next_.reset();
        if(unavailable&&attempts_<limit)
            next_=now+std::chrono::milliseconds(1000u<<(attempts_-1u));
    }
    void stop()noexcept{attempts_=limit;next_.reset();}
};
// A full read-only immutable proof may bridge an expired short network
// ACK in the excluded body staging lane. Only its original timestamp can
// close this bounded window; a cheap current group read cannot renew it.
inline bool excluded_image_read_fresh(std::chrono::steady_clock::time_point verified,
    std::chrono::steady_clock::time_point now)noexcept{
    return now>=verified&&now-verified<std::chrono::seconds(5);
}
// Gather simultaneous actual authenticated readers before the pristine
// first immutable group is sealed. A brief initial window absorbs slots
// crossing 150–200ms RTT. Only genuinely authenticated readers which are
// still transferring/loading permit the longer bounded window, never
// unused invitation capacity.
inline constexpr std::uint64_t first_cohort_quick_ms=750,first_cohort_readers_ms=10000;
inline bool first_cohort_wait(std::size_t requested,std::size_t authenticated,std::uint64_t elapsed_ms)noexcept{
    if(!requested||requested>bootstrap::max_managed_guests||authenticated<requested||
       authenticated>bootstrap::max_managed_guests)return true; // inconsistent/outdated census is not a first proof
    if(requested==bootstrap::max_managed_guests)return false;
    return elapsed_ms<first_cohort_quick_ms||(authenticated>requested&&elapsed_ms<first_cohort_readers_ms);
}
// A sealed campaign admits supplemental first kits one immutable writer
// at a time. Determine that writer's stable first member independently
// of ENet arrival/order, and validate the entire waiting trial cohort.
// Other actual trials may only carry their own signed newer-writer retry.
inline std::optional<pending_inventory::Roster> supplemental_order(const pending_inventory::Members& enrolled,
        pending_inventory::Roster trials){
    if(enrolled.empty()||trials.empty()||enrolled.size()>=bootstrap::max_managed_guests||
       trials.size()>bootstrap::max_managed_guests-enrolled.size()||!pending_inventory::same_roster(trials,trials))return {};
    pending_inventory::Roster existing;
    const auto& anchor=enrolled.front().key;
    for(const auto& row:enrolled){
        if(!row.expected_revision||row.key.campaign()!=anchor.campaign()||row.key.manifest()!=anchor.manifest())return {};
        existing.push_back(row.key);
    }
    if(!pending_inventory::same_roster(existing,existing))return {};
    for(const auto& member:trials)
        if(member.campaign()!=anchor.campaign()||member.manifest()!=anchor.manifest()||
           member.player()==personal::Guid{}||member.player()==anchor.campaign()||
           pending_inventory::select_member(enrolled,member))return {};
    std::sort(trials.begin(),trials.end(),[](const auto& a,const auto& b){return a.player()<b.player();});
    return trials;
}
inline std::optional<Custody> group_custody(const Profile& profile,personal::Guid campaign,
    const personal::Binding& selected,const std::vector<personal::Guid>& approved,
    const personal::CheckpointResult& group,bool pristine,bool exact_closed_absence=false){
    if(!party_profile::is_campaign(profile)||campaign==personal::Guid{}||selected.campaign()!=campaign||selected.manifest()!=profile.manifest||
       selected.player()==personal::Guid{}||selected.player()==campaign||approved.empty()||
       approved.size()>bootstrap::max_managed_guests||!std::is_sorted(approved.begin(),approved.end())||
       std::adjacent_find(approved.begin(),approved.end())!=approved.end()||
       std::find(approved.begin(),approved.end(),personal::Guid{})!=approved.end()||
       std::find(approved.begin(),approved.end(),campaign)!=approved.end()||
       !std::binary_search(approved.begin(),approved.end(),selected.player()))return {};
    if(group.status==personal::Status::missing&&group.members.empty()&&pristine)
        return Custody{Origin::pristine_first,{}}; // NO manufactured personal::State
    if(group.status!=personal::Status::restored||pristine||group.members.empty()||
       group.members.size()>approved.size())return {};
    pending_inventory::Roster anchored;
    for(const auto& row:group.members){
        if(row.key.campaign()!=campaign||row.key.manifest()!=profile.manifest||
           !std::binary_search(approved.begin(),approved.end(),row.key.player()))return {};
        anchored.push_back(row.key);
    }
    // A real group may predate an additional invitation. Every saved row
    // must be valid and still approved. Never synthesize a missing member
    // from another player's state or treat an unsealed namespace as fresh.
    if(!pending_inventory::exact_group(group,anchored,true))return {};
    const auto* member=pending_inventory::select_member(group.members,selected);
    if(member)return Custody{Origin::returning_checkpoint,*member};
    // This is only an excluded physical trial after an independently
    // checked complete existing namespace proves this exact approved ID
    // has never enrolled. Missing/corrupt returning profiles remain refused.
    if(exact_closed_absence&&group.members.size()<bootstrap::max_managed_guests)return Custody{Origin::supplemental_trial,{}};
    return {};
}
}
