#pragma once
#include "checkpoint_file.hpp"
#include "oxrmp/checkpoint_size.hpp"
#include "dropin_local_files.hpp"
#include "stock_save_request.hpp"
#include <optional>
#include <random>

namespace oxrmp::stock_save_file {
// ONLY the actual local menu-host stock writer's VFS-resolved .scop file.
// No network path or imported checkpoint. Failed staging/verification must
// never truncate the previous named save.
namespace fs=std::filesystem;
namespace io=dropin_local::io;
struct TargetStamp {
    bool exists{};
    std::uintmax_t size{};
    fs::file_time_type changed{};
};
inline bool operator==(const TargetStamp& a,const TargetStamp& b)noexcept{
    return a.exists==b.exists&&(!a.exists||(a.size==b.size&&a.changed==b.changed));
}
inline std::optional<TargetStamp> target_stamp(const fs::path& target){
    std::error_code ec;
    const auto status=fs::symlink_status(target,ec);
    if(status.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory))return TargetStamp{};
    if(ec||!fs::is_regular_file(status)||!io::ordinary(target,false)||fs::hard_link_count(target)!=1)return {};
    return TargetStamp{true,fs::file_size(target),fs::last_write_time(target)};
}
inline bool sync_staged(const fs::path& payload){
#if defined(_WIN32)
    HANDLE file=CreateFileW(payload.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    BY_HANDLE_FILE_INFORMATION info{};
    const bool ok=GetFileInformationByHandle(file,&info)&&info.nNumberOfLinks==1&&
        !(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))&&FlushFileBuffers(file);
    CloseHandle(file);return ok;
#elif defined(__linux__)
    const int file=::open(payload.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
    if(file<0)return false;
    struct stat s{};const bool ok=!::fstat(file,&s)&&S_ISREG(s.st_mode)&&s.st_nlink==1&&!::fsync(file);
    ::close(file);return ok;
#else
    (void)payload;return false;
#endif
}
inline bool publish(const fs::path& target,const checkpoint_file::Header& header,const void* compressed,std::size_t n)noexcept{
    try{
        const auto dir=target.parent_path();
        const auto basename=target.stem().u8string();
        const std::string_view basename_bytes(reinterpret_cast<const char*>(basename.data()),basename.size());
        if(!compressed||!n||n>checkpoint_size::compressed_max||header[0]!=UINT32_MAX||header[1]!=7||!header[2]||
           header[2]>512u*1024u*1024u||target!=target.lexically_normal()||target.extension()!=".scop"||
           !stock_save_request::valid_slot(basename_bytes)||!io::safe_dir(dir))return false;
#if defined(_WIN32)
        // Serialize cooperating stock writers across processes, including
        // differently spelled paths to the same directory.
        const auto lock_path=dir/L"oxrmp-stock-writer.lock";
        HANDLE lock=CreateFileW(lock_path.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,
            OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(lock==INVALID_HANDLE_VALUE)return false;
        struct WriterLock{HANDLE h;~WriterLock(){CloseHandle(h);}} writer_lock{lock};
        BY_HANDLE_FILE_INFORMATION lock_info{};
        if(!GetFileInformationByHandle(lock,&lock_info)||lock_info.nNumberOfLinks!=1||
           (lock_info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)))return false;
#endif
        const auto before=target_stamp(target);
        if(!before||fs::space(dir).available<n+sizeof(header))return false;
        // An exclusive, unrelated staging basename: never borrow/remove
        // a prior process's interrupted stage or replace another save.
        std::random_device random;
        fs::path stage;
        for(unsigned attempt=0;attempt<4;++attempt){
            const auto nonce=(std::uint64_t(random())<<32)^std::uint64_t(random());
            if(!nonce)continue;
            const auto candidate=dir/("oxrmp-stock-writing-"+std::to_string(nonce));
            if(io::make_private_leaf(candidate)){stage=candidate;break;}
        }
        if(stage.empty())return false;
        const auto payload=stage/"payload";
        struct Clean{fs::path p,d;~Clean(){std::error_code e;fs::remove(p,e);fs::remove(d,e);}} clean{payload,stage};
        std::ofstream out(payload,std::ios::binary);
        out.write(reinterpret_cast<const char*>(header.data()),sizeof(header));
        out.write(static_cast<const char*>(compressed),static_cast<std::streamsize>(n));
        out.flush();out.close();
        if(!out||!io::ordinary(payload,false)||fs::hard_link_count(payload)!=1||
           !checkpoint_file::verify(payload,header,compressed,n)||!sync_staged(payload))return false;
        // If another local writer changed/created the target while staging,
        // refuse to overwrite that new state. No prior data is opened for
        // write. The replacement itself stays on this volume.
        const auto current=target_stamp(target);
        if(!io::safe_dir(dir)||!current||!(*current==*before))return false;
#if defined(_WIN32)
        if(!MoveFileExW(payload.c_str(),target.c_str(),MOVEFILE_WRITE_THROUGH|(before->exists?MOVEFILE_REPLACE_EXISTING:0)))return false;
#elif defined(__linux__)
        if(before->exists)fs::rename(payload,target);else{
            std::error_code error;fs::create_hard_link(payload,target,error);if(error)return false;
            if(!fs::remove(payload,error)||error)return false;
        }
#else
        return false;
#endif
        // Do not announce a common save if a subsequent readback fails.
        // Never attempt an unsafe rollback over an externally changed file.
        return io::ordinary(target,false)&&fs::hard_link_count(target)==1&&checkpoint_file::verify(target,header,compressed,n);
    }catch(...){return false;}
}
}
