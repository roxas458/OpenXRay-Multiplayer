#pragma once
#include "pending_inventory_activation.hpp"
#include "personal_checkpoint_native.hpp"
#include "oxrmp/campaign.hpp"
#include "oxrmp/checkpoint_size.hpp"

namespace oxrmp::managed_supply {
// The stock parent vector alone cannot prove custody: another CSE might
// point to the actor without appearing in that vector. Called only on snapshots
// or teardown, never on a movement frame. Iterate actual registered rows, not
// the entire 16-bit ID space.
template<class Map,class IDs>
bool complete_server_children(const Map& entities,std::uint16_t parent,const IDs& owned) noexcept {
    if(!parent||parent==UINT16_MAX||owned.size()>personal::capacity)return false;
    std::array<std::uint16_t,personal::capacity> ids{};
    auto end=std::copy(owned.begin(),owned.end(),ids.begin());
    std::sort(ids.begin(),end);
    if(std::adjacent_find(ids.begin(),end)!=end)return false;
    std::size_t n=0;
    for(const auto& row:entities){
        const auto* entity=row.second;if(!entity)return false;
        if(entity->ID_Parent!=parent)continue;
        if(!row.first||row.first==UINT16_MAX||row.first==parent||entity->ID!=row.first||
           !std::binary_search(ids.begin(),end,row.first))return false;
        ++n;
    }
    return n==owned.size();
}
struct Source {
    Profile profile; personal::Guid campaign; personal::CheckpointKey checkpoint;
    personal::CheckpointMember member;
};
inline bool same(const Source& a,const Source& b){
    return a.profile.game==b.profile.game&&a.profile.manifest==b.profile.manifest&&a.profile.adapter==b.profile.adapter&&
        a.profile.protocol==b.profile.protocol&&a.campaign==b.campaign&&resident_inventory::same_checkpoint(a.checkpoint,b.checkpoint)&&
        resident_inventory::same(a.member.key,b.member.key)&&a.member.expected_revision==b.member.expected_revision&&a.member.state==b.member.state;
}
inline bool valid(const Source& a){
    return party_profile::is_campaign(a.profile)&&a.campaign!=personal::Guid{}&&a.member.key.campaign()==a.campaign&&
        a.member.key.manifest()==a.profile.manifest&&a.member.expected_revision&&a.checkpoint.level==campaign_level_id(a.profile.adapter)&&
        a.checkpoint.receipt&&checkpoint_size::valid_image(a.checkpoint.byte_count)&&pending_inventory::managed_state(a.member.state);
}
// In-process handoff from immutable prior host group to actual native actor,
// and back BEFORE destruction. Only a separate, verified native writer seals.
class Handoff {
    std::optional<Source> base_;
    std::optional<personal::State> captured_;
    lifetime::Mark open_;
    bool borrowed_=false;
public:
    bool engaged()const noexcept{return bool(base_);}
    bool live()const noexcept{return borrowed_;}
    std::optional<personal::State> acquire(const Source& durable,lifetime::Mark owner){
        if(!valid(durable)||!owner.alive()||borrowed_||(base_&&!same(*base_,durable)))return {};
        personal::State next=captured_?*captured_:durable.member.state;
        base_=durable;open_=owner;borrowed_=true;return next;
    }
    bool owns(lifetime::Mark owner)const noexcept {return borrowed_&&open_.same(owner);}
    bool retire(lifetime::Mark owner,const personal::State& audited){
        if(!borrowed_||!open_.same(owner)||!pending_inventory::managed_state(audited))return false;
        captured_=audited;open_={};borrowed_=false;return true;
    }
    std::optional<personal_checkpoint_native::Capture> snapshot_live(const Source& durable,lifetime::Mark owner,
            const personal::State& audited) const{
        using namespace personal_checkpoint_native;
        if(!owns(owner)||!base_||!valid(durable)||!same(*base_,durable)||!pending_inventory::managed_state(audited))return {};
        return Capture{CaptureState::captured,durable.profile,durable.campaign,{{durable.member.key,durable.member.expected_revision,audited}}};
    }
    std::optional<personal_checkpoint_native::Capture> snapshot(const Source& durable)const{
        using namespace personal_checkpoint_native;
        if(!base_||borrowed_||!captured_||!valid(durable)||!same(*base_,durable))return {};
        return Capture{CaptureState::captured,durable.profile,durable.campaign,{{durable.member.key,durable.member.expected_revision,*captured_}}};
    }
};
}
