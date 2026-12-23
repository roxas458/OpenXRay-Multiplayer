#pragma once
#include "oxrmp/entity_probe.hpp"
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include <cstring>
#include <limits>
namespace oxrmp::entity_probe::wire {
// OE v1 is an optional post-OB extension. It carries no stock packet,
// filesystem string, class factory action, arbitrary RPC name or guest input.
namespace codec=bootstrap::wire::codec;
constexpr std::size_t limit=192;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&n<=limit&&d[0]=='O'&&d[1]=='E'&&d[2]==1;}
inline Bytes subscription(const bootstrap::Token& t){
    if(!codec::token_ok(t))return {};
    Bytes b{'O','E',1,0};codec::put_token(b,t);return b;
}
inline std::optional<bootstrap::Token> subscribed(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||d[3]||n!=36)return {};
    codec::Reader r{d+4,n-4};auto t=r.token();return codec::token_ok(t)?std::optional<bootstrap::Token>(t):std::nullopt;
}
inline Bytes encode(const Frame& f){
    if(!codec::token_ok(f.token)||!key(f.row)||!f.sequence)return {};
    Bytes b{'O','E',1,static_cast<std::uint8_t>(f.op)};codec::put_token(b,f.token);codec::put(b,f.sequence,4);
    const auto& s=f.row;codec::put(b,s.ordinal,4);codec::put(b,s.entity,2);
    if(f.op==Op::despawn)return b;
    if((f.op!=Op::create&&f.op!=Op::update)||!valid(s))return {};
    codec::put(b,s.spawn,2);codec::put(b,s.graph,2);codec::put(b,s.node,4);codec::put(b,s.class_id,8);codec::put(b,s.level,1);
    static_assert(sizeof(float)==sizeof(std::uint32_t)&&std::numeric_limits<float>::is_iec559,"expected binary32");
    for(float x:s.values){std::uint32_t v;std::memcpy(&v,&x,4);codec::put(b,v,4);}
    codec::put(b,s.section.size(),1);b.insert(b.end(),s.section.begin(),s.section.end());return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<46)return {};
    codec::Reader r{d+4,n-4};Frame f{static_cast<Op>(d[3]),r.token(),static_cast<std::uint32_t>(r.get(4)),{}};
    auto& s=f.row;s.ordinal=static_cast<std::uint32_t>(r.get(4));s.entity=static_cast<std::uint16_t>(r.get(2));
    if(!codec::token_ok(f.token)||!f.sequence||!key(s))return {};
    if(f.op==Op::despawn)return r.n==0?std::optional<Frame>(f):std::nullopt;
    if((f.op!=Op::create&&f.op!=Op::update)||r.n<50)return {};
    s.spawn=static_cast<std::uint16_t>(r.get(2));s.graph=static_cast<std::uint16_t>(r.get(2));
    s.node=static_cast<std::uint32_t>(r.get(4));s.class_id=r.get(8);s.level=static_cast<std::uint8_t>(r.get(1));
    for(auto& x:s.values){auto v=static_cast<std::uint32_t>(r.get(4));std::memcpy(&x,&v,4);}
    const auto len=r.get(1);if(len!=r.n||len>63)return {};
    s.section.assign(reinterpret_cast<const char*>(r.d),r.n);return valid(s)?std::optional<Frame>(f):std::nullopt;
}
}
