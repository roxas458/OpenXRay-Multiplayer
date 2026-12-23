#include "oxrmp/personal_profile_store.hpp"
#include <fstream>
#include <limits>
#include <system_error>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace oxrmp::personal {
namespace fs=std::filesystem;
namespace {
constexpr char folder[]="oxrmp-personal-v1";
constexpr std::size_t profile_cap=64;
std::string digits(const Guid& id){
    std::string s;constexpr char d[]="0123456789abcdef";
    for(auto word:id)for(int n=60;n>=0;n-=4)s+=d[(word>>n)&15];
    return s;
}
bool plain(const fs::path& p,bool directory){
    const auto st=fs::symlink_status(p);
    if(directory?!fs::is_directory(st):!fs::is_regular_file(st))return false;
#if defined(_WIN32)
    const auto flags=GetFileAttributesW(p.c_str());
    if(flags==INVALID_FILE_ATTRIBUTES||(flags&FILE_ATTRIBUTE_REPARSE_POINT))return false;
#endif
    return directory||fs::hard_link_count(p)==1;
}
// Serialize the existence test, CAS and atomic publish across processes.
// OS releases the lock on exit/crash; the empty lock file is NOT a stale lock.
class Guard {
#if defined(_WIN32)
    HANDLE h_=INVALID_HANDLE_VALUE;
#else
    int fd_=-1;
#endif
public:
    explicit Guard(const fs::path& file){
#if defined(_WIN32)
        h_=CreateFileW(file.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(h_!=INVALID_HANDLE_VALUE){
            BY_HANDLE_FILE_INFORMATION info{};
            if(!GetFileInformationByHandle(h_,&info)||info.nNumberOfLinks!=1||
                (info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))){
                CloseHandle(h_);h_=INVALID_HANDLE_VALUE;
            }
        }
#else
        fd_=::open(file.c_str(),O_CREAT|O_RDWR|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK,0600);
        if(fd_>=0){
            struct stat st{};
            if(::fstat(fd_,&st)<0||!S_ISREG(st.st_mode)||st.st_nlink!=1||::flock(fd_,LOCK_EX|LOCK_NB)!=0){
                ::close(fd_);fd_=-1;
            }
        }
#endif
    }
    Guard(const Guard&)=delete;
    Guard& operator=(const Guard&)=delete;
    explicit operator bool() const {
#if defined(_WIN32)
        return h_!=INVALID_HANDLE_VALUE;
#else
        return fd_>=0;
#endif
    }
    ~Guard(){
#if defined(_WIN32)
        if(h_!=INVALID_HANDLE_VALUE)CloseHandle(h_);
#else
        if(fd_>=0)::close(fd_);
#endif
    }
};
std::optional<Record> read(const fs::path& file,const Binding& key){
    if(!plain(file,false))return {};
    const auto n=fs::file_size(file);if(n<fixed_bytes||n>max_bytes)return {};
    Bytes b(static_cast<std::size_t>(n));std::ifstream in(file,std::ios::binary);
    if(!in.read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(b.size()))||
       in.peek()!=std::char_traits<char>::eof()||in.bad())return {};
    return decode(key,b);
}
// Only the process holding Guard may use this fixed temp file. After a crash
// during writing, a subsequent holder may discard an ordinary incomplete temp.
bool publish(const fs::path& final,const Binding& key,const Record& rec){
    const auto bytes=encode(key,rec);if(bytes.empty())return false;
    const auto stage=final.parent_path()/"profile.pending";
    if(fs::exists(fs::symlink_status(stage))&&(!plain(stage,false)||!fs::remove(stage)))return false;
    struct Cleanup{const fs::path& p;~Cleanup(){std::error_code e;fs::remove(p,e);}} cleanup{stage};
    std::ofstream out(stage,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));out.flush();out.close();
    if(!out)return false;
    const auto reread=read(stage,key);
    if(!reread||reread->revision!=rec.revision||!(reread->state==rec.state))return false;
#if defined(_WIN32)
    return MoveFileExW(stage.c_str(),final.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
    const int fd=::open(stage.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
    if(fd<0)return false;
    const bool flushed=::fsync(fd)==0;::close(fd);if(!flushed)return false;
    fs::rename(stage,final);
    const int dir=::open(final.parent_path().c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if(dir<0)return false;
    const bool committed=::fsync(dir)==0;::close(dir);return committed;
#endif
}
}
fs::path Store::file_for(const Binding& key) const{
    return root_/folder/(digits(key.campaign())+"_"+digits(key.player())+".oprf");
}
Result Store::access(const Binding& key,Arrival visit,const State* next,std::uint32_t expected) const noexcept {
    try{
        if((next&&(!expected||!valid(*next)))||(visit!=Arrival::first&&visit!=Arrival::returning))return {Status::invalid};
        if(!root_.is_absolute()||!plain(root_,true))return {Status::unavailable};
        const auto final=file_for(key),dir=final.parent_path();
        fs::create_directory(dir);
        if(!plain(dir,true))return {Status::unavailable};
        Guard lock(dir/"store.lock");if(!lock)return {Status::unavailable};
        if(fs::exists(fs::symlink_status(final))){
            auto old=read(final,key);if(!old)return {Status::unreadable};
            if(!next)return {Status::restored,std::move(old)};
            if(old->revision!=expected||expected==(std::numeric_limits<std::uint32_t>::max)())return {Status::conflict};
            Record rec{expected+1,*next};
            return publish(final,key,rec)?Result{Status::updated,std::move(rec)}:Result{Status::unavailable};
        }
        if(visit!=Arrival::first||next)return {Status::missing};
        std::size_t files=0,entries=0;
        for(const auto& entry:fs::directory_iterator(dir)){
            if(++entries>profile_cap+2)return {Status::full};
            if(entry.path().extension()==".oprf"&&++files>=profile_cap)return {Status::full};
        }
        Record rec{1,starter()};
        return publish(final,key,rec)?Result{Status::created,std::move(rec)}:Result{Status::unavailable};
    }catch(...){return {Status::unavailable};}
}
}
