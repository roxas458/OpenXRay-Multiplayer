#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
namespace oxrmp {
// No filename, graph index, coordinates or executable command can cross the wire.
enum class SyncVerb: std::uint8_t { save=1,prepare=2,commit=3,cancel=4,saved=5,failed=6,ready=7,departing=8,recorded=9 };
struct SyncFrame {
    std::uint64_t nonce=0; std::uint32_t tx=0;
    std::uint64_t level=0,target=0,changer=0; SyncVerb verb=SyncVerb::save;
};
inline bool sync_same(const SyncFrame& a,const SyncFrame& b) noexcept {
    return a.nonce==b.nonce && a.tx==b.tx && a.level==b.level && a.target==b.target && a.changer==b.changer;
}
inline bool sync_valid(bool command,std::uint64_t sender,const SyncFrame& f) noexcept {
    if(!sender|| (sender==1)!=command || !f.nonce || !f.tx || !f.level) return false;
    const auto v=static_cast<unsigned>(f.verb);
    if(v<1 || v>9 || command!=(v<=4||f.verb==SyncVerb::recorded))return false;
    if(bool(f.target)!=bool(f.changer)||f.target==f.level)return false;
    if(f.verb==SyncVerb::save || f.verb==SyncVerb::saved)return !f.target;
    if(f.verb==SyncVerb::failed || f.verb==SyncVerb::cancel)return true;
    return f.target!=0;
}
inline bool sync_encode(std::vector<std::uint8_t>& out,bool command,std::uint64_t sender,const SyncFrame& f) {
    if(!sync_valid(command,sender,f))return false;
    auto put=[&](std::uint64_t v,unsigned n){for(unsigned i=0;i<n;++i)out.push_back(static_cast<std::uint8_t>(v>>(i*8)));};
    put(f.nonce,8);put(f.tx,4);put(f.level,8);put(f.target,8);put(f.changer,8);put(static_cast<unsigned>(f.verb),1);return true;
}
inline bool sync_decode(const std::uint8_t* d,std::size_t n,bool command,std::uint64_t sender,SyncFrame& frame) noexcept {
    if(!d||n!=37)return false;
    std::size_t at=0;
    auto get=[&](unsigned len){std::uint64_t v=0;for(unsigned i=0;i<len;++i)v|=std::uint64_t(d[at++])<<(8*i);return v;};
    SyncFrame f{};f.nonce=get(8);f.tx=static_cast<std::uint32_t>(get(4));f.level=get(8);f.target=get(8);f.changer=get(8);f.verb=static_cast<SyncVerb>(get(1));
    if(!sync_valid(command,sender,f))return false;
    frame=f;return true;
}
}
