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
// The engine creates $game_saves$ only when it first writes a file into it. A
// fresh installation has no such folder, while the co-op gates need it before
// that first write, and a joining guest may never have saved at all. Create
// only this one missing leaf of the local game's own save path below an already
// safe parent, then apply the ordinary proof to whatever is there.
inline bool ensure_save_dir(const fs::path& p){
    std::error_code ec;
    if(fs::symlink_status(p,ec).type()==fs::file_type::not_found&&safe_dir(p.parent_path()))
        fs::create_directory(p,ec);
    return safe_dir(p);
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
    fs::path directory_;
public:
    PublishLock(const PublishLock&)=delete;PublishLock& operator=(const PublishLock&)=delete;
    explicit PublishLock(const fs::path& dir):directory_(dir){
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
    bool owns(const fs::path& dir)const noexcept{return ok_&&directory_==dir;}
};
// A separate OS-owned reader/reclaimer lock. Ordinary publication may
// still proceed while a guest verifies an image; only destructive cache
// retention requires exclusive ownership. A killed process releases it.
// The caller must already have verified this is the seeded transfer folder.
class CacheUseLock {
#ifdef _WIN32
    HANDLE fd_=INVALID_HANDLE_VALUE;
    OVERLAPPED range_{};
#elif defined(__linux__)
    int fd_=-1;
#endif
    bool ok_=false;
public:
    CacheUseLock(const CacheUseLock&)=delete;CacheUseLock& operator=(const CacheUseLock&)=delete;
    CacheUseLock(const fs::path& dir,bool exclusive){
        if(!private_dir(dir))return;
        const auto file=dir/"cache-use.lock";
        if(fs::exists(fs::symlink_status(file))&&(!ordinary(file,false)||fs::hard_link_count(file)!=1))return;
#ifdef _WIN32
        fd_=CreateFileW(file.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
            nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(fd_==INVALID_HANDLE_VALUE)return;
        BY_HANDLE_FILE_INFORMATION info{};
        if(!GetFileInformationByHandle(fd_,&info)||info.nNumberOfLinks!=1||info.nFileSizeHigh||info.nFileSizeLow||
           (info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)))return;
        ok_=LockFileEx(fd_,LOCKFILE_FAIL_IMMEDIATELY|(exclusive?LOCKFILE_EXCLUSIVE_LOCK:0),0,1,0,&range_)!=0;
#elif defined(__linux__)
        fd_=::open(file.c_str(),O_CREAT|O_RDWR|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK,0600);
        if(fd_<0)return;
        struct stat st{};
        if(::fstat(fd_,&st)||!S_ISREG(st.st_mode)||st.st_nlink!=1||st.st_size||st.st_uid!=::geteuid())return;
        ok_=::flock(fd_,(exclusive?LOCK_EX:LOCK_SH)|LOCK_NB)==0;
#else
        (void)exclusive;
#endif
    }
    ~CacheUseLock(){
#ifdef _WIN32
        if(fd_!=INVALID_HANDLE_VALUE){if(ok_)UnlockFileEx(fd_,0,1,0,&range_);CloseHandle(fd_);}
#elif defined(__linux__)
        if(fd_>=0)::close(fd_);
#endif
    }
    explicit operator bool()const noexcept{return ok_;}
};
// Remove only the exact, single-link, generated file whose bytes were
// just independently verified. Windows deletes the opened object itself;
// on POSIX the private-directory cooperating cache lock plus final inode
// proof prevents stale pathname removal. Never follow a symlink.
inline bool remove_cache_file(const fs::path& file,std::uintmax_t size,std::uint64_t receipt){
    if(!size||!receipt||!ordinary(file,false)||fs::hard_link_count(file)!=1)return false;
    std::array<char,16384> buf{};
    std::uint64_t hash=14695981039346656037ull;
#ifdef _WIN32
    HANDLE fd=CreateFileW(file.c_str(),GENERIC_READ|DELETE,0,nullptr,OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(fd==INVALID_HANDLE_VALUE)return false;
    struct Close {HANDLE h;~Close(){CloseHandle(h);}} close{fd};
    BY_HANDLE_FILE_INFORMATION info{};
    if(!GetFileInformationByHandle(fd,&info)||info.nNumberOfLinks!=1||
       (info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))||
       ((std::uint64_t(info.nFileSizeHigh)<<32)|info.nFileSizeLow)!=size)return false;
    for(auto left=size;left;){
        const auto n=static_cast<DWORD>((std::min)(left,std::uintmax_t(buf.size())));DWORD got=0;
        if(!ReadFile(fd,buf.data(),n,&got,nullptr)||got!=n)return false;
        hash=checkpoint_file::fingerprint(buf.data(),got,hash);left-=got;
    }
    if(hash!=receipt)return false;
    FILE_DISPOSITION_INFO dispose{};dispose.DeleteFile=TRUE;
    return SetFileInformationByHandle(fd,FileDispositionInfo,&dispose,sizeof(dispose))!=0;
#elif defined(__linux__)
    const int fd=::open(file.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
    if(fd<0)return false;
    struct Close {int fd;~Close(){::close(fd);}} close{fd};
    struct stat original{};
    if(::fstat(fd,&original)||!S_ISREG(original.st_mode)||original.st_nlink!=1||original.st_uid!=::geteuid()||
       original.st_size<0||std::uintmax_t(original.st_size)!=size||::flock(fd,LOCK_EX|LOCK_NB))return false;
    for(auto left=size;left;){
        const auto n=static_cast<std::size_t>((std::min)(left,std::uintmax_t(buf.size())));
        const auto got=::read(fd,buf.data(),n);if(got<=0)return false;
        hash=checkpoint_file::fingerprint(buf.data(),static_cast<std::size_t>(got),hash);left-=static_cast<std::size_t>(got);
    }
    struct stat now{},path{};
    if(hash!=receipt||::fstat(fd,&now)||::lstat(file.c_str(),&path)||!S_ISREG(path.st_mode)||
       original.st_dev!=now.st_dev||original.st_ino!=now.st_ino||now.st_dev!=path.st_dev||now.st_ino!=path.st_ino||
       now.st_nlink!=1||path.st_nlink!=1||now.st_size!=original.st_size||path.st_size!=original.st_size)return false;
    return ::unlink(file.c_str())==0;
#else
    return false;
#endif
}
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
inline bool write_staged(const fs::path& dir,const std::string& generated,const fs::path& tmpdir,const Bytes& data,bool replace,
        bool (*create_leaf)(const fs::path&)=make_private_leaf){
    if(!private_dir(dir)||data.empty()||tmpdir.parent_path()!=dir)return false;
    const auto dst=dir/generated;
    if((!replace&&fs::exists(fs::symlink_status(dst)))||!create_leaf||!create_leaf(tmpdir))return false;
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
// Immutable publications retain the original one-shot staging basename.
inline bool write(const fs::path& dir,const std::string& generated,const Bytes& data,bool replace=false){
    return write_staged(dir,generated,dir/(generated+".writing"),data,replace);
}
// A previous process may have crashed after creating a stage but before
// publishing a transfer record. Its bytes do not establish an export or
// valid candidate and are never read, deleted or promoted here.
inline std::optional<std::uintmax_t> interrupted_stage_bytes(const fs::path& stage,std::uintmax_t cap){
    if(!private_dir(stage))return {};
    unsigned entries{};std::uintmax_t size=0;
    for(const auto& item:fs::directory_iterator(stage)){
        if(++entries>1||item.path().filename()!="payload"||!ordinary(item.path(),false)||
           fs::hard_link_count(item.path())!=1)return {};
        size=item.file_size();
        if(size>cap)return {};
    }
    return size;
}
inline bool interrupted_candidate_stage(const fs::path& stage,std::size_t cap){
    return interrupted_stage_bytes(stage,cap).has_value();
}
inline bool write_candidate(const fs::path& dir,const Bytes& data,bool replace,const PublishLock& locked,std::size_t cap){
    if(!locked.owns(dir)||!private_dir(dir)||data.empty()||data.size()>cap)return false;
    // At most 16 precise names, under the same actual owner lock. Preserve
    // older interrupted ordinary stages without requiring user intervention
    // after a single crash. Unknown/unsafe entries and exhausted space fail.
    for(unsigned attempt=0;attempt<16;++attempt){
        std::string leaf="candidate.bin.writing";
        if(attempt)leaf+="."+std::to_string(attempt);
        const auto stage=dir/leaf;
        std::error_code ec;
        const auto status=fs::symlink_status(stage,ec);
        if(status.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory))
            return write_staged(dir,"candidate.bin",stage,data,replace);
        if(ec||!interrupted_candidate_stage(stage,cap))return false;
    }
    return false;
}
inline void put(Bytes& b,std::uint64_t x,unsigned n){while(n--){b.push_back(static_cast<std::uint8_t>(x));x>>=8;}}
inline std::uint64_t get(const Bytes& b,std::size_t& pos,unsigned n){std::uint64_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint64_t(b[pos++])<<(8*i);return v;}
}
}
