#pragma once
#include "oxrmp/checkpoint_transfer.hpp"
#include "oxrmp/native_quest_markers.hpp"

namespace oxrmp::remote_native_markers {
namespace qm=native_quest_markers;
using Digest=checkpoint_transfer::Digest;
// QM1 is distinct from OM1 member authentication. It carries only the typed read-only canonical quest marker subscription
// or exact complete journal-edition marker snapshot. Never a waypoint,
// untyped observer packet, local task action, position or target request.
struct Frame {bootstrap::Token checkpoint,native;std::uint64_t request{},serial{};qm::Frame marker;Digest tag{};};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||!bootstrap::wire::codec::token_ok(f.native)||f.checkpoint==f.native||
       !f.request||!f.serial||!qm::valid(f.marker)||!(f.marker.ack.scope.token==f.native))return false;
    return f.marker.op==qm::Op::subscribe?f.serial==1:
        f.marker.op==qm::Op::snapshot&&f.serial==f.marker.sequence;
}
inline bool host_to_guest(const Frame& f)noexcept{return f.marker.op==qm::Op::snapshot;}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+32+8+8,limit=header+qm::wire::limit+32;
static_assert(limit<=checkpoint_transfer::packet_limit);
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='Q'&&d[1]=='M'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    auto inner=qm::wire::encode(f.marker);if(inner.empty())return {};
    Bytes b{'Q','M',1,std::uint8_t(f.marker.op)};c::put_token(b,f.checkpoint);c::put_token(b,f.native);c::put(b,f.request,8);c::put(b,f.serial,8);
    b.insert(b.end(),inner.begin(),inner.end());return b.size()+32<=limit?std::move(b):Bytes{};
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+qm::wire::header+32||n>limit||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4};const auto checkpoint=r.token(),native=r.token();const auto request=r.get(8),serial=r.get(8);
    const auto size=r.n-32;const auto marker=qm::wire::decode(r.d,size);
    if(!marker||std::uint8_t(marker->op)!=d[3])return {};
    Frame f{checkpoint,native,request,serial,*marker};std::copy(r.d+size,r.d+size+32,f.tag.begin());
    if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
}
