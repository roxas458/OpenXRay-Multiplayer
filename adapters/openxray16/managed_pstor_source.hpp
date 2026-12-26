#pragma once
#include "xrCore/Crypto/xr_sha.h"
#include "xrCore/LocatorAPI.h"
#include "xrCore/FS.h"
#include <array>
#include <optional>
#include <string>
namespace oxrmp::managed_pstor {
// Compatibility pins for the four scripts in the owner's supplied CoP set.
// No game script is distributed. The original source is read from the same
// fixed mounted VFS at first enrollment/role restore, never in the frame loop.
struct Pin {const char* name;std::size_t length;std::uint64_t fingerprint;std::array<u8,20> sha;};
inline constexpr Pin inputs[]={
    {"xr_logic.script",53145,UINT64_C(0xfa3f65b57448548e),{{0xf5,0x27,0x79,0x6a,0x76,0x2a,0x0b,0x8a,0xd8,0x57,0x60,0x9e,0x2a,0x14,0x3c,0x5a,0xa1,0x39,0x88,0x1b}}},
    {"xr_statistic.script",18837,UINT64_C(0xca9b7e72e7c5059c),{{0x95,0x21,0x1e,0xa2,0xee,0x10,0xab,0xd2,0xa0,0x14,0x50,0x27,0xce,0x71,0x56,0xd2,0x20,0x6a,0x99,0x44}}},
    {"bind_stalker.script",19492,UINT64_C(0xb0750cee449de13d),{{0x79,0x17,0x76,0xde,0x47,0x4f,0x3f,0x94,0x54,0x0f,0xf2,0xe5,0x80,0x50,0x18,0x7c,0x2e,0xc8,0x76,0xe7}}},
    {"surge_manager.script",23223,UINT64_C(0x74878749ec36689a),{{0x62,0x79,0x55,0x3a,0xea,0x03,0x18,0xf7,0x65,0x93,0x86,0x34,0x93,0xbd,0x9c,0x2c,0x6b,0x38,0xde,0x21}}},
};
// Byte range of the original type predicate, store and retrieve functions;
// excludes all other top-level code, level events, packet IO and callbacks.
inline constexpr std::size_t functions_begin=45468,functions_end=46336;
inline std::optional<std::string> installed_functions() noexcept{
    try{
        if(!xr_FS||!FS.path_exist("$game_scripts$"))return {};
        std::string source;
        for(const auto& pin:inputs){
            string_path path{};if(!FS.update_path(path,"$game_scripts$",pin.name,false))return {};
            struct Reader{IReader* r;~Reader(){if(r)FS.r_close(r);}} raw{FS.r_open(path)};
            if(!raw.r||raw.r->length()!=pin.length||!raw.r->pointer())return {};
            auto* p=static_cast<const u8*>(raw.r->pointer());
            std::uint64_t hash=UINT64_C(14695981039346656037);
            for(std::size_t i=0;i<pin.length;++i){hash^=p[i];hash*=UINT64_C(1099511628211);}
            if(hash!=pin.fingerprint||crypto::xr_sha1::calculate(p,static_cast<u32>(pin.length))!=pin.sha)return {};
            if(&pin==&inputs[0]){
                if(functions_end>pin.length||functions_begin>=functions_end)return {};
                source.assign(reinterpret_cast<const char*>(p+functions_begin),functions_end-functions_begin);
            }
        }
        return source;
    }catch(...){return {};}
}
}
