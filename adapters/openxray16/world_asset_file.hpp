#pragma once
#include "world_asset_guid.hpp"
#include "dropin_local_files.hpp"
// Error-returning reads scoped to an existing local file handle. No stock
// decompressor, script loader, paths supplied by the host, or writable handles.
namespace oxrmp::world_asset {
namespace fs=std::filesystem;
class File {
#ifdef _WIN32
    HANDLE fd_=INVALID_HANDLE_VALUE;
    BY_HANDLE_FILE_INFORMATION initial_{};
    bool stat(BY_HANDLE_FILE_INFORMATION& x)const{return fd_!=INVALID_HANDLE_VALUE&&GetFileType(fd_)==FILE_TYPE_DISK&&GetFileInformationByHandle(fd_,&x)&&!(x.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY));}
    static bool identical(const BY_HANDLE_FILE_INFORMATION& a,const BY_HANDLE_FILE_INFORMATION& b)noexcept{return
        a.dwVolumeSerialNumber==b.dwVolumeSerialNumber&&a.nFileIndexHigh==b.nFileIndexHigh&&a.nFileIndexLow==b.nFileIndexLow&&
        a.nFileSizeHigh==b.nFileSizeHigh&&a.nFileSizeLow==b.nFileSizeLow&&CompareFileTime(&a.ftLastWriteTime,&b.ftLastWriteTime)==0;}
#elif defined(__linux__)
    int fd_=-1;struct stat initial_{};
    bool stat(struct stat& x)const{return fd_>=0&&!::fstat(fd_,&x)&&S_ISREG(x.st_mode)&&x.st_size>=0;}
    static bool identical(const struct stat& a,const struct stat& b)noexcept{return a.st_dev==b.st_dev&&a.st_ino==b.st_ino&&a.st_size==b.st_size&&
        a.st_mtim.tv_sec==b.st_mtim.tv_sec&&a.st_mtim.tv_nsec==b.st_mtim.tv_nsec&&
        a.st_ctim.tv_sec==b.st_ctim.tv_sec&&a.st_ctim.tv_nsec==b.st_ctim.tv_nsec;}
#endif
public:
    File()=default; File(const File&)=delete;File& operator=(const File&)=delete;
    ~File(){
#ifdef _WIN32
        if(fd_!=INVALID_HANDLE_VALUE)CloseHandle(fd_);
#elif defined(__linux__)
        if(fd_>=0)::close(fd_);
#endif
    }
    bool open(const fs::path& path){
        if(!path.is_absolute()||path!=path.lexically_normal()||!dropin_local::io::safe_dir(path.parent_path())||
           !dropin_local::io::ordinary(path,false))return false;
#ifdef _WIN32
        // Disallow concurrent write/delete access, including previously open writers.
        fd_=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        return stat(initial_);
#elif defined(__linux__)
        fd_=::open(path.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);
        struct statfs v{};if(!stat(initial_)||::fstatfs(fd_,&v))return false;
        switch(static_cast<unsigned long>(v.f_type)){
        case 0xef53:case 0x01021994:case 0x794c7630:case 0x9123683e:case 0x58465342:case 0xf2f52010:return true;
        default:return false;
        }
#else
        return false;
#endif
    }
#ifdef _WIN32
    bool same_open_archive(HANDLE stock)const{BY_HANDLE_FILE_INFORMATION a{};return stock&&stock!=INVALID_HANDLE_VALUE&&GetFileInformationByHandle(stock,&a)&&identical(a,initial_);}
    std::uint64_t length()const{return (std::uint64_t(initial_.nFileSizeHigh)<<32u)|initial_.nFileSizeLow;}
    bool stable()const{BY_HANDLE_FILE_INFORMATION a{};return stat(a)&&identical(a,initial_);}
#elif defined(__linux__)
    bool same_open_archive(int stock)const{struct stat a{};return stock>0&&!::fstat(stock,&a)&&identical(a,initial_);}
    std::uint64_t length()const{return static_cast<std::uint64_t>(initial_.st_size);}
    bool stable()const{struct stat a{};return stat(a)&&identical(a,initial_);}
#else
    template<class T>bool same_open_archive(T)const{return false;}std::uint64_t length()const{return 0;}bool stable()const{return false;}
#endif
    bool same_file(const File& other)const{
#if defined(_WIN32) || defined(__linux__)
        return identical(initial_,other.initial_);
#else
        (void)other;return false;
#endif
    }
    bool at(std::uint64_t off,void* out,std::size_t n)const{
        if(!out||!n||n>1024u*1024u||off>length()||n>length()-off)return false;
#ifdef _WIN32
        LARGE_INTEGER pos{};pos.QuadPart=static_cast<LONGLONG>(off);DWORD got=0;
        return SetFilePointerEx(fd_,pos,nullptr,FILE_BEGIN)&&ReadFile(fd_,out,static_cast<DWORD>(n),&got,nullptr)&&got==n;
#elif defined(__linux__)
        return ::pread(fd_,out,n,static_cast<off_t>(off))==static_cast<ssize_t>(n);
#else
        return false;
#endif
    }
};
}
