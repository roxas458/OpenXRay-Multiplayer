#pragma once
#include "oxrmp/equipment.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>
#include <utility>

namespace oxrmp::ground_loot {
// Presentation of actual locally dropped objects. A token is ephemeral and
// scoped to a reporting peer and gate generation. It is not an engine ID or a
// capability to create, pick up, mutate or save an object in another engine.
constexpr std::size_t max_drops=12;
struct Drop {
    std::uint32_t token{};
    std::uint64_t section{};
    std::array<std::int32_t,3> position{}; // centimeters, owner level
};
inline bool operator==(const Drop& a,const Drop& b) noexcept {
    return a.token==b.token && a.section==b.section && a.position==b.position;
}
struct OwnedDrop {std::uint64_t owner{};Drop item{};};
using List=std::vector<Drop>;
struct Frame {std::uint64_t level{};std::uint32_t generation{},revision{};std::uint64_t owner{};List drops{};};
// Closed local catalogue: the network never supplies model paths or spawn sections.
// The native adapter also checks the actual object type, ordinary metadata,
// local config and presence of the world mesh in the installed game data.
inline const char* local_section(std::uint64_t id) noexcept {
    struct Entry {const char* name;std::uint64_t id;};
    static const std::array<Entry,6> catalog{{
        {"bandage",section_id("bandage")},{"medkit",section_id("medkit")},{"antirad",section_id("antirad")},
        {"bread",section_id("bread")},{"kolbasa",section_id("kolbasa")},{"conserva",section_id("conserva")}
    }};
    for(const auto& e:catalog)if(e.id==id)return e.name;
    return nullptr;
}
inline bool allowed(std::uint64_t id) noexcept {return local_section(id)!=nullptr;}
inline bool valid(const List& rows) noexcept {
    if(rows.size()>max_drops)return false;
    std::uint32_t last=0;
    for(const auto& row:rows){
        if(row.token<=last || !allowed(row.section))return false;
        for(auto cm:row.position)if(cm < -100000000 || cm>100000000)return false;
        last=row.token;
    }
    return true;
}
inline bool valid(const Frame& f) noexcept {
    return f.level && (f.generation&1u) && f.owner && f.revision && valid(f.drops);
}
template<class A,class B>
inline bool within_cm(const A& a,const B& b,std::int64_t radius) noexcept {
    // All coordinates are checked before this function. The square sum fits int64_t.
    std::int64_t d2=0;for(int i=0;i<3;++i){const auto d=std::int64_t(a[i])-b[i];d2+=d*d;}
    return d2<=radius*radius;
}
// Host-side, one book per admitted source. Only fresh nearby observations can
// introduce an incarnation. Removal is an empty/shorter full snapshot, never a
// packet-triggered ownership event. Rejected entries cannot pin other removals in a full snapshot.
class Book {
    List rows_,pending_;
    std::uint32_t seq_{},highest_{};
public:
    const List& rows() const noexcept{return rows_;}
    // Called ONLY by the local authoritative host path, never a peer report.
    // Exact world objects already have a host-side physical placement witness;
    // origin proximity is a peer admission check, not a world-space boundary.
    bool accept_host(const Frame& f){
        if(!valid(f)||f.revision<=seq_)return false;
        for(const auto& row:f.drops){
            const auto prior=std::find_if(rows_.begin(),rows_.end(),[&](const auto& r){return r.token==row.token;});
            if((prior==rows_.end()&&row.token<=highest_)||(prior!=rows_.end()&&prior->section!=row.section))return false;
        }
        auto staged=f.drops;
        if(!f.drops.empty())highest_=(std::max)(highest_,f.drops.back().token);
        rows_=std::move(staged);pending_.clear();seq_=f.revision;return true;
    }
    bool accept(const Frame& f,const std::array<std::int32_t,3>& pose,bool fresh){
        if(!valid(f)||f.revision<=seq_)return false;
        List accepted,pending;
        accepted.reserve(f.drops.size());pending.reserve(f.drops.size());
        for(const auto& row:f.drops){
            auto old=std::find_if(rows_.begin(),rows_.end(),[&](const Drop& x){return x.token==row.token;});
            if(old==rows_.end()){
                // Remember only provisional identities in the immediately
                // preceding full report. A higher accepted token cannot erase
                // a still-present older drop waiting on its separate pose.
                auto prior=std::find_if(pending_.begin(),pending_.end(),[&](const Drop& x){return x.token==row.token;});
                if(row.token<=highest_&&prior==pending_.end())continue; // absent: retired
                const auto type=prior==pending_.end()?row.section:prior->section;
                if(row.section==type&&fresh&&within_cm(pose,row.position,700))accepted.push_back(row);
                else pending.push_back({row.token,type,{}});
            }else if(old->section==row.section && (within_cm(old->position,row.position,400)
                     || (fresh&&within_cm(pose,row.position,700))))accepted.push_back(row);
            else accepted.push_back(*old); // keep proven identity/location, never accept a substitution
        }
        // A newly reported item may be temporarily unverifiable, e.g. pose and
        // drop arrived on different channels. It must not pin another picked-up
        // item's old view. Commit the verified subset, including all removals.
        if(!f.drops.empty())highest_=(std::max)(highest_,f.drops.back().token);
        pending_=std::move(pending);seq_=f.revision;rows_=std::move(accepted);return true;
    }
};
}
