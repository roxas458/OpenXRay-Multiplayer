#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

namespace oxrmp::managed_wound {
// Value-only durable shape for the pinned native condition. Neither a bone
// word nor a snapshot authorizes a hit, healing, script or stock mutation.
// A native owner must separately prove actual model/bone identity, original
// wound rows and exact current condition before capture or restoration.
inline constexpr unsigned hit_types=12,max_rows=64,max_bones=64;
inline constexpr std::uint32_t max_size_bits=0x41200000u; // IEEE754 +10.f
static_assert(sizeof(float)==sizeof(std::uint32_t)&&std::numeric_limits<float>::is_iec559,
    "native wound snapshots require exact IEEE754 binary32");
inline std::uint32_t bits(float v) noexcept{
    std::uint32_t word{};std::memcpy(&word,&v,sizeof(word));return word;
}
inline float value(std::uint32_t word) noexcept{
    float v{};std::memcpy(&v,&word,sizeof(v));return v;
}
struct Row {
    std::uint8_t bone{};
    std::array<std::uint32_t,hit_types> size_bits{};
};
inline bool operator==(const Row& a,const Row& b)noexcept{return a.bone==b.bone&&a.size_bits==b.size_bits;}
inline bool operator!=(const Row& a,const Row& b)noexcept{return !(a==b);}
struct Snapshot {
    // Stock floating accumulations observe this vector's order. Never sort
    // or merge by bone; an actual ordered readback must equal it exactly.
    std::vector<Row> rows;
    bool bleeding{};
};
inline bool operator==(const Snapshot& a,const Snapshot& b)noexcept{return a.rows==b.rows&&a.bleeding==b.bleeding;}
inline bool operator!=(const Snapshot& a,const Snapshot& b)noexcept{return !(a==b);}
inline bool valid(const Snapshot& snapshot) noexcept{
    if(snapshot.rows.size()>max_rows)return false;
    std::array<bool,max_bones> seen{};
    for(const auto& row:snapshot.rows){
        if(row.bone>=max_bones||seen[row.bone])return false;
        seen[row.bone]=true;
        bool any=false;
        // Binary32 nonnegative words are monotonic. This rejects NaNs,
        // infinities, negatives (including -0) and values > stock 10.f
        // without converting or truncating the actual saved native words.
        for(const auto word:row.size_bits)if(word>max_size_bits)return false;else any|=word!=0;
        if(!any)return false; // no empty/retired wound row masquerades as live
    }
    return true; // the independently observed stock bleeding flag is retained
}
}
