#pragma once
#include "oxrmp/observer_action.hpp"
#include <vector>
#include <algorithm>
#include <optional>
#include <utility>

namespace oxrmp::managed_guest_party {
// Locally provisioned stable identities only. This roster is neither an
// acknowledgement of a connected peer nor a durable inventory/recovery grant.
struct Roster {personal::Binding primary;std::vector<personal::Binding> members;};
inline bool contains(const Roster& r,const personal::Binding& member){
    return std::any_of(r.members.begin(),r.members.end(),[&](const auto& b){return observer_action::same(b,member);});
}
inline bool valid(const Roster& r){
    if(r.members.empty()||r.members.size()>bootstrap::max_managed_guests||!contains(r,r.primary))return false;
    for(std::size_t n=0;n<r.members.size();++n){
        const auto& member=r.members[n];
        if(member.manifest()!=r.primary.manifest()||member.campaign()!=r.primary.campaign()||
           member.player()==member.campaign()||member.player()==personal::Guid{})return false;
        for(std::size_t j=0;j<n;++j)if(r.members[j].player()==member.player())return false;
    }
    return true;
}
inline bool same(const Roster& a,const Roster& b){
    if(!valid(a)||!valid(b)||!observer_action::same(a.primary,b.primary)||a.members.size()!=b.members.size())return false;
    for(const auto& member:a.members)if(!contains(b,member))return false;
    return true;
}
// Build a value-only append candidate BEFORE the live listener publishes
// the explicit host approval. Existing primary/order stay unchanged even
// when the new stable identity sorts earlier. This does not authorize an
// actor or repair/replace an unknown or duplicate roster entry.
inline std::optional<Roster> append_preserving(const Roster& old,const personal::Binding& member){
    if(!valid(old)||old.members.size()>=bootstrap::max_managed_guests||contains(old,member)||
       member.manifest()!=old.primary.manifest()||member.campaign()!=old.primary.campaign()||
       member.player()==member.campaign()||member.player()==personal::Guid{})return {};
    auto next=old;next.members.push_back(member);
    return valid(next)?std::optional<Roster>(std::move(next)):std::nullopt;
}

}
