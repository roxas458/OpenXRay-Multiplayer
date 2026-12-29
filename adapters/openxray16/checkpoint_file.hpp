#pragma once
#include "oxrmp/checkpoint_size.hpp"
#include <array>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <cstdint>
#include <string>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace oxrmp::checkpoint_file {
namespace fs=std::filesystem;
 // Preserve the narrow CRT encoding used by the pinned engine's _open.
 // Do not guess UTF-8 from byte patterns: legacy names can be ambiguous.
 inline fs::path engine_path(const char* value) {
     if(!value||!*value)return {};
     return fs::path(value);
 }

inline std::uint64_t fingerprint(const void* ptr,std::size_t n,std::uint64_t h=14695981039346656037ull){
    const auto* p=static_cast<const unsigned char*>(ptr);
    for(std::size_t i=0;i<n;++i){h^=p[i];h*=1099511628211ull;}return h;
}
inline bool valid_slot(const std::string& slot) {
    if(slot.size()<12||slot.size()>95||(slot.compare(0,9,"oxrmp_cp_") && slot.compare(0,9,"oxrmp_tr_")))return false;
    return slot.find_first_not_of("0123456789_",9)==std::string::npos;
}
using Header=std::array<std::uint32_t,3>;
static_assert(sizeof(Header)==checkpoint_size::header_bytes,"native save and admission header sizes differ");
inline bool verify(const fs::path& file,const Header& header,const void* compressed,std::size_t n) {
    if(!n||!compressed)return false;
    std::ifstream in(file,std::ios::binary);Header disk{};
    if(!in.read(reinterpret_cast<char*>(disk.data()),sizeof(disk))||disk!=header)return false;
    const auto* data=static_cast<const char*>(compressed);std::array<char,16384> buf{};
    for(std::size_t at=0;at<n;){
        auto sz=(std::min)(n-at,buf.size()); if(!in.read(buf.data(),static_cast<std::streamsize>(sz))||
           std::memcmp(data+at,buf.data(),sz))return false;
        at+=sz;
    }
    return in.peek()==std::char_traits<char>::eof() && !in.bad();
}
inline bool publish(const fs::path& dir,const std::string& slot,const Header& h,const void* data,std::size_t n) noexcept {
    // All paths are assembled locally from engine VFS / strict generated slot. Do not truncate an existing save.
    try {
        constexpr std::uintmax_t cap=1024ull*1024*1024;
        if(!valid_slot(slot)||!n||n>checkpoint_size::compressed_max||!data)return false;
        fs::create_directories(dir);
        std::size_t count=0;std::uintmax_t used=0;
        for(const auto& e:fs::directory_iterator(dir)){
            // Compare native path characters; unrelated localized saves must not
            // require conversion to the active narrow Windows code page.
            const auto leaf=e.path().filename().native();
            const auto prefix=fs::path("oxrmp_").native();
            if(e.path().extension()!=".scop"||leaf.compare(0,prefix.size(),prefix))continue;
            if(++count>=128||!e.is_regular_file())return false;
            const auto len=e.file_size();if(len>cap-used)return false;used+=len;
        }
        if(n+sizeof(h)>cap-used||fs::space(dir).available<n+32ull*1024*1024)return false;
        const auto final=dir/(slot+".scop"),stage=dir/(slot+".writing");
        if(fs::exists(final)||!fs::create_directory(stage))return false;
        struct Cleanup {fs::path d;~Cleanup(){std::error_code e;fs::remove(d/"payload",e);fs::remove(d,e);}} cleanup{stage};
        auto tmp=stage/"payload";
        std::ofstream out(tmp,std::ios::binary);
        out.write(reinterpret_cast<const char*>(h.data()),sizeof(h));
        out.write(static_cast<const char*>(data),static_cast<std::streamsize>(n));out.flush();out.close();
        if(!out||!verify(tmp,h,data,n))return false;
#if defined(_WIN32)
        // No REPLACE_EXISTING flag. Same-volume rename; FAT/NTFS both supported.
        if(!MoveFileExW(tmp.c_str(),final.c_str(),MOVEFILE_WRITE_THROUGH))return false;
#else
        std::error_code ec;fs::create_hard_link(tmp,final,ec);if(ec)return false;
#endif
        return verify(final,h,data,n);
    } catch(...) {return false;}
}
}
