#pragma once
#include "dropin_local_package.hpp"
#include "remote_checkpoint_cache.hpp"
#if defined(_WIN32)
#include <bcrypt.h>
#endif

namespace oxrmp::remote_host_campaign {
namespace fs=std::filesystem;
namespace io=dropin_local::io;
using Guid=party_profile::Guid;
using Bytes=dropin_local::Bytes;
inline constexpr unsigned campaign_limit=128;
struct Package {Guid campaign{};fs::path transfer;};
inline std::string leaf(Guid id){
    if(id==Guid{})return {};
    std::string name="campaign-";constexpr char hex[]="0123456789abcdef";
    for(auto word:id)for(int n=60;n>=0;n-=4)name.push_back(hex[(word>>n)&15]);
    return name;
}
// Stable manifest and world pair, not the current adapter/map. The native
// marked stock save contains the campaign GUID; this independently protected
// record binds it to its original installed world and stable label.
inline Bytes scope_record(Guid id,const party_profile::World& world,std::string_view label){
    const auto manifest=party_profile::manifest(world,label);
    if(id==Guid{}||manifest.empty()||manifest.size()>128)return {};
    Bytes out{'O','X','H','C',1,0,0,0};
    for(auto x:id)io::put(out,x,8);
    out.push_back(static_cast<std::uint8_t>(manifest.size()));out.insert(out.end(),manifest.begin(),manifest.end());
    return out;
}
inline bool exact_scope(const fs::path& directory,const Bytes& expected){
    const auto file=directory/"campaign.scope";
    if(expected.empty()||!dropin_local::detail::single_cache_file(file))return false;
    const auto bytes=io::read(file,expected.size(),expected.size());
    return bytes&&*bytes==expected&&dropin_local::detail::single_cache_file(file);
}
namespace detail {
// Same actual current-user protected-directory provider as the remote
// checkpoint importer, but a separate root and stable campaign namespace.
// A marked save may LOOK UP its exact local root, never create a new one
// or pick a more recent candidate, profile, nickname or network path.
inline std::optional<fs::path> root(const fs::path& stock_saves,bool create,const char*& stage)noexcept{
    try{
#if defined(_WIN32)
        stage="lineage/LocalAppData lookup";
        PWSTR path=nullptr;
        const auto rc=SHGetKnownFolderPath(FOLDERID_LocalAppData,KF_FLAG_DEFAULT,nullptr,&path);
        struct Free{PWSTR p;~Free(){if(p)CoTaskMemFree(p);}} free{path};
        if(FAILED(rc)||!path)return {};
        const auto parent=fs::path(path).lexically_normal();
        stage="lineage/LocalAppData path";
        if(!io::safe_dir(parent))return {};
        stage="lineage/stock saves path";
        // Enrollment runs before the first native write, which is what would
        // otherwise create the folder. A read-only lookup never creates it.
        if(!(create?io::ensure_save_dir(stock_saves):io::safe_dir(stock_saves)))return {};
        const auto out=parent/L"OXRMP-Host-Private-v1";
        stage="lineage/private root location";
        if(!fs::exists(fs::symlink_status(out))){
            if(!create||!io::separate_candidate(out,stock_saves))return {};
            // A second host may create the shared root first. Always verify
            // the resulting directory, including its protected user-only ACL.
            stage="lineage/private root creation";
            if(!remote_checkpoint::cache_detail::make_private_directory(out)&&!fs::exists(fs::symlink_status(out)))return {};
        }
        stage="lineage/private root owner or ACL";
        if(!remote_checkpoint::cache_detail::private_directory(out,true))return {};
        stage="lineage/private root separation";
        if(!io::separate(out,stock_saves))return {};
        return out;
#else
        (void)stock_saves;(void)create;(void)stage;return {};
#endif
    }catch(...){return {};}
}
inline bool within_limit(const fs::path& root){
    unsigned count=0;
    for(const auto& item:fs::directory_iterator(root)){
        if(++count>=campaign_limit||!remote_checkpoint::cache_detail::private_directory(item.path(),true))return false;
        const auto name=item.path().filename().string();constexpr std::string_view prefix="campaign-";
        if(name.size()!=prefix.size()+32||name.substr(0,prefix.size())!=prefix)return false;
        for(const auto c:std::string_view(name).substr(prefix.size()))if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
    }
    return true;
}
}
inline std::optional<Package> resolve(const fs::path& saves,Guid campaign,const party_profile::World& world,std::string_view label)noexcept{
    try{
        const auto expected=scope_record(campaign,world,label);
        const char* stage=nullptr;
        const auto parent=detail::root(saves,false,stage);
        if(expected.empty()||!parent)return {};
        const auto folder=*parent/leaf(campaign),transfer=folder/"transfer";
        if(!remote_checkpoint::cache_detail::private_directory(folder,true)||
           !remote_checkpoint::cache_detail::private_directory(transfer,true)||
           !io::separate(transfer,saves)||!exact_scope(folder,expected)||
           !dropin_local::seeded_exact(transfer,campaign))return {};
        return Package{campaign,transfer};
    }catch(...){return {};}
}
// Called only by the actual owner-frame stock writer for a new unmarked
// native campaign. It allocates a unique local root and marker, but does NOT
// claim the save lineage. The stock writer independently claims that exact
// marker before serializing its original campaign chunk.
inline std::optional<Package> create(const fs::path& saves,const party_profile::World& world,std::string_view label,const char*& stage)noexcept{
    stage="lineage/campaign identity";
    try{
#if defined(_WIN32)
        if(!world.valid()||!party_profile::label_ok(label))return {};
        const auto parent=detail::root(saves,true,stage);if(!parent)return {};
        stage="lineage/campaign count or existing directory";
        if(!detail::within_limit(*parent))return {};
        stage="lineage/campaign GUID";
        Guid campaign{};
        if(BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(campaign.data()),static_cast<ULONG>(sizeof(campaign)),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0||
           campaign==Guid{})return {};
        const auto folder=*parent/leaf(campaign),transfer=folder/"transfer";
        const auto expected=scope_record(campaign,world,label);
        stage="lineage/campaign directory creation or ACL";
        if(expected.empty()||fs::exists(fs::symlink_status(folder))||
           !remote_checkpoint::cache_detail::make_private_directory(folder))return {};
        stage="lineage/transfer directory creation or ACL";
        if(!remote_checkpoint::cache_detail::make_private_directory(transfer))return {};
        stage="lineage/transfer separation";
        if(!io::separate(transfer,saves))return {};
        stage="lineage/campaign.scope write or verification";
        if(!io::write(folder,"campaign.scope",expected)||!exact_scope(folder,expected))return {};
        stage="lineage/campaign.id write or verification";
        if(!io::write(transfer,"campaign.id",dropin_local::format::id(campaign))||
           dropin_local::marker(transfer)!=campaign||dropin_local::seeded(transfer))return {};
        return Package{campaign,transfer};
#else
        (void)saves;(void)world;(void)label;return {};
#endif
    }catch(...){return {};}
}
}
