#pragma once
#include "stock_story_zone_script.hpp"
namespace oxrmp::stock_corpse_cleanup {
namespace cop=original_surge_task::cop;
inline constexpr cop::Pin manager{6109,{{0x9e,0x58,0x64,0x57,0x99,0xbf,0xc4,0xa8,0x9d,0x54,0xc7,0x00,0x3f,0x51,0x4a,0x61,0xae,0x93,0x1f,0x66}},UINT64_C(0xdc88fa532ecb047b)};
inline constexpr std::size_t offset=1240;
inline constexpr std::uint64_t context=UINT64_C(0x99beb63ce3c4158d);
// Keep stock selection, overflow age/death time, protection, release and
// table removal. Only its distance is reduced to the nearest actual party
// member; zero means retain while a confirmed party view is unavailable.
inline constexpr std::string_view suffix="; if level and type(level.oxrmp_corpse_party_distance)=='function' then local d=level.oxrmp_corpse_party_distance(object.id); if d>=0 then distance_to_body=math.min(distance_to_body,d) end end";
template<class Verify>bool dependencies(Verify&& verify){
    return verify("$game_scripts$","xr_motivator.script",stock_story_zone::stalker_xr_motivator);
}
inline std::optional<std::string> adapt(std::string_view source,const original_surge_task::Digest& digest,bool inputs){
    if(!inputs||!cop::matches(manager,source,digest)||offset<16||offset+16>source.size()||original_surge_task::fingerprint(source.substr(offset-16,32))!=context)return {};
    std::string result(source);result.insert(offset,suffix);return result;
}
}
