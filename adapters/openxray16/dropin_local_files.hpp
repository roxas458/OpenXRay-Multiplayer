#pragma once
#include "checkpoint_file.hpp"
#include <cstdlib>
#include <optional>
#include <random>
#include <vector>
#if defined(__linux__)
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/vfs.h>
#include <unistd.h>
#endif
namespace oxrmp::dropin_local {
namespace fs=std::filesystem;
using Bytes=std::vector<std::uint8_t>;
inline bool opt_in()noexcept{
    const char* e=std::getenv("OXRMP_LOCAL_DROPIN"),*ip=std::getenv("OXRMP_ADDRESS");
    return e&&!std::strcmp(e,"1")&&ip&&!std::strcmp(ip,"127.0.0.1");
}
inline fs::path configured()noexcept{
    if(!opt_in())return {};
    try{
#ifdef _WIN32
        const auto* p=_wgetenv(L"OXRMP_LOCAL_DROPIN_DIR");
#else
        const auto* p=std::getenv("OXRMP_LOCAL_DROPIN_DIR");
#endif
        return p&&*p?fs::path(p):fs::path{};
    }catch(...){return {};}
}
namespace io {
inline bool ordinary(const fs::path& p,bool dir){
    const auto st=fs::symlink_status(p);
    if(dir?!fs::is_directory(st):!fs::is_regular_file(st))return false;
#ifdef _WIN32
    const auto attrs=GetFileAttributesW(p.c_str());
    if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&FILE_ATTRIBUTE_REPARSE_POINT))return false;
#endif
    return true;
}
inline bool safe_dir(const fs::path& p){
    if(!p.is_absolute()||p==p.root_path()||p!=p.lexically_normal())return false;
    auto q=p.root_path();
#ifdef _WIN32
    const auto r=p.root_name().wstring();
    if(r.size()!=2||r[1]!=L':'||!((r[0]>=L'A'&&r[0]<=L'Z')||(r[0]>=L'a'&&r[0]<=L'z'))||
       GetDriveTypeW(q.c_str())!=DRIVE_FIXED)return false;
#elif !defined(__linux__)
    return false; // no independent local-volume check for this platform yet
#endif
    for(const auto& part:p.relative_path()){
        if(part.empty()||part==".."||part==".")return false;
        q/=part;if(!ordinary(q,true))return false;
    }
#if defined(__linux__)
    struct statfs st{};
    if(::statfs(p.c_str(),&st))return false;
    switch(static_cast<unsigned long>(st.f_type)){
    case 0xef53:case 0x01021994:case 0x794c7630:case 0x9123683e:case 0x58465342:case 0xf2f52010:break; // ext, tmpfs, overlay, btrfs, xfs, f2fs
    default:return false;
    }
#endif
    return true;
}
inline bool private_dir(const fs::path& p){
    if(!safe_dir(p))return false;
#if defined(__linux__)
    struct stat st{};if(::stat(p.c_str(),&st)||st.st_uid!=::geteuid()||(st.st_mode&0077))return false;
#endif
    return true;
}
inline bool make_private_leaf(const fs::path& p){
    if(!safe_dir(p.parent_path())||p.filename().empty()||p.filename()=="."||p.filename()=="..")return false;
#if defined(__linux__)
    if(::mkdir(p.c_str(),0700))return false;
#else
    if(!fs::create_directory(p))return false;
#endif
    return private_dir(p);
}
inline bool separate(const fs::path& a,const fs::path& b){
    if(!safe_dir(a)||!safe_dir(b))return false;
    // equivalent respects Windows case aliases and hard-mounted directory identity.
    for(auto p=a;p!=p.root_path();p=p.parent_path())if(fs::equivalent(p,b))return false;
    for(auto p=b;p!=p.root_path();p=p.parent_path())if(fs::equivalent(p,a))return false;
    return true;
}
inline bool separate_candidate(const fs::path& candidate,const fs::path& saves){
    if(fs::exists(fs::symlink_status(candidate)))return separate(candidate,saves);
    if(!safe_dir(saves)||candidate.empty()||candidate!=candidate.lexically_normal()||candidate.filename().empty()||
       candidate.filename()=="."||candidate.filename()==".."||!safe_dir(candidate.parent_path()))return false;
    for(auto p=candidate.parent_path();p!=p.root_path();p=p.parent_path())if(fs::equivalent(p,saves))return false;
    return true;
}
// OS releases ownership if the writer dies. Never delete or break someone else's lock.
class PublishLock {
#ifdef _WIN32
    HANDLE fd_=INVALID_HANDLE_VALUE;
#elif defined(__linux__)
    int fd_=-1;
#endif
    bool ok_=false;
public:
    PublishLock(const PublishLock&)=delete;PublishLock& operator=(const PublishLock&)=delete;
    explicit PublishLock(const fs::path& dir){
        if(!private_dir(dir))return;
#ifdef _WIN32
        const auto file=dir/"publish.lock";
        if(fs::exists(fs::symlink_status(file))&&!ordinary(file,false))return;
        fd_=CreateFileW(file.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(fd_!=INVALID_HANDLE_VALUE){BY_HANDLE_FILE_INFORMATION info{};ok_=GetFileInformationByHandle(fd_,&info)&&
            !(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))&&!info.nFileSizeHigh&&!info.nFileSizeLow;}
#elif defined(__linux__)
        fd_=::open(dir.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
        ok_=fd_>=0&&::flock(fd_,LOCK_EX|LOCK_NB)==0;
#endif
    }
    ~PublishLock(){
#ifdef _WIN32
        if(fd_!=INVALID_HANDLE_VALUE)CloseHandle(fd_);
#elif defined(__linux__)
        if(fd_>=0)::close(fd_);
#endif
    }
    explicit operator bool() const noexcept{return ok_;}
};
inline std::optional<Bytes> read(const fs::path& p,std::uintmax_t cap,std::uintmax_t exact=0){
    if(!ordinary(p,false))return {};
    const auto n=fs::file_size(p);
    if(!n||n>cap||(exact&&n!=exact))return {};
    std::ifstream in(p,std::ios::binary);Bytes b(static_cast<std::size_t>(n));
    if(!in.read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(n))||
       in.peek()!=std::char_traits<char>::eof()||in.bad())return {};
    return b;
}
inline bool equal_bytes(const fs::path& p,const Bytes& data){
    if(!ordinary(p,false)||data.size()!=fs::file_size(p))return false;
    std::ifstream in(p,std::ios::binary);std::array<char,16384> buf{};
    for(std::size_t off=0;off<data.size();){
        const auto n=(std::min)(buf.size(),data.size()-off);
        if(!in.read(buf.data(),static_cast<std::streamsize>(n))||std::memcmp(data.data()+off,buf.data(),n))return false;
        off+=n;
    }
    return in.peek()==std::char_traits<char>::eof()&&!in.bad();
}
inline bool write(const fs::path& dir,const std::string& generated,const Bytes& data,bool replace=false){
    if(!private_dir(dir)||data.empty())return false;
    const auto dst=dir/generated,tmpdir=dir/(generated+".writing");
    if((!replace&&fs::exists(fs::symlink_status(dst)))||!make_private_leaf(tmpdir))return false;
    const auto temp=tmpdir/"payload";
    struct Cleanup{fs::path t,d;~Cleanup(){std::error_code e;fs::remove(t,e);fs::remove(d,e);}} cleanup{temp,tmpdir};
    std::ofstream out(temp,std::ios::binary);out.write(reinterpret_cast<const char*>(data.data()),static_cast<std::streamsize>(data.size()));
    out.close();if(!out)return false;
    // Stream the comparison, never allocate a second 128 MiB guest image.
    if(!equal_bytes(temp,data))return false;
#if defined(_WIN32)
    return MoveFileExW(temp.c_str(),dst.c_str(),MOVEFILE_WRITE_THROUGH|(replace?MOVEFILE_REPLACE_EXISTING:0))!=0;
#else
    if(replace)fs::rename(temp,dst);else fs::create_hard_link(temp,dst);
    return true;
#endif
}
inline void put(Bytes& b,std::uint64_t x,unsigned n){while(n--){b.push_back(static_cast<std::uint8_t>(x));x>>=8;}}
inline std::uint64_t get(const Bytes& b,std::size_t& pos,unsigned n){std::uint64_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint64_t(b[pos++])<<(8*i);return v;}
}
}
