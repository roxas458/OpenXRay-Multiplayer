#pragma once
#include "world_asset_file.hpp"
#include <vector>
#if defined(__linux__)
#include <dlfcn.h>
#endif
namespace oxrmp::world_asset {
using Decoder=bool(*)(const void*,std::uint32_t,void*,std::uint32_t);
inline Decoder decoder() noexcept {
    // Look in the existing engine module only. Never load a DLL or path from a package.
#if defined(_WIN32)
    auto module=GetModuleHandleW(L"xrCore.dll");
    return module?reinterpret_cast<Decoder>(GetProcAddress(module,"oxrmp_local_lzo_exact_v1")):nullptr;
#elif defined(__linux__)
    auto* module=dlopen("xrCore.so",RTLD_NOLOAD|RTLD_NOW);
    if(!module)return nullptr;
    auto fn=reinterpret_cast<Decoder>(dlsym(module,"oxrmp_local_lzo_exact_v1"));dlclose(module);
    // xrGame has a normal load-time dependency on xrCore, so its lifetime includes this call.
    return fn;
#else
    return nullptr;
#endif
}
struct Source {
    std::shared_ptr<File> f;
    std::uint64_t begin{},real{},packed{};std::uint32_t crc{};bool archive=false;
    Decoder unpack=nullptr;
};
inline bool same(const Source& a,const Source& b){
    return a.f&&b.f&&a.f->same_file(*b.f)&&a.begin==b.begin&&a.real==b.real&&a.packed==b.packed&&
        a.crc==b.crc&&a.archive==b.archive&&a.unpack==b.unpack;
}
inline Status read_source(const Source& s,const World& offer) noexcept {
    try{
        if(!s.f||!offer.valid()||s.real>cap||s.begin>s.f->length()||s.packed>s.f->length()-s.begin)return Status::unverified;
        if(s.real==s.packed){
            const auto local=parse(s.real,[&](std::uint64_t pos,void* out,std::size_t n){return s.f->at(s.begin+pos,out,n);});
            return s.f->stable()?compare(local,offer):Status::unverified;
        }
        if(!s.archive||!bounded_entry(s.real,s.packed))return Status::unverified;
        if(!s.unpack)return Status::compressed;
        // Already-registered fixed entry only; cap applied before either allocation.
        std::vector<std::uint8_t> in(static_cast<std::size_t>(s.packed)), out(static_cast<std::size_t>(s.real));
        for(std::size_t offset=0;offset<in.size();){
            const auto n=(std::min)(in.size()-offset,std::size_t(1024*1024));
            if(!s.f->at(s.begin+offset,in.data()+offset,n))return Status::unverified;
            offset+=n;
        }
        if(!s.f->stable()||!s.unpack(in.data(),static_cast<std::uint32_t>(in.size()),out.data(),static_cast<std::uint32_t>(out.size()))||
           ::crc32(out.data(),static_cast<std::uint32_t>(out.size()))!=s.crc)return Status::unverified;
        const auto local=parse(out.size(),[&](std::uint64_t pos,void* dest,std::size_t n){
            if(pos>out.size()||n>out.size()-pos)return false;
            std::memcpy(dest,out.data()+pos,n);return true;});
        return s.f->stable()?compare(local,offer):Status::unverified;
    } catch(...) {return Status::unverified;}
}
}
