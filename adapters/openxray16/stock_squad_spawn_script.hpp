#pragma once
#include "stock_story_zone_script.hpp"
namespace oxrmp::stock_squad_spawn {
namespace cop=original_surge_task::cop;
inline constexpr cop::Pin db{2339,{{0x53,0x39,0x46,0xd8,0x74,0x18,0x76,0x77,0xc5,0xf4,0x8a,0xcc,0x38,0xeb,0xda,0xdd,0xe3,0xfc,0xa2,0xee}},UINT64_C(0x88a2e30ae85d8477)};
inline constexpr cop::Pin monster{4596,{{0xb2,0x2c,0xbc,0xf7,0xd0,0xe2,0x5f,0x21,0xe2,0xa9,0xe8,0x2c,0x9f,0x1b,0x7c,0x14,0x17,0x6f,0xb8,0xbf}},UINT64_C(0xb22633dab6fa2cd5)};
// The only extension: original authored spawn vertex registration may
// also be proved by a real same-level guest. The original host clause,
// exact assignment and both original binder consumers stay untouched.
inline constexpr std::size_t offset=19311;
inline constexpr std::uint64_t context=UINT64_C(0xf882daa2e6ef37c);
inline constexpr std::string_view suffix=" or (level and type(level.oxrmp_squad_spawn_near)=='function' and level.oxrmp_squad_spawn_near(obj.id,self.id,lv_id,gv_id))";
template<class Verify>bool dependencies(Verify&& verify){
    using namespace stock_story_zone;
    return verify("$game_scripts$","db.script",db)&&verify("$game_scripts$","se_monster.script",monster)&&
        verify("$game_scripts$","se_stalker.script",stalker_se_stalker)&&
        verify("$game_scripts$","bind_monster.script",monster_bind_monster)&&verify("$game_scripts$","xr_motivator.script",stalker_xr_motivator);
}
inline std::optional<std::string> adapt(std::string_view source,const original_surge_task::Digest& digest,bool inputs){
    if(!inputs||!cop::matches(stock_story_zone::relocate_squad_script,source,digest)||offset<16||offset+16>source.size()||
       original_surge_task::fingerprint(source.substr(offset-16,32))!=context)return {};
    std::string result(source);result.insert(offset,suffix);return result;
}
}
