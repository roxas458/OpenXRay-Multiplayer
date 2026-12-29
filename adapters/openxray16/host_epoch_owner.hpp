#pragma once
#include "remote_common_archive.hpp"
#include <thread>
#include <memory>
#include <string_view>

namespace oxrmp::host_epoch {
// A numeric epoch is replay ordering, never a game/session admission. Only
// the existing owner-private native campaign namespace may reserve one.
// This separate lock is held for the actual host's native transport lifetime;
// it never holds the transfer writer/reclaimer lock across gameplay.
namespace fs=std::filesystem;
namespace io=dropin_local::io;
using dropin_local::Bytes;
inline constexpr std::size_t record_limit=4096,record_bytes=96;
inline constexpr std::uint64_t last_epoch=UINT64_MAX-1024; // leave native teardown increments representable
struct Scope{
    fs::path transfer;
    personal::Guid campaign{};
    party_profile::World world{};
    std::string manifest;
};
inline bool same(const Scope& a,const Scope& b)noexcept{
    return a.transfer==b.transfer&&a.campaign==b.campaign&&a.world==b.world&&a.manifest==b.manifest;
}
inline bool valid(const Scope& s)noexcept{
    try{
        const auto label=s.manifest.rfind(':');
        return s.campaign!=personal::Guid{}&&s.world.valid()&&label!=std::string::npos&&
            party_profile::manifest(s.world,s.manifest.substr(label+1))==s.manifest&&dropin_local::seeded(s.transfer)&&
            dropin_local::marker(s.transfer)==s.campaign&&remote_checkpoint::cache_detail::private_directory(s.transfer,true)&&
            remote_checkpoint::cache_detail::private_directory(s.transfer.parent_path(),true);
    }catch(...){return false;}
}
inline std::optional<fs::path> directory(const Scope& s){
    if(!valid(s))return {};
    const auto root=s.transfer.parent_path()/"host-epochs-v1";
    namespace cache=remote_checkpoint::cache_detail;
    if(!fs::exists(fs::symlink_status(root))&&!cache::make_private_directory(root))return {};
    return cache::private_directory(root,true)?std::optional<fs::path>(root):std::nullopt;
}
inline std::string name(std::uint64_t epoch){return epoch&&epoch<last_epoch?"epoch-"+std::to_string(epoch)+".bin":std::string{};}
inline std::optional<std::uint64_t> leaf(std::string_view text){
    if(text.size()<11||text.size()>30||text.substr(0,6)!="epoch-"||text.substr(text.size()-4)!=".bin")return {};
    const auto digits=text.substr(6,text.size()-10);if(digits.empty()||digits.front()=='0')return {};
    std::uint64_t value=0;for(auto c:digits){if(c<'0'||c>'9'||value>(UINT64_MAX-unsigned(c-'0'))/10)return {};value=value*10+unsigned(c-'0');}
    return !name(value).empty()&&name(value)==text?std::optional<std::uint64_t>(value):std::nullopt;
}
inline Bytes encode(const Scope& s,std::uint64_t epoch){
    if(name(epoch).empty()||s.campaign==personal::Guid{}||!s.world.valid()||s.manifest.empty())return {};
    const auto digest=checkpoint_digest::sha256(s.manifest.data(),s.manifest.size());if(!checkpoint_digest::valid(digest))return {};
    Bytes out{'O','X','H','E',1,0,0,0};
    for(auto id:{s.campaign,s.world.spawn,s.world.graph})for(auto v:id)io::put(out,v,8);
    io::put(out,epoch,8);out.insert(out.end(),digest.begin(),digest.end());return out;
}
inline bool source(const Scope& s,const dropin_local::Manifest& m)noexcept{
    return m.campaign==s.campaign&&m.world==s.world&&m.target.manifest==s.manifest&&m.base.epoch&&m.base.epoch<last_epoch;
}
// Flush the completed single-link immutable record itself, independently
// of the atomic no-clobber rename performed by the existing local writer.
// No epoch is issued until this succeeds and its exact bytes read back.
inline bool flush_record(const fs::path& file,std::size_t size)noexcept{
    try{
        if(!dropin_local::detail::single_cache_file(file)||fs::file_size(file)!=size)return false;
#ifdef _WIN32
        const auto fd=CreateFileW(file.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_WRITE_THROUGH,nullptr);
        if(fd==INVALID_HANDLE_VALUE)return false;
        struct Close{HANDLE fd;~Close(){CloseHandle(fd);}}close{fd};BY_HANDLE_FILE_INFORMATION info{};
        return GetFileInformationByHandle(fd,&info)&&info.nNumberOfLinks==1&&!(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))&&
            !info.nFileSizeHigh&&info.nFileSizeLow==size&&FlushFileBuffers(fd);
#elif defined(__linux__)
        const int fd=::open(file.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC);if(fd<0)return false;
        struct Close{int fd;~Close(){::close(fd);}}close{fd};struct stat st{};
        if(::fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_nlink!=1||st.st_uid!=::geteuid()||st.st_size!=static_cast<off_t>(size)||::fsync(fd))return false;
        const int dir=::open(file.parent_path().c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(dir<0)return false;
        Close close_dir{dir};return ::fsync(dir)==0;
#else
        return false;
#endif
    }catch(...){return false;}
}
class Owner final{
    Scope scope_;
    fs::path root_;
    const std::thread::id thread_=std::this_thread::get_id();
    std::unique_ptr<io::CacheUseLock> exclusive_;
    std::uint64_t floor_{},issued_{};
    std::size_t count_{};bool verified_history_{};
    Owner(Scope scope,fs::path root,std::unique_ptr<io::CacheUseLock> lock):scope_(std::move(scope)),root_(std::move(root)),exclusive_(std::move(lock)){}
    // Migration: actual verified current published candidate plus all exact
    // available export pairs and compact historical writer receipts. An
    // incomplete/missing old cache pair cannot be served as a game source;
    // only its canonical valid known metadata contributes a conservative
    // numeric floor. Unknown records or inaccessible scope fail closed.
    std::optional<std::uint64_t> prior_floor(){
        std::uint64_t floor=0;const auto& dir=scope_.transfer;
        const io::CacheUseLock cache(dir,false);if(!cache)return {};
        if(fs::exists(fs::symlink_status(dir/"candidate.bin"))){
            const auto m=dropin_local::detail::discover_unlocked(dir);
            if(!m||!source(scope_,*m)||!dropin_local::detail::verify_cache_image(dir/(m->slot+".scop"),*m))return {};
            floor=m->base.epoch;verified_history_=true;
        }
        unsigned visited=0,labels=0;
        for(const auto& item:fs::directory_iterator(dir)){
            // Immutable staging remnants are neither baselines nor epoch evidence.
            // Count them against the writer's directory budget, not the label budget.
            if(++visited>dropin_local::max_cache_entries)return {};
            if(item.path().extension()!=".baseline"||!dropin_local::owned_stem(item.path().stem().string()))continue;
            if(++labels>dropin_local::max_exports||!dropin_local::detail::single_cache_file(item.path()))return {};
            const auto raw=io::read(item.path(),dropin_local::format::max_bytes);const auto m=raw?dropin_local::format::decode(*raw):std::nullopt;
            if(!m||!source(scope_,*m)||m->slot!=item.path().stem().string())return {};
            floor=(std::max)(floor,m->base.epoch); // even a coherent unpublished prefix only advances ordering
        }
        const auto archive=dir.parent_path()/"common-save-receipts-v1";
        if(fs::exists(fs::symlink_status(archive))){
            const auto actual=remote_common_archive::directory(dir,false);if(!actual||*actual!=archive)return {};
            visited=0;
            for(const auto& item:fs::directory_iterator(archive)){
                if(++visited>remote_common_archive::receipt_limit+64)return {};
                const auto leaf=item.path().filename().string();if(!remote_common_archive::receipt_name(leaf))continue;
                if(!dropin_local::detail::single_cache_file(item.path()))return {};
                const auto raw=io::read(item.path(),remote_common_archive::max_receipt_bytes);const auto m=raw?remote_common_archive::decode(*raw):std::nullopt;
                if(!m||!source(scope_,m->package)||remote_common_archive::name(m->image)!=leaf)return {};
                floor=(std::max)(floor,m->package.base.epoch);verified_history_=true;
            }
        }
        return floor;
    }
    std::optional<std::uint64_t> recorded_floor(){
        std::uint64_t floor=0;
        for(const auto& item:fs::directory_iterator(root_)){
            auto filename=item.path().filename().string();
            if(filename=="cache-use.lock")continue; // the actual held exclusive lock
            bool interrupted=false;constexpr std::string_view suffix=".writing";
            if(filename.size()>suffix.size()&&std::string_view(filename).substr(filename.size()-suffix.size())==suffix){filename.resize(filename.size()-suffix.size());interrupted=true;}
            const auto epoch=leaf(filename);if(!epoch||++count_>record_limit)return {};
            if(interrupted){
                // No successful issuance can precede publication/readback.
                // Never delete a crashed writer's temporary data or reuse
                // its generated name; merely skip that numeric edition.
                if(!io::private_dir(item.path()))return {};
            }else{
                const auto expected=encode(scope_,*epoch);
                if(expected.size()!=record_bytes||!dropin_local::detail::single_cache_file(item.path()))return {};
                const auto bytes=io::read(item.path(),record_bytes,record_bytes);if(!bytes||*bytes!=expected)return {};
                verified_history_=true;
            }
            floor=(std::max)(floor,*epoch);
        }
        return floor;
    }
    bool issue(std::uint64_t epoch){
        if(!current_scope(scope_)||!valid(scope_)||!remote_checkpoint::cache_detail::private_directory(root_,true)||
           epoch<=floor_||epoch>=last_epoch||count_>=record_limit)return false;
        const auto name=host_epoch::name(epoch);const auto record=encode(scope_,epoch);
        if(name.empty()||record.size()!=record_bytes)return false;
        // Never overwrite/reuse an epoch after even an uncertain attempt.
        floor_=epoch;++count_;
        if(!io::write(root_,name,record)||!flush_record(root_/name,record.size()))return false;
        const auto actual=io::read(root_/name,record_bytes,record_bytes);
        if(!actual||*actual!=record||!dropin_local::detail::single_cache_file(root_/name))return false;
        issued_=epoch;verified_history_=true;return true;
    }
public:
    Owner(const Owner&)=delete;Owner& operator=(const Owner&)=delete;
    static std::unique_ptr<Owner> acquire(Scope scope)noexcept{
        try{
            const auto root=directory(scope);if(!root)return {};
            auto lock=std::make_unique<io::CacheUseLock>(*root,true);if(!*lock)return {};
            auto out=std::unique_ptr<Owner>(new Owner(std::move(scope),*root,std::move(lock)));
            const auto prior=out->prior_floor(),recorded=out->recorded_floor();if(!prior||!recorded)return {};
            out->floor_=(std::max)(*prior,*recorded);return out;
        }catch(...){return {};}
    }
    bool current_scope(const Scope& s)const noexcept{return thread_==std::this_thread::get_id()&&exclusive_&&bool(*exclusive_)&&same(scope_,s);}
    bool current(const Scope& s,std::uint64_t epoch)const noexcept{return epoch&&epoch==issued_&&current_scope(s);}
    const Scope& scope()const noexcept{return scope_;}
    std::uint64_t issued()const noexcept{return issued_;}
    bool has_history()const noexcept{return verified_history_;}
    bool issue_initial(std::uint64_t actual_epoch)noexcept{
        try{return !floor_&&!count_&&!issued_&&issue(actual_epoch);}catch(...){return false;}
    }
    std::optional<std::uint64_t> reserve(std::uint64_t current_epoch)noexcept{
        try{if(!verified_history_)return {};const auto floor=(std::max)(floor_,current_epoch);if(floor>=last_epoch-1)return {};
            const auto next=floor+1;return issue(next)?std::optional<std::uint64_t>(next):std::nullopt;
        }catch(...){return {};}
    }
};
}
