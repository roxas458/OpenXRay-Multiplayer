#pragma once
#include "pending_inventory_activation.hpp"
#include <algorithm>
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
