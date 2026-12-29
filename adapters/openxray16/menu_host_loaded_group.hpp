#pragma once
#include "pending_inventory_startup.hpp"
#include "save_world_witness.hpp"
#include "native_arrival_writer.hpp"
#include "remote_host_campaign.hpp"
#include "remote_common_archive.hpp"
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
            checkpoint_digest::valid(f.stock_image)&&
            remote_checkpoint::cache_detail::private_directory(s.transfer,true)&&
            remote_checkpoint::cache_detail::private_directory(s.transfer.parent_path(),true)&&
            dropin_local::seeded(s.transfer)&&dropin_local::marker(s.transfer)==f.campaign;
    }catch(...){return false;}
}
inline bool same(const Scope& a,const Scope& b)noexcept{
    return a.profile.game==b.profile.game&&a.profile.adapter==b.profile.adapter&&a.profile.manifest==b.profile.manifest&&a.profile.protocol==b.profile.protocol&&
        a.reader.campaign==b.reader.campaign&&a.reader.world==b.reader.world&&a.reader.actor==b.reader.actor&&a.reader.reader==b.reader.reader&&
        resident_inventory::same_checkpoint(a.reader.key,b.reader.key)&&a.reader.stock_image==b.reader.stock_image&&a.owner==b.owner&&a.transfer==b.transfer;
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
// A selected stock reader can enter either the automatic Continue writer,
// an ordinary stock save, or the real level-changer. All dormant captures
// must use the same archive witness, never a weaker manual/travel fallback.
inline bool archive_matches(const Scope& s,const pending_inventory::Members& members)noexcept{
    return remote_common_archive::continue_receipt_matches(s.transfer,s.reader.stock_image,
        s.profile,s.reader.campaign,s.reader.world,s.reader.key,&members);
}
class Capture final {
    Scope source_;
    std::vector<personal::Guid> approved_;
    pending_inventory::Members members_;
    const std::thread::id thread_=std::this_thread::get_id();
    bool attempted_{};
    std::optional<personal::CheckpointKey> sealed_;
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
            if(!managed_group(group,actual,*approved)||!archive_matches(actual,group.members))return {};
            return Capture(std::move(actual),*approved,std::move(group.members));
        }catch(...){return {};}
    }
    // New destination is an actual completed canonical local stock writer,
    // never a copied prior stock image or a guest's advertised checkpoint.
    bool seal(const Scope& fresh,personal::CheckpointKey destination,const save_world_witness::Proof& proof)noexcept{
        if(thread_!=std::this_thread::get_id()||attempted_)return false;
        attempted_=true;
        try{
            if(!valid(fresh)||!same(source_,fresh)||!archive_matches(fresh,members_)||!proof.data||!(proof.data->party==fresh.owner)||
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
            if(!after||*after!=approved_||!managed_group(actual,fresh,approved_)||!pending_inventory::same_members(actual.members,members_))return false;
            sealed_=destination;return true;
        }catch(...){return false;}
    }
    const pending_inventory::Members* source_members(const Scope& fresh)const noexcept{
        return thread_==std::this_thread::get_id()&&!attempted_&&same(source_,fresh)?&members_:nullptr;
    }
    // Only the actual completed checked writer can provide this unchanged
    // row for carrying already-existing process-local first provenance.
    const personal::CheckpointMember* verified_member(const Scope& fresh,personal::CheckpointKey destination,
            const personal::Binding& exact)const noexcept{
        if(thread_!=std::this_thread::get_id()||!sealed_||!same(source_,fresh)||
           !resident_inventory::same_checkpoint(*sealed_,destination))return nullptr;
        return pending_inventory::select_member(members_,exact);
    }
};
// Dormant members neither exist in the source stock scene nor own a pending
// native body. Capture their *exact already persisted* independent records
// before freeze retires the real loaded-reader receipt. The stock arrival
// writer's verified new bytes are the sole authority for the destination key.
class Travel final {
    Scope source_;
    Profile target_;
    std::vector<personal::Guid> approved_;
    pending_inventory::Members members_;
    std::uint64_t nonce_{},changer_{};
    std::uint32_t transaction_{};
    const std::thread::id thread_=std::this_thread::get_id();
    bool attempted_{};
    std::optional<personal::CheckpointKey> arrival_;
    Travel(Scope source,Profile target,std::vector<personal::Guid> approved,pending_inventory::Members members,
           std::uint64_t nonce,std::uint64_t changer,std::uint32_t transaction):
        source_(std::move(source)),target_(std::move(target)),approved_(std::move(approved)),members_(std::move(members)),
        nonce_(nonce),changer_(changer),transaction_(transaction){}
    bool same_credentials()const{
        const auto a=remote_member_auth::members(remote_member_auth::Role::host,source_.profile,source_.reader.campaign,true);
        const auto b=remote_member_auth::members(remote_member_auth::Role::host,target_,source_.reader.campaign,true);
        return a&&b&&*a==approved_&&*b==approved_;
    }
    bool source_current()const{
        if(thread_!=std::this_thread::get_id()||!valid(source_)||!same_credentials())return false;
        const personal::Store store(source_.transfer.parent_path());
        const auto actual=store.load_closed_checkpoint(source_.profile,source_.reader.campaign,source_.reader.key,approved_);
        return managed_group(actual,source_,approved_)&&pending_inventory::same_members(actual.members,members_)&&archive_matches(source_,members_);
    }
public:
    Travel(Travel&&)=default;Travel(const Travel&)=delete;
    static std::optional<Travel> begin(Scope actual,Profile target,std::uint64_t nonce,std::uint64_t changer,std::uint32_t transaction)noexcept{
        try{
            if(!valid(actual)||!nonce||!changer||!transaction||!party_profile::is_campaign(target)||
               target.game!=actual.profile.game||target.protocol!=actual.profile.protocol||target.manifest!=actual.profile.manifest||
               campaign_level_id(target.adapter)==actual.reader.key.level)return {};
            const auto approved=remote_member_auth::members(remote_member_auth::Role::host,actual.profile,actual.reader.campaign,true);
            if(!approved)return {};
            const personal::Store store(actual.transfer.parent_path());
            auto group=store.load_closed_checkpoint(actual.profile,actual.reader.campaign,actual.reader.key,*approved);
            if(!managed_group(group,actual,*approved)||!archive_matches(actual,group.members))return {};
            // State carries only private value identities/condition/counters;
            // no source scene object/graph/stock item owner ID is copied.
            // Transient drug or currently unsupported worn-state remains
            // fenced by managed_group, never normalized for a new map.
            Travel out(std::move(actual),std::move(target),*approved,std::move(group.members),nonce,changer,transaction);
            return out.source_current()?std::optional<Travel>(std::move(out)):std::nullopt;
        }catch(...){return {};}
    }
    bool source_reader_current(pending_inventory::ReaderWorld live)const noexcept{
        return thread_==std::this_thread::get_id()&&!attempted_&&live==source_.reader.reader;
    }
    bool seal_arrival(const native_arrival_writer::Proof& proof,const std::filesystem::path& transfer)noexcept{
        if(thread_!=std::this_thread::get_id()||attempted_)return false;
        attempted_=true;
        try{
            auto destination=source_.owner;destination.level=campaign_level_id(target_.adapter);
            if(transfer!=source_.transfer||!(proof.source_scope==source_.owner)||!(proof.scope==destination)||
               proof.campaign!=source_.reader.campaign||proof.nonce!=nonce_||proof.changer!=changer_||proof.transaction!=transaction_||
               !proof.image||!proof.world||!(proof.world->party==destination)||!proof.world->object_digest||!proof.world->journal.digest||
               !source_current())return false;
            const personal::CheckpointKey key{destination.level,proof.image->receipt,proof.image->bytes.size()};
            const personal::Store store(transfer.parent_path());
            // Compare source exact roster, each existing profile revision and
            // destination no-clobber publication in the very same Store lock.
            const auto copied=store.copy_closed_checkpoint(source_.profile,target_,source_.reader.campaign,source_.reader.key,key,approved_,members_);
            if((copied.status!=personal::Status::created&&copied.status!=personal::Status::restored)||
               !pending_inventory::same_members(copied.members,members_))return false;
            arrival_=key;
            return current(transfer,key);
        }catch(...){return false;}
    }
    bool current(const std::filesystem::path& transfer,personal::CheckpointKey arrival)const noexcept{
        try{
            if(!arrival_||transfer!=source_.transfer||!resident_inventory::same_checkpoint(*arrival_,arrival)||!source_current())return false;
            const personal::Store store(transfer.parent_path());
            const auto actual=store.load_closed_checkpoint(target_,source_.reader.campaign,arrival,approved_);
            return actual.status==personal::Status::restored&&pending_inventory::same_members(actual.members,members_)&&same_credentials();
        }catch(...){return false;}
    }
    const pending_inventory::LoadedCheckpoint& source_reader()const noexcept{return source_.reader;}
    const personal::CheckpointMember* verified_arrival_member(const pending_inventory::LoadedCheckpoint& actual,
            const personal::Binding& exact)const noexcept{
        try{
            if(!(actual.world==source_.reader.world)||actual.campaign!=source_.reader.campaign||actual.actor!=source_.reader.actor||
               actual.reader.scene==source_.reader.reader.scene||!actual.reader.scene||source_.reader.reader.load==UINT64_MAX||
               actual.reader.load!=source_.reader.reader.load+1||!current(source_.transfer,actual.key))return nullptr;
            return pending_inventory::select_member(members_,exact);
        }catch(...){return nullptr;}
    }
};

}
