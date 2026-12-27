#pragma once
#include "original_cop_surge.hpp"
#include <array>
#include <string_view>
namespace oxrmp::stock_story_zone {
using Pin=original_surge_task::cop::Pin;
using original_surge_task::cop::matches;
inline constexpr Pin logic=original_surge_task::cop::cover_inputs[0].pin;
inline constexpr Pin idle{1501,{{0x85,0x39,0x92,0x54,0xd3,0xda,0xe2,0xe7,0x51,0x39,0xaf,0x3e,0xc8,0x7f,0x00,0x73,0xf8,0x53,0xd2,0xe5}},UINT64_C(0x4f8ac1ccd11a08f9)};
inline constexpr Pin utils{22087,{{0x08,0xa1,0x3b,0x41,0x60,0xce,0xd7,0x15,0x0c,0x29,0x39,0x7e,0x33,0xbe,0x42,0xdd,0x3a,0x5c,0x03,0xe2}},UINT64_C(0xf91d80eac3ead2e9)};
struct Rule{const char* zone;const char* config;const char* start;const char* next;const char* required;const char* give;Pin pin;};
// Original one-condition sr_idle states advancing the disappearance quest.
// Both destinations are empty sr_idle sections. No teleport, cutscene,
// inventory, actor damage, outside check or arbitrary script effect.
inline constexpr std::array<Rule,2> rules{{
    {"zat_b22_stalker_cop_place","scripts\\zaton\\zat_b22_stalker_cop_place.ltx","sr_idle@1","sr_idle@2","zat_b38_disappearance_stalkers_meet_cop_24h_past_give","zat_b22_stalker_cop_place",
        {174,{{0x8f,0xa2,0xea,0xd5,0xbf,0xc9,0x3a,0x44,0xde,0xa1,0x74,0x6b,0xcd,0xaa,0x2a,0x5d,0x70,0x61,0x04,0x47}},UINT64_C(0x9a88ca5056fc9675)}},
    {"zat_b38_actor_jump_down","scripts\\zaton\\zat_b38_actor_jump_down.ltx","sr_idle@1","sr_idle@2","zat_b38_disappearance_stalkers_get_out_from_den_of_the_bloodsucker_give","zat_b38_actor_jump_down",
        {191,{{0xe4,0x9b,0xfd,0x37,0xaf,0x4d,0xe9,0x5d,0x7e,0x1d,0xe7,0xa3,0x3f,0x51,0x4e,0xe1,0xc2,0xb9,0x35,0x2b}},UINT64_C(0x6d54c1a036cc2ff4)}}
}};
inline const Rule* rule(std::string_view name)noexcept{for(const auto& r:rules)if(name==r.zone)return &r;return nullptr;}
inline constexpr std::size_t insertion=31200; // original line 798, before its then; no line shifts
inline constexpr int logic_line=798,logic_begin=720,logic_end=817;
// Original actor0 test remains first. The additional result is read-only
// and opted into only by the actual private native body and exact stock row.
// The unmodified following stock line applies the original information and
// original switch_to_section; this adapter never performs those writes.
inline constexpr std::string_view fallback=" or (level and type(level.oxrmp_story_party_inside)=='function' and level.oxrmp_story_party_inside(npc,actor))";
inline std::optional<std::string> adapt(std::string_view source,const original_surge_task::Digest& digest,bool inputs){
    if(!inputs||!matches(logic,source,digest)||insertion>=source.size()||source.substr(insertion,5)!=" then")return {};
    std::string out(source);out.insert(insertion,fallback);return out;
}
}
