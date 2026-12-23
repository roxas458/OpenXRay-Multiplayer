#pragma once
#include "oxrmp/party_profile.hpp"
#include <cstddef>
#include <algorithm>
#include <optional>
// One non-executable optional CoP root chunk. A claimed local campaign ID
// follows that campaign's actual saves across restarts/maps; the same map,
// actor nickname, game installation, game time or directory alone is not one.
namespace oxrmp::dropin_lineage {
using Guid=party_profile::Guid;
using Payload=std::array<std::uint8_t,24>;
inline constexpr std::uint32_t tag=0x434c584fu;
enum class Kind { unknown,unmarked,marked,broken };
struct State {Kind kind=Kind::unknown;Guid id{};};
inline Payload encode(Guid id)noexcept{
    Payload b{'O','X','L','C',1,0,0,0};std::size_t p=8;
    for(auto x:id)for(unsigned j=0;j<8;++j){b[p++]=static_cast<std::uint8_t>(x);x>>=8;}
    return b;
}
inline State inspect(const void* ptr,std::size_t n)noexcept{
    State broken{Kind::broken,{}},r{Kind::unmarked,{}};
    if(!ptr||!n||n>512u*1024u*1024u)return broken;
    auto* p=static_cast<const std::uint8_t*>(ptr);
    auto le=[&](unsigned w){std::uint64_t x=0;for(unsigned i=0;i<w;++i)x|=std::uint64_t(p[i])<<(8*i);p+=w;return x;};
    for(unsigned count=0;n;++count){
        if(count>=64||n<8)return broken;
        const auto t=le(4),size=le(4);n-=8;if(size>n)return broken;
        if((t&0x7fffffffu)==tag){
            if(t!=tag||size!=24||r.kind!=Kind::unmarked)return broken;
            const auto* start=p;p+=8;Guid id{le(8),le(8)};
            const auto expected=encode(id);
            if(id==Guid{}||!std::equal(expected.begin(),expected.end(),start))return broken;
            r={Kind::marked,id};
        }else p+=size;
        n-=static_cast<std::size_t>(size);
    }
    return r;
}
template<class Claim> std::optional<Guid> bind(State& loaded,Guid configured,bool enroll,Claim&& claim){
    if(configured==Guid{})return {};
    if(loaded.kind==Kind::marked)return loaded.id==configured?std::optional<Guid>{configured}:std::nullopt;
    if(loaded.kind!=Kind::unmarked||!enroll||!claim())return {};
    loaded={Kind::marked,configured};return configured;
}
}
