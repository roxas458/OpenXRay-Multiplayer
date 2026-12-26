#pragma once
// Pinned CoP level.env_mod: consecutive uncompressed native chunks, optional
// first version word, 19 scalar floats and (v16) the stock usage flags.
// Local asset only. Validate the entire container before stock load reads it.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <vector>
namespace oxrmp::level_env_modifiers {
constexpr std::size_t max_rows=4096,max_bytes=512*1024;
struct Row {std::size_t offset,size;};
struct Layout {std::uint32_t version=0x15;std::vector<Row> rows;};
inline std::uint32_t u32(const std::uint8_t* p) noexcept{
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
inline float scalar(const std::uint8_t* p) noexcept{
    const auto bits=u32(p);float f{};static_assert(sizeof f==sizeof bits,"CoP binary32");std::memcpy(&f,&bits,sizeof f);return f;
}
inline std::optional<Layout> scan(const void* bytes,std::size_t length){
    if(length>max_bytes||(!bytes&&length))return {};
    const auto* p=static_cast<const std::uint8_t*>(bytes);Layout out;
    std::size_t cursor=0;std::uint32_t next=0;
    while(cursor<length){
        if(length-cursor<8)return {};
        const auto id=u32(p+cursor),size=u32(p+cursor+4);cursor+=8;
        if(id!=next||size>length-cursor||!size)return {}; // stock sparse/compressed chunks are not admitted
        if(id==0&&size==4){
            const auto version=u32(p+cursor);if(version!=0x15&&version!=0x16)return {};
            out.version=version;
        }else{
            const auto expected=19u*4u+(out.version>=0x16?2u:0u);
            if(size!=expected||out.rows.size()>=max_rows)return {};
            for(unsigned k=0;k<19;++k){const auto f=scalar(p+cursor+4*k);if(!std::isfinite(f)||std::abs(f)>1000000.f)return {};}
            // Radius and power bound actual stock lerp denominator and distance.
            if(scalar(p+cursor+12)<0.f||scalar(p+cursor+16)<0.f)return {};
            // The original Flags16 may contain unused bits; stock sum only reads its six defined masks.
            out.rows.push_back({cursor,size});
        }
        cursor+=size;++next;
    }
    return out;
}
}
