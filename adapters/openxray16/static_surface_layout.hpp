#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
// The pinned retail CoP CFORM is a little-endian v4 header, xyz vertices and
// 16-byte triangles. Refuse extended embedded trees: they are not needed for
// these three stock maps. No content/filename is supplied over the network.
namespace oxrmp::static_surface {
inline bool retail_cform(const void* data,std::size_t n) noexcept {
    constexpr std::size_t header=36;
    if(!data||n<header||n>512u*1024u*1024u)return false;
    const auto* p=static_cast<const unsigned char*>(data);
    auto u=[&](std::size_t off){std::uint32_t x;std::memcpy(&x,p+off,sizeof x);return x;};
    auto f=[&](std::size_t off){float x;std::memcpy(&x,p+off,sizeof x);return x;};
    const std::uint32_t nv=u(4),nt=u(8);
    if(u(0)!=4||nv<4||nt<2||std::uint64_t(header)+12ull*nv+16ull*nt!=n)return false;
    for(std::size_t i=0;i<3;i++){const auto a=f(12+4*i),b=f(24+4*i);
        if(!std::isfinite(a)||!std::isfinite(b)||a>b)return false;}
    const auto faces=header+std::size_t(nv)*12;
    for(std::size_t i=header;i<faces;i+=4)if(!std::isfinite(f(i)))return false;
    for(auto i=faces;i<n;i+=16)if(u(i)>=nv||u(i+4)>=nv||u(i+8)>=nv)return false;
    return true;
}
}
