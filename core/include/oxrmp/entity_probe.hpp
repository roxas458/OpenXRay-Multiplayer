#pragma once
#include "oxrmp/dropin_bootstrap.hpp"
#include <cmath>

namespace oxrmp::entity_probe {
// Current typed observation only. The baseline binds identity, not this later pose.
// A native lifetime is (verified host file/campaign/world, origin ordinal, server id).
struct Source { party_profile::World world; party_profile::Guid campaign; bootstrap::BaselineId base; };
inline bool same(const Source& a,const Source& b){return a.world==b.world&&a.campaign==b.campaign&&a.base==b.base;}
struct Stalker {
    std::uint32_t ordinal=0;
    std::uint16_t entity=UINT16_MAX,spawn=UINT16_MAX,graph=UINT16_MAX;
    std::uint32_t node=UINT32_MAX;
    std::uint64_t class_id=0;
    std::uint8_t level=0; // native numeric graph level, not the campaign's map-name id
    std::string section;
    // x, y, z, body yaw, look yaw, pitch, roll, health (stock floating values).
    std::array<float,8> values{};
};
inline bool key(const Stalker& s){return s.ordinal&&s.ordinal<=UINT16_MAX&&s.entity!=UINT16_MAX;}
inline bool valid(const Stalker& s){
    if(!key(s)||s.graph==UINT16_MAX||s.node==UINT32_MAX||!s.class_id||s.section.empty()||s.section.size()>63)return false;
    for(char c:s.section)if(!((c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='-'||c=='_'))return false;
    for(float x:s.values)if(!std::isfinite(x)||std::abs(x)>1000000.f)return false;
    return true;
}
inline bool identity(const Stalker& a,const Stalker& b){
    return std::tie(a.ordinal,a.entity,a.spawn,a.class_id,a.level,a.section)==
           std::tie(b.ordinal,b.entity,b.spawn,b.class_id,b.level,b.section);
}
enum class Op:std::uint8_t{create=1,update=2,despawn=3};
struct Frame {Op op;bootstrap::Token token;std::uint32_t sequence;Stalker row;};
class Mirror {
    std::optional<Frame> current_;std::uint32_t sequence_=0;bool ended_=false;
public:
    bool apply(const bootstrap::Token& bound,const Frame& f){
        if(!(f.token==bound)||!f.sequence||f.sequence<=sequence_||ended_||!key(f.row))return false;
        if(f.op==Op::despawn){
            if(!current_||f.row.entity!=current_->row.entity||f.row.ordinal!=current_->row.ordinal)return false;
            sequence_=f.sequence;ended_=true;current_.reset();return true;
        }
        if(!valid(f.row))return false;
        if(f.op==Op::create){if(current_)return false;}
        else if(f.op!=Op::update||!current_||!identity(f.row,current_->row))return false;
        sequence_=f.sequence;current_=f;return true;
    }
    const std::optional<Frame>& view()const{return current_;}
};
}
