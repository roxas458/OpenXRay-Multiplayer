#pragma once
#include "original_surge_task_adapter.hpp"
#include "original_cop_surge.hpp"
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
// Read exactly the three named mounted dependencies once at module load.
// Ordinary VFS cache/decompression, byte-for-byte unchanged game content.
inline bool cop_resource(const char* alias,const char* name,const cop::Pin& pin){
    if(!xr_FS||!FS.path_exist(alias))return false;
    string_path file{};if(!FS.update_path(file,alias,name,false))return false;
    const auto* desc=FS.GetFileDesc(file);
    if(!desc||desc->size_real!=pin.size||!desc->size_compressed)return false;
    struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
    if(!in.p||in.p->length()!=pin.size||!in.p->pointer())return false;
    auto* bytes=static_cast<const char*>(in.p->pointer());
    return cop::matches(pin,{bytes,pin.size},crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(pin.size)));
}
inline bool installed_cop_sources(){
    return cop_resource("$game_config$","misc\\surge_manager.ltx",cop::config)&&
           cop_resource("$game_scripts$","bind_stalker.script",cop::binder)&&cop_resource("$game_scripts$","xr_statistic.script",cop::statistic);
}
inline unsigned installed_cop_cover_sources()noexcept{
    try{
        const auto exact=[](std::size_t n){const auto& input=cop::cover_inputs[n];return cop_resource("$game_scripts$",input.name,input.pin);};
        if(!exact(0))return 0; // original literal/parser
        unsigned lanes=1;
        if(exact(5))lanes|=8; // actual stock actor-zero info helper
        if(exact(1)){ // actual original global predicates
            if(exact(2)&&exact(3)&&exact(4))lanes|=2; // smart alarm
            if(exact(5)&&exact(6))lanes|=4; // canonical squad registry
            if(cop_resource("$game_scripts$","utils.script",cop::cover_utils))lanes|=16; // independent plateau point predicate
        }
        return lanes;
    }catch(...){return 0;}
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
        if(!std::strcmp(name,"surge_manager")&&size==cop::manager.size){
            string_path path2{};
            if(!FS.path_exist("$game_scripts$")||!FS.update_path(path2,"$game_scripts$","surge_manager.script",false)||
               std::strcmp(path,path2)||fingerprint({bytes,size})!=cop::manager.stamp||!installed_cop_sources())return {};
            return cop::adapt({bytes,size},crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(bytes),static_cast<u32>(size)),installed_cop_cover_sources());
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
