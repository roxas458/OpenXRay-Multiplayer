#pragma once
#include "oxrmp/companion_input.hpp"
#include <vector>
// Private loopback control lab ONLY. The user of this codec must first bind to
// a verified ready ENet sender, recheck native evidence & durable binding. An
// arbitrary copy of this byte sequence is never sufficient to move an actor.
namespace oxrmp::companion_input {
enum class Op:std::uint8_t {hello=1,permit=2,move=3,use=4,stop=5};
struct Packet {Op op;Permit permit{};std::uint32_t seq{};Move axes{};};
namespace wire {
using Bytes=std::vector<std::uint8_t>;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='C'&&d[2]==1;}
inline Bytes encode(const Packet& f){
    Bytes out{'O','C',1,static_cast<std::uint8_t>(f.op)};
    if(f.op==Op::hello)return out;
    if(f.op!=Op::permit&&f.op!=Op::stop&&f.op!=Op::move&&f.op!=Op::use)return {};
    if(!valid(f.permit.key)||!f.permit.window)return {};
    const auto put=[&](std::uint64_t v,unsigned n){while(n--){out.push_back(static_cast<std::uint8_t>(v));v>>=8;}};
    put(f.permit.key.session,8);put(f.permit.key.serial,8);put(f.permit.key.epoch,4);put(f.permit.window,4);
    if(f.op==Op::move||f.op==Op::use){
        if(!f.seq)return {};
        put(f.seq,4);
        if(f.op==Op::move){
            if(!valid(f.axes))return {};
            put(f.axes.forward+100,1);put(f.axes.side+100,1);put(f.axes.yaw+18000,2);put(f.axes.pitch+8900,2);
        }else if(!(f.axes==Move{}))return {};
    }else if(f.seq||!(f.axes==Move{}))return {};
    return out;
}
inline std::optional<Packet> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n))return {};
    Packet f{static_cast<Op>(d[3])};
    if(f.op==Op::hello)return n==4?std::optional<Packet>(f):std::nullopt;
    const auto size=f.op==Op::move?38u:f.op==Op::use?32u:f.op==Op::permit||f.op==Op::stop?28u:0u;
    if(!size||n!=size)return {};
    d+=4;const auto get=[&](unsigned width){std::uint64_t v=0;for(unsigned i=0;i<width;++i)v|=std::uint64_t(*d++)<<(8*i);return v;};
    f.permit.key={get(8),get(8),static_cast<std::uint32_t>(get(4))};f.permit.window=static_cast<std::uint32_t>(get(4));
    if(!valid(f.permit.key)||!f.permit.window)return {};
    if(size>=32){f.seq=static_cast<std::uint32_t>(get(4));if(!f.seq)return {};}
    if(f.op==Op::move){
        const auto a=get(1),b=get(1),h=get(2),v=get(2);
        if(a>200||b>200||h>36000||v>17800)return {};
        f.axes={static_cast<std::int16_t>(int(a)-100),static_cast<std::int16_t>(int(b)-100),
                static_cast<std::int16_t>(int(h)-18000),static_cast<std::int16_t>(int(v)-8900)};
        if(!valid(f.axes))return {};
    }
    return f;
}
}
}
