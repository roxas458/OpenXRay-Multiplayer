#pragma once
#include "dropin_local_package.hpp"
#include "remote_checkpoint_cache.hpp"
#include "save_world_witness.hpp"
#include "pending_inventory_activation.hpp"
#include "oxrmp/checkpoint_digest.hpp"
#include "oxrmp/remote_member_auth.hpp"
#include <string_view>

namespace oxrmp::remote_common_archive {
// This small owner-private receipt is independent of the bounded disposable
// transfer cache. It never stores a stock basename/path or save bytes. It is
// NOT an admission, role, native reader or independently playable checkpoint.
namespace fs=std::filesystem;
using dropin_local::Bytes;
using checkpoint_digest::Digest;
struct Receipt {dropin_local::Manifest package;Digest image,group;};
inline constexpr std::size_t max_receipt_bytes=8+32+32+dropin_local::format::max_bytes,receipt_limit=4096;
inline std::string name(const Digest& digest){
    if(!checkpoint_digest::valid(digest))return {};
    std::string out;out.reserve(64+8);constexpr char hex[]="0123456789abcdef";
    for(auto byte:digest){out.push_back(hex[byte>>4]);out.push_back(hex[byte&15]);}
    out+=".receipt";return out;
}
inline bool receipt_name(std::string_view leaf)noexcept{
    return leaf.size()==72&&leaf.substr(64)==".receipt"&&std::all_of(leaf.begin(),leaf.begin()+64,[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
inline Bytes encode(const Receipt& r){
    if(!checkpoint_digest::valid(r.image)||!checkpoint_digest::valid(r.group)||!dropin_local::valid(r.package))return {};
    const auto manifest=dropin_local::format::encode(r.package);if(manifest.empty())return {};
    Bytes out{'O','X','S','R',1,0,0,0};out.insert(out.end(),r.image.begin(),r.image.end());out.insert(out.end(),r.group.begin(),r.group.end());out.insert(out.end(),manifest.begin(),manifest.end());return out;
}
inline std::optional<Receipt> decode(const Bytes& bytes){
    if(bytes.size()<=72||bytes.size()>max_receipt_bytes||std::memcmp(bytes.data(),"OXSR\x01\0\0\0",8))return {};
    Digest digest{},group{};std::copy_n(bytes.begin()+8,digest.size(),digest.begin());std::copy_n(bytes.begin()+40,group.size(),group.begin());
    const auto package=dropin_local::format::decode(Bytes(bytes.begin()+72,bytes.end()));if(!package)return {};
    Receipt result{*package,digest,group};return encode(result)==bytes?std::optional<Receipt>(std::move(result)):std::nullopt;
}
inline bool same_group_key(const dropin_local::Manifest& x,const dropin_local::Manifest& y)noexcept{
    return x.campaign==y.campaign&&x.world==y.world&&x.target.game==y.target.game&&x.target.protocol==y.target.protocol&&
        x.target.adapter==y.target.adapter&&x.target.manifest==y.target.manifest&&x.base.level==y.base.level&&
        x.base.receipt==y.base.receipt&&x.base.byte_count==y.base.byte_count;
}
inline bool same_image(const Receipt& a,const Receipt& b)noexcept{
    // Byte-identical publications may have distinct epochs/generations, but
    // must keep the actual same immutable group and stock image identity.
    return a.image==b.image&&a.group==b.group&&same_group_key(a.package,b.package);
}
// Canonical exact entire member edition, including the actual V13 clock,
// every native weapon/slot/condition and every independent stable identity.
// A differently ordered enumeration has the same digest, but no duplicate,
// missing, newly minted or rewritten member can match a historical receipt.
inline Digest group_digest(const dropin_local::Manifest& package,const pending_inventory::Members& members)noexcept{
    try{
        if(!dropin_local::valid(package)||members.empty()||members.size()>bootstrap::max_managed_guests)return {};
        std::vector<const personal::CheckpointMember*> ordered;pending_inventory::Roster roster;
        for(const auto& row:members){
            if(row.key.campaign()!=package.campaign||row.key.manifest()!=package.target.manifest)return {};
            ordered.push_back(&row);roster.push_back(row.key);
        }
        if(!pending_inventory::exact_group({personal::Status::restored,members},roster,true))return {};
        std::sort(ordered.begin(),ordered.end(),[](const auto* a,const auto* b){return a->key.player()<b->key.player();});
        Bytes canonical{'O','X','A','G',1,static_cast<std::uint8_t>(ordered.size()),0,0};
        for(auto v:{package.base.level,package.base.receipt,package.base.byte_count})dropin_local::io::put(canonical,v,8);
        for(const auto* row:ordered){
            const auto encoded=personal::encode(row->key,{row->expected_revision,row->state});
            if(encoded.empty()||encoded.size()>personal::max_bytes)return {};
            dropin_local::io::put(canonical,encoded.size(),4);canonical.insert(canonical.end(),encoded.begin(),encoded.end());
        }
        return checkpoint_digest::sha256(canonical.data(),canonical.size());
    }catch(...){return {};}
}
inline bool matches_group(const Receipt& receipt,const pending_inventory::Members& members)noexcept{
    return checkpoint_digest::valid(receipt.group)&&group_digest(receipt.package,members)==receipt.group;
}
inline std::optional<fs::path> directory(const fs::path& transfer,bool create){
    namespace cache=remote_checkpoint::cache_detail;
    if(!dropin_local::seeded(transfer)||!cache::private_directory(transfer,true)||!cache::private_directory(transfer.parent_path(),true))return {};
    const auto root=transfer.parent_path()/"common-save-receipts-v1";
    if(!fs::exists(fs::symlink_status(root))&&(!create||!cache::make_private_directory(root)))return {};
    return cache::private_directory(root,true)?std::optional<fs::path>(root):std::nullopt;
}
inline std::optional<Receipt> read(const fs::path& transfer,const Digest& digest)noexcept{
    try{
        const auto root=directory(transfer,false);const auto leaf=name(digest);if(!root||leaf.empty())return {};
        const auto file=*root/leaf;if(!dropin_local::detail::single_cache_file(file))return {};
        const auto bytes=dropin_local::io::read(file,max_receipt_bytes);const auto r=bytes?decode(*bytes):std::nullopt;
        if(!r||r->image!=digest||dropin_local::marker(transfer)!=r->package.campaign)return {};
        return r;
    }catch(...){return {};}
}
inline bool exact_writer(const dropin_local::Manifest& package,const party_disk::Pinned& image,const save_world_witness::Proof& proof)noexcept{
    try{
        if(!dropin_local::valid(package)||!proof.data||!(proof.base==package.base)||proof.campaign!=package.campaign||
           !proof.journal_revision||!proof.data->object_digest||!proof.data->journal.digest||!proof.data->journal.bytes||
           !(proof.data->party==save_world_witness::Scope{package.world,package.base.epoch,package.base.level,0,{1}})||
           !image||image->receipt!=package.base.receipt||image->bytes.size()!=package.base.byte_count||!checkpoint_size::valid_image(image->bytes.size())||
           checkpoint_file::fingerprint(image->bytes.data(),image->bytes.size())!=package.base.receipt)return false;
        checkpoint_file::Header h{};std::memcpy(h.data(),image->bytes.data(),sizeof(h));
        return h[0]==UINT32_MAX&&h[1]==7&&h[2]&&h[2]<=512u*1024u*1024u;
    }catch(...){return false;}
}
// Only bounded generated stages for this exact digest are ever inspected.
// An abandoned stage is not a receipt: never trust, delete, or promote its payload.
inline constexpr unsigned receipt_stages=16;
inline fs::path receipt_stage(const fs::path& root,const std::string& leaf,unsigned attempt){
    return root/(leaf+".writing"+(attempt?"."+std::to_string(attempt):std::string{}));
}
inline bool write_receipt(const fs::path& root,const std::string& leaf,const Bytes& data,const dropin_local::io::PublishLock& lock){
    namespace io=dropin_local::io;
    if(!lock.owns(root)||!receipt_name(leaf)||data.empty()||data.size()>max_receipt_bytes)return false;
    for(unsigned attempt=0;attempt<receipt_stages;++attempt){
        const auto stage=receipt_stage(root,leaf,attempt);std::error_code ec;
        const auto status=fs::symlink_status(stage,ec);
        if(status.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory))
            return io::write_staged(root,leaf,stage,data,false);
        if(ec||!io::interrupted_stage_bytes(stage,max_receipt_bytes))return false;
    }
    return false;
}
// Caller is the actual completed local canonical stock common writer (or
// the actual verified initial group's publication on that exact writer).
// Recheck full independent saved roster and image, never an advertised
// peer checksum, arbitrary path, uncommitted starter or a partial group.
inline bool remember(const fs::path& transfer,const dropin_local::Manifest& package,const party_disk::Pinned& image,
        const save_world_witness::Proof& proof)noexcept{
    try{
        if(!exact_writer(package,image,proof)||dropin_local::marker(transfer)!=package.campaign)return false;
        const auto approved=remote_member_auth::members(remote_member_auth::Role::host,package.target,package.campaign,true);
        if(!approved)return false;
        const personal::CheckpointKey key{package.base.level,package.base.receipt,package.base.byte_count};
        const auto group=personal::Store(transfer.parent_path()).load_closed_checkpoint(package.target,package.campaign,key,*approved);
        pending_inventory::Roster roster;for(const auto& row:group.members)roster.push_back(row.key);
        if(!pending_inventory::exact_group(group,roster,true))return false;
        const Receipt wanted{package,checkpoint_digest::sha256(image->bytes.data(),image->bytes.size()),group_digest(package,group.members)};
        const auto leaf=name(wanted.image);const auto data=encode(wanted);const auto root=directory(transfer,true);
        if(!root||leaf.empty()||data.empty())return false;
        const dropin_local::io::PublishLock lock(*root);if(!lock)return false;
        if(fs::exists(fs::symlink_status(*root/leaf))){const auto old=read(transfer,wanted.image);return old&&same_image(*old,wanted);}
        // Bounded compact metadata only; never reclaim, move or delete an
        // original user save or an independent personal group to make room.
        std::size_t count{},visited{};
        for(const auto& file:fs::directory_iterator(*root)){
            if(++visited>receipt_limit+64)return false;
            if(receipt_name(file.path().filename().string())&&++count>=receipt_limit)return false;
        }
        if(!write_receipt(*root,leaf,data,lock))return false; // no replacement
        const auto committed=read(transfer,wanted.image);return committed&&same_image(*committed,wanted);
    }catch(...){return false;}
}
// A legacy save may honestly predate archival receipts. A present but
// malformed, inaccessible or foreign receipt is not equivalent to absence.
// The still-present transfer pair cannot override known immutable evidence.
struct Lookup {
    Digest image{};
    bool absent{};
    std::optional<Receipt> receipt;
};
inline bool missing_leaf(const fs::path& file) noexcept{
    std::error_code ec;
    const auto st=fs::symlink_status(file,ec);
    return st.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory);
}
inline Lookup inspect_digest(const fs::path& transfer,const Digest& digest)noexcept{
    try{
        namespace cache=remote_checkpoint::cache_detail;
        if(!checkpoint_digest::valid(digest)||!dropin_local::seeded(transfer)||!cache::private_directory(transfer,true)||
           !cache::private_directory(transfer.parent_path(),true))return {};
        const auto root=transfer.parent_path()/"common-save-receipts-v1";
        if(missing_leaf(root))return {digest,true,{}};
        const auto actual=directory(transfer,false);const auto leaf=name(digest);
        if(!actual||leaf.empty())return {};
        if(missing_leaf(*actual/leaf)){
            // An interrupted writer is positive evidence this is not a legacy
            // save. Do not recover from the disposable transfer pair instead.
            for(unsigned attempt=0;attempt<receipt_stages;++attempt)
                if(!missing_leaf(receipt_stage(*actual,leaf,attempt)))return {digest,false,{}};
            // Publication may have finished while scanning the stage names.
            if(missing_leaf(*actual/leaf))return {digest,true,{}};
        }
        return {digest,false,read(transfer,digest)};
    }catch(...){return {};}
}
// Cold Continue has already consumed and released stock's compressed bytes.
// Only that reader's digest may name a prior receipt. A genuine legacy absence
// leaves the existing native closed-group/pristine checks in charge; a malformed
// or interrupted receipt must never be treated as an absent one.
inline bool continue_receipt_matches(const fs::path& transfer,const Digest& stock,const Profile& profile,
        const personal::Guid& campaign,const party_profile::World& world,const personal::CheckpointKey& key,
        const pending_inventory::Members* closed)noexcept{
    if(!checkpoint_digest::valid(stock))return false;
    const auto probe=inspect_digest(transfer,stock);if(probe.image!=stock)return false;
    if(!probe.receipt)return probe.absent;
    const auto& m=probe.receipt->package;
    return closed&&m.campaign==campaign&&m.world==world&&m.target.game==profile.game&&
        m.target.protocol==profile.protocol&&m.target.manifest==profile.manifest&&m.target.adapter==profile.adapter&&
        m.base.level==key.level&&m.base.receipt==key.receipt&&m.base.byte_count==key.byte_count&&
        matches_group(*probe.receipt,*closed);
}
// Input is the host-selected existing stock file already read under its
// ordinary local save-root checks. No filesystem path arrives in a packet.
inline Lookup inspect_selected(const fs::path& transfer,const dropin_local::Manifest& live,const Bytes& stock)noexcept{
    try{
        if(!dropin_local::valid(live)||!checkpoint_size::valid_image(stock.size()))return {};
        checkpoint_file::Header h{};std::memcpy(h.data(),stock.data(),sizeof(h));
        if(h[0]!=UINT32_MAX||h[1]!=7||!h[2]||h[2]>512u*1024u*1024u)return {};
        const auto digest=checkpoint_digest::sha256(stock.data(),stock.size());
        auto r=inspect_digest(transfer,digest);if(!r.receipt)return r;
        const auto& m=r.receipt->package;
        if(m.campaign!=live.campaign||!(m.world==live.world)||!bootstrap::compatible_world(m.target,live.target)||
           stock.size()!=m.base.byte_count||checkpoint_file::fingerprint(stock.data(),stock.size())!=m.base.receipt||
           r.receipt->image!=digest)r.receipt.reset();
        return r;
    }catch(...){return {};}
}
inline std::optional<Receipt> lookup_selected(const fs::path& transfer,const dropin_local::Manifest& live,const Bytes& stock)noexcept{
    return inspect_selected(transfer,live,stock).receipt;
}
}
