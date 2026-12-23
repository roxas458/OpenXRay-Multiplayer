#pragma once
#include "oxrmp/party_profile.hpp"
#include <cstddef>
#include <optional>
// Little-endian CoP stock AI version 10. Only inspect the fixed-size identifying
// prefixes of chunks 0 and 4, skipping entity, waypoint and traversal data.
namespace oxrmp::world_asset {
using World=party_profile::World;
enum class Status {unverified,compressed,mismatch,matched,checking};
inline constexpr bool matched(Status s) noexcept{return s==Status::matched;}
inline Status compare(const std::optional<World>& local,const World& offer) noexcept {
    return !local||!offer.valid()?Status::unverified:*local==offer?Status::matched:Status::mismatch;
}
inline constexpr unsigned version=10;
inline bool bounded_entry(std::uint64_t real,std::uint64_t packed) noexcept {
    return real>=112&&packed&&packed<real&&packed<=32ull*1024*1024&&real<=64ull*1024*1024&&real<=packed*128;
}
inline constexpr std::uint64_t cap=128ull*1024*1024;
inline std::uint64_t le(const std::uint8_t* src,unsigned bytes){
    std::uint64_t v=0;for(unsigned i=0;i<bytes;++i)v|=std::uint64_t(src[i])<<(8u*i);return v;
}
template<class Read> std::optional<World> parse(std::uint64_t size,Read&& read){
    if(size<112||size>cap)return {};
    World w{};party_profile::Guid embedded{};unsigned seen=0,num=0;
    for(std::uint64_t pos=0;pos<size;){
        std::uint8_t h[8];
        if(++num>5||size-pos<sizeof h||!read(pos,h,sizeof h))return {};
        pos+=sizeof h;
        const auto raw=le(h,4),id=raw&0x7fffffffu,n=le(h+4,4);
        if(id>4||!n||n>size-pos||(seen&(1u<<id)))return {};
        seen|=1u<<id;
        if(!id){
            std::uint8_t s[44];
            if(raw!=id||n!=sizeof s||!read(pos,s,sizeof s)||le(s,4)!=version||!le(s+36,4)||!le(s+40,4))return {};
            w.spawn={le(s+4,8),le(s+12,8)};w.graph={le(s+20,8),le(s+28,8)};
        }else if(id==4){
            std::uint8_t g[28]; // u8, u16, u32, u32, xrGUID, u8 level_count
            if(raw!=id||n<=sizeof g||!read(pos,g,sizeof g)||g[0]!=version||!le(g+1,2)||!g[27])return {};
            embedded={le(g+11,8),le(g+19,8)};
        }
        pos+=n;
    }
    if(seen!=31||!w.valid()||w.graph!=embedded)return {};
    return w;
}
}
