#pragma once
#include "original_surge_task_adapter.hpp"
#include "original_cop_surge.hpp"
namespace oxrmp::stock_base_alarm {
using namespace original_surge_task;
struct Rule {const char* level;const char* smart;const char* zone;const char* config;cop::Pin pin;std::uint64_t section;};
// Metadata only, derived from the privately supplied original CoP configs.
inline constexpr std::array<Rule,4> rules{{
 {"jupiter","jup_a6","jup_a6_sr_noweap","scripts\\jupiter\\smart\\jup_a6.ltx",{3856,{{0xef,0xa9,0x50,0x33,0x8e,0xf9,0x04,0x52,0x53,0xf3,0x71,0x0b,0x1b,0x92,0xca,0x20,0xfa,0x25,0x95,0x5d}},UINT64_C(0x70ae7d7a7be13c03)},UINT64_C(0x7ab8230a8b0134ae)},
 {"jupiter","jup_b41","jup_b41_sr_noweap","scripts\\jupiter\\smart\\jup_b41.ltx",{1365,{{0x5a,0x8e,0x4c,0x2a,0x22,0x0f,0x24,0xb1,0x4c,0x29,0x6d,0xd6,0x9c,0x86,0x07,0x82,0x32,0x4e,0x2d,0x63}},UINT64_C(0x190e8bb05914ca73)},UINT64_C(0x7aaab02de5ef35f2)},
 {"pripyat","pri_a16","pri_a16_sr_noweap","scripts\\pripyat\\smart\\pri_a16.ltx",{3357,{{0xdd,0xc4,0x35,0x78,0x48,0x45,0xaf,0x62,0x5b,0x5c,0xaf,0xfb,0xe3,0xf5,0x61,0xe8,0x1d,0xc7,0xdf,0xb5}},UINT64_C(0x343178f6ccee2dfe)},UINT64_C(0xf049fc5370452149)},
 {"zaton","zat_stalker_base_smart","zat_a2_sr_noweap","scripts\\zaton\\smart\\zat_stalker_base_smart.ltx",{3326,{{0x7e,0x15,0x82,0x46,0x1f,0x76,0x8c,0x60,0x53,0xcb,0xc7,0xda,0x83,0x43,0xe5,0x19,0x4f,0xe1,0x85,0xae}},UINT64_C(0x91586b40b1e3fbc5)},UINT64_C(0x87fba690905b4626)}
}};
inline constexpr cop::Pin binder{2100,{{0xef,0x5a,0xbe,0x55,0xd0,0x1a,0x86,0xac,0xc2,0x9c,0xa9,0xac,0x3e,0x00,0xb6,0xaf,0xe0,0xb1,0xf5,0x95}},UINT64_C(0x8cbf6556aaecfb25)};
inline constexpr cop::Pin factory{11286,{{0xca,0xea,0x4b,0xa1,0xcd,0x80,0xaf,0xf5,0x10,0xa6,0x9a,0x20,0x36,0xc4,0xc6,0x3a,0xc5,0x41,0x9a,0xe1}},UINT64_C(0x0d6328e09f8d65d0)};
inline constexpr cop::Pin actor{5513,{{0x01,0x77,0x7d,0xd7,0x7a,0xe8,0x53,0xc6,0x37,0x4c,0x75,0xa0,0xe2,0xbf,0xb1,0x58,0x96,0x36,0xd6,0xca}},UINT64_C(0x2b900d464941cf20)};
template<class Verify>bool dependencies_current(Verify&& verify){
    return verify("$game_scripts$","smart_terrain_control.script",cop::cover_inputs[4].pin)&&
        verify("$game_scripts$","smart_terrain.script",cop::cover_inputs[3].pin)&&
        verify("$game_scripts$","_g.script",cop::cover_inputs[5].pin)&&
        verify("$game_scripts$","bind_smart_terrain.script",binder)&&
        verify("$game_scripts$","class_registrator.script",factory)&&
        verify("$game_scripts$","se_actor.script",actor);
}
inline constexpr std::size_t outside=2249,unarmed=2382;
// Original false returns only. Keep both host membership assignments and
// its weapon predicate before the new boolean; no script effect/action,
// current_smart_id substitution, new alarm, relationship write or timer.
inline constexpr std::string_view fallback="if level and type(level.oxrmp_story_party_inside)=='function' and level.oxrmp_story_party_inside(zone,db.actor) then return true end; ";
inline std::optional<std::string> adapt(std::string_view source,const Digest& digest,bool inputs){
    if(!inputs||!matches(cop::cover_inputs[4].pin,source,digest)||source.substr(outside,16)!="\t\treturn false\r\n"||source.substr(unarmed,15)!="\treturn false\r\n")return {};
    std::string out(source);out.insert(unarmed+1,fallback);out.insert(outside+2,fallback);return out;
}
}
