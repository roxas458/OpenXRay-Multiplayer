#pragma once
#include "original_cop_surge.hpp"
namespace oxrmp::stock_smart_proximity {
namespace cop=original_surge_task::cop;
// Exact CoP smart_terrain source. These three insertions preserve every
// original byte and the source lines used by other stock smart hooks.
// A negative result leaves the original solo path and timer untouched.
struct Insertion{std::size_t offset;std::uint64_t stamp;std::string_view text;};
inline constexpr std::array<Insertion,3> additions{{
    {33876,UINT64_C(0x746aaecdaf2b9970),"if level and type(level.oxrmp_smart_party_distance)=='function' then local d=level.oxrmp_smart_party_distance(self.id); if d>=0 then self.check_time=math.min(self.check_time,current_time+math.max(60,0.003*d)) end end; "},
    {34495,UINT64_C(0x5bc36035fbfab32c),"; if level and type(level.oxrmp_smart_party_distance)=='function' then local d=level.oxrmp_smart_party_distance(self.id); if d>=0 then distance=math.min(distance,d) end end"},
    {47950,UINT64_C(0xe66e44371b21fc03),"; if level and type(level.oxrmp_smart_party_distance)=='function' then local d=level.oxrmp_smart_party_distance(self.id); if d>=0 then dist_to_actor=math.min(dist_to_actor,d) end end"}
}};
inline std::optional<std::string> adapt(std::string_view source,const original_surge_task::Digest& digest){
    if(!cop::matches(cop::cover_inputs[3].pin,source,digest))return {};
    std::string out;std::size_t last=0;
    for(const auto& row:additions){
        if(row.offset<last||row.offset<16||row.offset+16>source.size()||original_surge_task::fingerprint(source.substr(row.offset-16,32))!=row.stamp)return {};
        out.append(source.data()+last,row.offset-last);out.append(row.text.data(),row.text.size());last=row.offset;
    }
    out.append(source.data()+last,source.size()-last);return out;
}
}
