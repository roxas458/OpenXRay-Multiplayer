#pragma once
#include "dropin_local_files.hpp"
#if defined(_WIN32)
#include <aclapi.h>
#include <shlobj.h>
#include <knownfolders.h>
#if defined(_MSC_VER)
#pragma comment(lib,"Advapi32.lib")
#pragma comment(lib,"Shell32.lib")
#pragma comment(lib,"Ole32.lib")
#pragma comment(lib,"Uuid.lib")
#endif
#endif

// Local private cache identity only. No path, ACL or ownership information
// comes from the authenticated remote offer. Refuse existing foreign or
// broadly shared directories rather than rewriting their permissions.
namespace oxrmp::remote_checkpoint {
namespace fs=std::filesystem;
namespace io=dropin_local::io;
namespace cache_detail {
#if defined(_WIN32)
class CurrentUser final{
    HANDLE token_=nullptr;std::vector<std::uint8_t> data_;
public:
    CurrentUser(){
        if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token_))return;
        DWORD n=0;if(GetTokenInformation(token_,TokenUser,nullptr,0,&n)||GetLastError()!=ERROR_INSUFFICIENT_BUFFER||!n||n>65536)return;
        data_.resize(n);DWORD got=0;
        if(!GetTokenInformation(token_,TokenUser,data_.data(),n,&got)||got>n||got<sizeof(TOKEN_USER))data_.clear();
    }
    ~CurrentUser(){if(token_)CloseHandle(token_);}
    CurrentUser(const CurrentUser&)=delete;
    PSID sid()const noexcept{
        if(data_.size()<sizeof(TOKEN_USER))return nullptr;
        const auto* user=reinterpret_cast<const TOKEN_USER*>(data_.data());
        return user->User.Sid&&IsValidSid(user->User.Sid)?user->User.Sid:nullptr;
    }
};
inline bool private_acl(const fs::path& directory,PSID user,bool require_protected){
    if(!user||!io::private_dir(directory))return false;
    // The same handle supplies both directory attributes and the security descriptor.
    HANDLE fd=CreateFileW(directory.c_str(),READ_CONTROL|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,
        OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(fd==INVALID_HANDLE_VALUE)return false;
    struct Close{HANDLE fd;~Close(){CloseHandle(fd);}} close{fd};
    BY_HANDLE_FILE_INFORMATION facts{};
    if(!GetFileInformationByHandle(fd,&facts)||!(facts.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||
       (facts.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))return false;
    PSID owner=nullptr;PACL dacl=nullptr;PSECURITY_DESCRIPTOR descriptor=nullptr;
    const auto status=GetSecurityInfo(fd,SE_FILE_OBJECT,OWNER_SECURITY_INFORMATION|DACL_SECURITY_INFORMATION,
        &owner,nullptr,&dacl,nullptr,&descriptor);
    struct Release{PSECURITY_DESCRIPTOR p;~Release(){if(p)LocalFree(p);}} release{descriptor};
    if(status!=ERROR_SUCCESS||!descriptor||!owner||!EqualSid(owner,user)||!dacl||!IsValidAcl(dacl))return false;
    SECURITY_DESCRIPTOR_CONTROL control{};DWORD revision=0;
    if(!GetSecurityDescriptorControl(descriptor,&control,&revision)||!(control&SE_DACL_PRESENT)||
       (require_protected&&!(control&SE_DACL_PROTECTED)))return false;
    ACL_SIZE_INFORMATION info{};
    if(!GetAclInformation(dacl,&info,sizeof(info),AclSizeInformation)||!info.AceCount||info.AceCount>16)return false;
    bool allowed=false;
    for(DWORD i=0;i<info.AceCount;++i){
        void* raw=nullptr;if(!GetAce(dacl,i,&raw)||!raw)return false;
        const auto* ace=static_cast<const ACCESS_ALLOWED_ACE*>(raw);
        if(ace->Header.AceType!=ACCESS_ALLOWED_ACE_TYPE||ace->Header.AceSize<sizeof(ACCESS_ALLOWED_ACE)||
           (ace->Header.AceFlags&INHERIT_ONLY_ACE)||!EqualSid(const_cast<DWORD*>(&ace->SidStart),user))return false;
        if((ace->Mask&FILE_ALL_ACCESS)==FILE_ALL_ACCESS&&
            (ace->Header.AceFlags&(OBJECT_INHERIT_ACE|CONTAINER_INHERIT_ACE))==(OBJECT_INHERIT_ACE|CONTAINER_INHERIT_ACE))allowed=true;
    }
    return allowed;
}
inline bool create_private_leaf(const fs::path& directory,PSID user){
    if(!user||!io::safe_dir(directory.parent_path())||fs::exists(fs::symlink_status(directory)))return false;
    const auto bytes=static_cast<DWORD>(sizeof(ACL)+sizeof(ACCESS_ALLOWED_ACE)-sizeof(DWORD)+GetLengthSid(user));
    std::vector<std::uint8_t> storage(bytes);
    auto* acl=reinterpret_cast<PACL>(storage.data());SECURITY_DESCRIPTOR sd{};
    if(!InitializeAcl(acl,bytes,ACL_REVISION)||
       !AddAccessAllowedAceEx(acl,ACL_REVISION,OBJECT_INHERIT_ACE|CONTAINER_INHERIT_ACE,FILE_ALL_ACCESS,user)||
       !InitializeSecurityDescriptor(&sd,SECURITY_DESCRIPTOR_REVISION)||
       !SetSecurityDescriptorOwner(&sd,user,FALSE)||!SetSecurityDescriptorDacl(&sd,TRUE,acl,FALSE)||
       !SetSecurityDescriptorControl(&sd,SE_DACL_PROTECTED,SE_DACL_PROTECTED))return false;
    SECURITY_ATTRIBUTES attributes{sizeof(SECURITY_ATTRIBUTES),&sd,FALSE};
    return CreateDirectoryW(directory.c_str(),&attributes)!=0&&private_acl(directory,user,true);
}
#endif
inline bool make_private_directory(const fs::path& path)noexcept{
    try{
#if defined(_WIN32)
        CurrentUser user;return create_private_leaf(path,user.sid());
#else
        return io::make_private_leaf(path);
#endif
    }catch(...){return false;}
}
inline bool private_directory(const fs::path& path,bool protected_acl)noexcept{
    try{
#if defined(_WIN32)
        CurrentUser user;return private_acl(path,user.sid(),protected_acl);
#else
        (void)protected_acl;return io::private_dir(path);
#endif
    }catch(...){return false;}
}
}
inline std::optional<fs::path> cache_root(const fs::path& stock_saves)noexcept{
    try{
#if defined(_WIN32)
        PWSTR path=nullptr;
        const auto code=SHGetKnownFolderPath(FOLDERID_LocalAppData,KF_FLAG_DEFAULT,nullptr,&path);
        struct Free{PWSTR path;~Free(){if(path)CoTaskMemFree(path);}} free{path};
        if(FAILED(code)||!path)return {};
        const auto parent=fs::path(path).lexically_normal();
        if(!io::safe_dir(parent)||!io::ensure_save_dir(stock_saves))return {};
        const auto root=parent/L"OXRMP-Remote-Private-v1";cache_detail::CurrentUser user;
        if(!user.sid())return {};
        if(!fs::exists(fs::symlink_status(root))){
            if(!io::separate_candidate(root,stock_saves))return {};
            // Another legitimate guest process may win CreateDirectoryW.
            // The identical final ACL/ownership/separation proof below is
            // mandatory on either outcome; never repair or replace it.
            (void)cache_detail::create_private_leaf(root,user.sid());
        }
        if(!cache_detail::private_acl(root,user.sid(),true)||!io::separate(root,stock_saves))return {};
        return root;
#else
        (void)stock_saves;return {}; // native remote menu cache provisioning is Windows-first
#endif
    }catch(...){return {};}
}
}
