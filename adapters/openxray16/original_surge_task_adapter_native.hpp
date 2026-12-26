#pragma once
#include "original_surge_task_adapter.hpp"
#include "xrCore/Crypto/xr_sha.h"
#include "xrCore/LocatorAPI.h"
#include "xrCore/FS.h"
#include <cstdlib>
#include <cstring>
namespace oxrmp::original_surge_task {
inline bool enabled()noexcept{
    const auto* mode=std::getenv("OXRMP_MODE");const auto* shared=std::getenv("OXRMP_SHARED_CAMPAIGN");
    const auto* role=std::getenv("OXRMP_HOST_NATIVE_MANAGED_ROLE_FIXTURE");
    return mode&&!std::strcmp(mode,"host")&&shared&&!std::strcmp(shared,"1")&&role&&!std::strcmp(role,"1");
}
// The exact original script's ini_file constructor resolves through
// $game_config$. This bounded separate read never writes or distributes the
// owner's private file. A mismatch retains only the existing task observer.
inline bool installed_config_exact()noexcept{
    try{
        if(!xr_FS||!FS.path_exist("$game_config$"))return false;
        string_path effective{};if(!FS.update_path(effective,"$game_config$","misc\\surge_manager.ltx",false))return false;
        struct Reader{IReader* ptr{};~Reader(){if(ptr)FS.r_close(ptr);}} input{FS.r_open(effective)};
        if(!input.ptr||input.ptr->length()!=config_bytes||!input.ptr->pointer())return false;
        const auto* bytes=static_cast<const char*>(input.ptr->pointer());const std::string_view source(bytes,config_bytes);
        if(fingerprint(source)!=config_fingerprint)return false;
        return exact_config(source,crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(config_bytes)));
    }catch(...){return false;}
}
// Called only for the already mounted stock script reader immediately before
// the existing namespace compiler. No file write, upload, download, arbitrary
// path resolution or additional Lua module execution.
inline std::optional<std::string> installed_source(const char* path,const char* name,const char* bytes,std::size_t size)noexcept{
    try{
        if(!enabled()||!path||!name||!bytes||!xr_FS)return {};
        if(!std::strcmp(name,"atmosfear")){
            if(size!=atmosfear_bytes||!FS.path_exist("$game_scripts$"))return {};
            string_path effective{};if(!FS.update_path(effective,"$game_scripts$","atmosfear.script",false)||std::strcmp(path,effective))return {};
            const std::string_view source(bytes,size);
            if(fingerprint(source)!=atmosfear_fingerprint)return {};
            return adapt_atmosfear(source,crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(size)));
        }
        if(std::strcmp(name,"surge_manager")||size!=source_bytes||!FS.path_exist("$game_scripts$"))return {};
        string_path effective{};if(!FS.update_path(effective,"$game_scripts$","surge_manager.script",false)||std::strcmp(path,effective))return {};
        const std::string_view source(bytes,size);
        if(fingerprint(source)!=source_fingerprint)return {};
        // Stock xrCore SHA1 plus independent complete-source and local shape
        // fingerprint. If stock crypto is unavailable, mismatch refuses the
        // adaptation. This is compatibility, not a local code trust boundary.
        const auto digest=crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(size));
        return adapt(source,digest,installed_config_exact());
    }catch(...){return {};}
}
}
