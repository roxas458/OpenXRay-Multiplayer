#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace oxrmp::checkpoint_digest {
using Digest=std::array<std::uint8_t,32>;
inline bool valid(const Digest& digest)noexcept{return digest!=Digest{};}
// Portable SHA-256 integrity digest (not peer authentication). Remote
// transfer frames are separately HMAC-bound to the authenticated session.
class Sha256 final{
    std::array<std::uint32_t,8> h_{{0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u}};
    std::array<std::uint8_t,64> buffer_{};
    std::uint64_t size_{};std::size_t used_{};bool finished_{};
    static constexpr std::array<std::uint32_t,64> k_{{
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u}};
    static constexpr std::uint32_t r(std::uint32_t n,unsigned s)noexcept{return (n>>s)|(n<<(32-s));}
    void block(const std::uint8_t* d)noexcept{
        std::array<std::uint32_t,64> w{};
        for(unsigned n=0;n<16;++n)for(unsigned j=0;j<4;++j)w[n]=(w[n]<<8)|d[n*4+j];
        for(unsigned n=16;n<64;++n){
            const auto x=w[n-15],y=w[n-2];
            w[n]=w[n-16]+(r(x,7)^r(x,18)^(x>>3))+w[n-7]+(r(y,17)^r(y,19)^(y>>10));
        }
        auto a=h_[0],b=h_[1],c=h_[2],d0=h_[3],e=h_[4],f=h_[5],g=h_[6],h=h_[7];
        for(unsigned n=0;n<64;++n){
            const auto t1=h+(r(e,6)^r(e,11)^r(e,25))+((e&f)^(~e&g))+k_[n]+w[n];
            const auto t2=(r(a,2)^r(a,13)^r(a,22))+((a&b)^(a&c)^(b&c));
            h=g;g=f;f=e;e=d0+t1;d0=c;c=b;b=a;a=t1+t2;
        }
        h_[0]+=a;h_[1]+=b;h_[2]+=c;h_[3]+=d0;h_[4]+=e;h_[5]+=f;h_[6]+=g;h_[7]+=h;
    }
public:
    bool update(const void* ptr,std::size_t n)noexcept{
        if(finished_||(!ptr&&n)||n>(UINT64_MAX/8)-size_)return false;
        size_+=n;const auto* d=static_cast<const std::uint8_t*>(ptr);
        if(used_&&n){const auto count=n<64-used_?n:64-used_;
            std::memcpy(buffer_.data()+used_,d,count);used_+=count;d+=count;n-=count;
            if(used_==64){block(buffer_.data());used_=0;}}
        while(n>=64){block(d);d+=64;n-=64;}
        if(n){std::memcpy(buffer_.data(),d,n);used_=n;}return true;
    }
    Digest finish()noexcept{
        if(finished_)return {};finished_=true;
        const auto bits=size_*8;buffer_[used_++]=0x80;
        if(used_>56){while(used_<64)buffer_[used_++]=0;block(buffer_.data());used_=0;}
        while(used_<56)buffer_[used_++]=0;
        for(unsigned n=0;n<8;++n)buffer_[56+n]=std::uint8_t(bits>>(56-8*n));
        block(buffer_.data());Digest out{};
        for(unsigned n=0;n<8;++n)for(unsigned j=0;j<4;++j)out[n*4+j]=std::uint8_t(h_[n]>>(24-8*j));
        return out;
    }
};
inline Digest sha256(const void* data,std::size_t n)noexcept{
    Sha256 hash;return hash.update(data,n)?hash.finish():Digest{};
}
}
