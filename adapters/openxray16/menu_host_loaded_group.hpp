#pragma once
#include "pending_inventory_startup.hpp"
#include "save_world_witness.hpp"
#include "remote_host_campaign.hpp"
#include "oxrmp/remote_member_auth.hpp"
#include <thread>

namespace oxrmp::menu_host_loaded_group {
// This narrow recovery lane is only a real local marked stock reader with
// all physical private owners absent. It recovers existing independent
// immutable member states; no starter, role, actor or live state is inferred.
struct Scope {
    Profile profile;
    pending_inventory::LoadedCheckpoint reader;
    save_world_witness::Scope owner;
    std::filesystem::path transfer;
};
inline bool valid(const Scope& s)noexcept{
    const auto& f=s.reader;const auto& live=s.owner;
    try{
        const auto label=s.profile.manifest.rfind(':');
        return label!=std::string::npos&&party_profile::manifest(f.world,s.profile.manifest.substr(label+1))==s.profile.manifest&&
            party_profile::is_campaign(s.profile)&&live.valid()&&live.members.size()==1&&live.actor==0&&f.actor==0&&
            f.campaign!=personal::Guid{}&&f.world==live.world&&f.key.level==live.level&&f.reader.scene&&f.reader.load&&
            f.key.level==campaign_level_id(s.profile.adapter)&&f.key.receipt&&checkpoint_size::valid_image(f.key.byte_count)&&
            remote_checkpoint::cache_detail::private_directory(s.transfer,true)&&
            remote_checkpoint::cache_detail::private_directory(s.transfer.parent_path(),true)&&
            dropin_local::seeded(s.transfer)&&dropin_local::marker(s.transfer)==f.campaign;
    }catch(...){return false;}
}
inline bool same(const Scope& a,const Scope& b)noexcept{
    return a.profile.game==b.profile.game&&a.profile.adapter==b.profile.adapter&&a.profile.manifest==b.profile.manifest&&a.profile.protocol==b.profile.protocol&&
        a.reader.campaign==b.reader.campaign&&a.reader.world==b.reader.world&&a.reader.actor==b.reader.actor&&a.reader.reader==b.reader.reader&&
        resident_inventory::same_checkpoint(a.reader.key,b.reader.key)&&a.owner==b.owner&&a.transfer==b.transfer;
}
inline bool managed_group(const personal::CheckpointResult& result,const Scope& s,const std::vector<personal::Guid>& approved){
    if(result.status!=personal::Status::restored||result.members.empty()||result.members.size()>bootstrap::max_managed_guests)return false;
    pending_inventory::Roster roster;
    for(const auto& row:result.members){
        if(row.key.campaign()!=s.reader.campaign||row.key.manifest()!=s.profile.manifest||
           !std::binary_search(approved.begin(),approved.end(),row.key.player()))return false;
        roster.push_back(row.key);
    }
    return pending_inventory::exact_group(result,roster,true);
}
class Capture final {
    Scope source_;
    std::vector<personal::Guid> approved_;
    pending_inventory::Members members_;
    const std::thread::id thread_=std::this_thread::get_id();
    bool attempted_{};
    Capture(Scope source,std::vector<personal::Guid> ids,pending_inventory::Members members):
        source_(std::move(source)),approved_(std::move(ids)),members_(std::move(members)){}
public:
    Capture(Capture&&)=default;Capture(const Capture&)=delete;
    static std::optional<Capture> begin(Scope actual)noexcept{
        try{
            if(!valid(actual))return {};
            const auto approved=remote_member_auth::members(remote_member_auth::Role::host,actual.profile,actual.reader.campaign,true);
            if(!approved)return {};
            const personal::Store store(actual.transfer.parent_path());
            auto group=store.load_closed_checkpoint(actual.profile,actual.reader.campaign,actual.reader.key,*approved);
            if(!managed_group(group,actual,*approved))return {};
            return Capture(std::move(actual),*approved,std::move(group.members));
        }catch(...){return {};}
    }
    // New destination is an actual completed canonical local stock writer,
    // never a copied prior stock image or a guest's advertised checkpoint.
    bool seal(const Scope& fresh,personal::CheckpointKey destination,const save_world_witness::Proof& proof)noexcept{
        if(thread_!=std::this_thread::get_id()||attempted_)return false;
        attempted_=true;
        try{
            if(!valid(fresh)||!same(source_,fresh)||!proof.data||!(proof.data->party==fresh.owner)||
               proof.campaign!=fresh.reader.campaign||proof.base.epoch!=fresh.owner.epoch||proof.base.level!=fresh.owner.level||
               proof.base.receipt!=destination.receipt||proof.base.byte_count!=destination.byte_count||proof.base.level!=destination.level||
               !proof.base.generation||!proof.data->object_digest||!proof.data->journal.digest)return false;
            const auto approved=remote_member_auth::members(remote_member_auth::Role::host,fresh.profile,fresh.reader.campaign,true);
            if(!approved||*approved!=approved_)return false;
            const personal::Store store(fresh.transfer.parent_path());
            // Source group and all actual personal revisions are rechecked
            // atomically in the store lock, and only a new immutable group is
            // published. Never modify any independent member profile.
            const auto copied=store.copy_closed_checkpoint(fresh.profile,fresh.reader.campaign,fresh.reader.key,destination,approved_,members_);
            if((copied.status!=personal::Status::created&&copied.status!=personal::Status::restored)||
               !pending_inventory::same_members(copied.members,members_))return false;
            const auto actual=store.load_closed_checkpoint(fresh.profile,fresh.reader.campaign,destination,approved_);
            const auto after=remote_member_auth::members(remote_member_auth::Role::host,fresh.profile,fresh.reader.campaign,true);
            return after&&*after==approved_&&managed_group(actual,fresh,approved_)&&pending_inventory::same_members(actual.members,members_);
        }catch(...){return false;}
    }
};
}
