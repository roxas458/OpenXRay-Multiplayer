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
inline std::optional<fs::path> root(const fs::path& stock_saves,bool create,const char** reason=nullptr)noexcept{
    try{
#if defined(_WIN32)
        PWSTR path=nullptr;
        const auto rc=SHGetKnownFolderPath(FOLDERID_LocalAppData,KF_FLAG_DEFAULT,nullptr,&path);
        struct Free{PWSTR p;~Free(){if(p)CoTaskMemFree(p);}} free{path};
        if(FAILED(rc)||!path){if(reason)*reason="LocalAppData known folder lookup failed";return {};}
        const auto parent=fs::path(path).lexically_normal();
        if(!io::safe_dir(parent)){if(reason)*reason="LocalAppData path safety rejected";return {};}
        if(!io::safe_dir(stock_saves)){if(reason)*reason="stock VFS save directory safety rejected";return {};}
        const auto out=parent/L"OXRMP-Host-Private-v1";
        if(!fs::exists(fs::symlink_status(out))){
            if(!create||!io::separate_candidate(out,stock_saves))return {};
            // A concurrent host may create the same root first. Always
            // require the final protected ACL and separation proof below.
            (void)remote_checkpoint::cache_detail::make_private_directory(out);
        }
        if(!remote_checkpoint::cache_detail::private_directory(out,true)){if(reason)*reason="private root owner or protected ACL rejected";return {};}
        if(!io::separate(out,stock_saves)){if(reason)*reason="private root overlaps stock save directory";return {};}
        return out;
#else
        (void)stock_saves;(void)create;return {};
#endif
    }catch(...){return {};}
}
inline bool within_limit(const fs::path& root){
    unsigned count=0;
    for(const auto& item:fs::directory_iterator(root)){
        if(++count>=campaign_limit||!remote_checkpoint::cache_detail::private_directory(item.path(),true))return false;
        const auto name=item.path().filename().native();
        const auto prefix=fs::path("campaign-").native();
        if(name.size()!=prefix.size()+32||name.compare(0,prefix.size(),prefix)!=0)return false;
        for(const auto c:name.substr(prefix.size()))if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
    }
    return true;
}
}
inline std::optional<Package> resolve(const fs::path& saves,Guid campaign,const party_profile::World& world,std::string_view label)noexcept{
    try{
        const auto expected=scope_record(campaign,world,label);
        const auto parent=detail::root(saves,false);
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
inline std::optional<Package> create(const fs::path& saves,const party_profile::World& world,std::string_view label,const char** reason=nullptr)noexcept{
    if(reason)*reason="exception during campaign allocation";
    const auto fail=[&](const char* stage)->std::optional<Package>{if(reason)*reason=stage;return {};};
    try{
#if defined(_WIN32)
        if(!world.valid()||!party_profile::label_ok(label))return fail("invalid campaign world or label");
        const char* root_failure="private root path or ACL rejected";
        const auto parent=detail::root(saves,true,&root_failure);if(!parent)return fail(root_failure);
        if(!detail::within_limit(*parent))return fail("private root entries or campaign limit rejected");
        Guid campaign{};
        if(BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(campaign.data()),static_cast<ULONG>(sizeof(campaign)),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0||
           campaign==Guid{})return fail("campaign GUID generation failed");
        const auto folder=*parent/leaf(campaign),transfer=folder/"transfer";
        const auto expected=scope_record(campaign,world,label);
        if(expected.empty()||fs::exists(fs::symlink_status(folder)))return fail("invalid scope or campaign directory collision");
        if(!remote_checkpoint::cache_detail::make_private_directory(folder))return fail("campaign directory creation or ACL failed");
        // Only clean the fresh namespace allocated by this invocation.
        // Never recursively remove a directory or touch a resolved campaign.
        struct Pending {
            fs::path folder,transfer;
            bool owns_transfer=false,committed=false;
            ~Pending() noexcept {
                if(committed)return;
                // Fail closed on unexpected entries, including another
                // writer's files. Only remove empty, still-private leaves.
                try {
                    if(!remote_checkpoint::cache_detail::private_directory(folder,true))return;
                    std::error_code ec;
                    if(owns_transfer&&remote_checkpoint::cache_detail::private_directory(transfer,true))
                        fs::remove(transfer,ec);
                    fs::remove(folder,ec);
                }catch(...){}
            }
        } pending{folder,transfer};
        if(!remote_checkpoint::cache_detail::make_private_directory(transfer))return fail("transfer directory creation or ACL failed");
        pending.owns_transfer=true;
        if(!io::separate(transfer,saves))return fail("transfer and stock save separation failed");
        if(!io::write(folder,"campaign.scope",expected))return fail("campaign scope write failed");
        if(!exact_scope(folder,expected))return fail("campaign scope verification failed");
        if(!io::write(transfer,"campaign.id",dropin_local::format::id(campaign)))return fail("campaign ID write failed");
        if(dropin_local::marker(transfer)!=campaign||dropin_local::seeded(transfer))return fail("campaign ID or seed verification failed");
        auto result=Package{campaign,transfer};
        pending.committed=true;
        if(reason)*reason=nullptr;
        return result;
#else
        (void)saves;(void)world;(void)label;return {};
#endif
    }catch(...){return {};}
}
}
