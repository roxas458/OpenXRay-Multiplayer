#pragma once
#include "original_cop_surge.hpp"
#include <array>
#include <string>
#include <vector>
#include <string_view>
namespace oxrmp::stock_story_zone {
using Pin=original_surge_task::cop::Pin;
using original_surge_task::cop::matches;
inline constexpr Pin logic=original_surge_task::cop::cover_inputs[0].pin;
inline constexpr Pin idle{1501,{{0x85,0x39,0x92,0x54,0xd3,0xda,0xe2,0xe7,0x51,0x39,0xaf,0x3e,0xc8,0x7f,0x00,0x73,0xf8,0x53,0xd2,0xe5}},UINT64_C(0x4f8ac1ccd11a08f9)};
inline constexpr Pin utils{22087,{{0x08,0xa1,0x3b,0x41,0x60,0xce,0xd7,0x15,0x0c,0x29,0x39,0x7e,0x33,0xbe,0x42,0xdd,0x3a,0x5c,0x03,0xe2}},UINT64_C(0xf91d80eac3ead2e9)};
// A closed stock flag-only condition. The actual owner and physical
// zone can differ for on_actor_in_zone; no arbitrary script predicate or
// effect crosses this bridge. Empty next means original no-section change.
// These are source-state safety anchors, not condition implementations.
// Both the actual signed info lists and their literal requirements are
// obtained from the mounted stock CInifile and the currently executing Lua
// row at runtime. Exact pins prevent admitting modified/script-local logic.
struct Rule{const char* level;const char* owner;const char* zone;const char* config;const char* condition;const char* start;const char* next;unsigned lines;Pin pin;};
inline constexpr Pin plateau{124,{{0x66,0x7b,0x22,0x84,0x03,0x91,0x42,0xfb,0xe8,0x4d,0xa8,0xa6,0xf1,0x7f,0x63,0xea,0x14,0x4a,0x7a,0x3f}},UINT64_C(0x76b36d5a3301cf63)};
inline constexpr Pin package{621,{{0xe6,0x3b,0x33,0x11,0x42,0x12,0x88,0xf5,0x85,0x6f,0xbf,0xc0,0x2b,0x80,0x45,0x8f,0x44,0xbb,0x18,0xc9}},UINT64_C(0x8499a44988343722)};
inline constexpr Pin medic{2146,{{0x47,0xdf,0x53,0xc8,0xc7,0x14,0xc6,0xac,0x05,0xe4,0x6b,0x8b,0x97,0xe1,0xaf,0xf4,0x5a,0xc0,0xcb,0x0d}},UINT64_C(0xc91f317cb448c91)};
inline constexpr Pin snag{2125,{{0x0c,0x3f,0x4a,0x50,0xb7,0x58,0x60,0x1b,0x5f,0x52,0xe0,0x0b,0x27,0xb7,0x0e,0x6d,0xd6,0xee,0x24,0x64}},UINT64_C(0xff19b4d96954b171)};
// Only current positive physical observations with pure original
// shared story flags. Actor-specific cutscenes, puzzles, health, item
// effects, exits and reversible presence states remain on their stock path.
inline constexpr Pin damaged_rooms{312,{{0x9e,0x70,0x45,0x9e,0x3d,0xfa,0xf3,0xf5,0x08,0x51,0xc1,0x35,0xe0,0xe9,0xe2,0xf1,0x4f,0x09,0x90,0x7b}},UINT64_C(0xb0aa6f25858057bb)};
inline constexpr std::array<Rule,11> rules{{
    {"jupiter","jup_b203_sr_zombied","jup_b203_zombied_restr_1","scripts\\jupiter\\jup_b203_sr_zombied.ltx","on_actor_in_zone","sr_idle@start","sr_idle@one",1,damaged_rooms},
    {"jupiter","jup_b203_sr_zombied","jup_b203_zombied_restr_2","scripts\\jupiter\\jup_b203_sr_zombied.ltx","on_actor_in_zone","sr_idle@one","sr_idle@nil",1,damaged_rooms},
    {"zaton","zat_b22_stalker_cop_place","zat_b22_stalker_cop_place","scripts\\zaton\\zat_b22_stalker_cop_place.ltx","on_actor_inside","sr_idle@1","sr_idle@2",1,
        {174,{{0x8f,0xa2,0xea,0xd5,0xbf,0xc9,0x3a,0x44,0xde,0xa1,0x74,0x6b,0xcd,0xaa,0x2a,0x5d,0x70,0x61,0x04,0x47}},UINT64_C(0x9a88ca5056fc9675)}},
    {"zaton","zat_b38_actor_jump_down","zat_b38_actor_jump_down","scripts\\zaton\\zat_b38_actor_jump_down.ltx","on_actor_inside","sr_idle@1","sr_idle@2",1,
        {191,{{0xe4,0x9b,0xfd,0x37,0xaf,0x4d,0xe9,0x5d,0x7e,0x1d,0xe7,0xa3,0x3f,0x51,0x4e,0xe1,0xc2,0xb9,0x35,0x2b}},UINT64_C(0x6d54c1a036cc2ff4)}},
    {"zaton","zat_b20_actor_cross_the_teleport","zat_b20_actor_cross_the_teleport","scripts\\zaton\\zat_b20_actor_cross_the_teleport.ltx","on_actor_inside","sr_idle@start","sr_idle@nil",1,plateau},
    {"jupiter","jup_b202_logic","jup_b202_logic","scripts\\jupiter\\jup_b202_logic.ltx","on_actor_inside","sr_idle@jup_b202_wait_for_actor","",5,snag},
    {"zaton","zat_b33_logic","zat_b33_logic","scripts\\zaton\\zat_b33_logic.ltx","on_actor_in_zone2","sr_idle@zat_b33_pic_habar","",3,package},
    {"zaton","zat_b22_logic","zat_b22_stalker_medic_identified","scripts\\zaton\\zat_b22_logic.ltx","on_actor_in_zone","sr_idle@2","sr_idle@6",3,medic},
    {"zaton","zat_b22_logic","zat_b22_stalker_medic_identified","scripts\\zaton\\zat_b22_logic.ltx","on_actor_in_zone","sr_idle@3","sr_idle@6",2,medic},
    {"zaton","zat_b22_logic","zat_b22_stalker_medic_identified","scripts\\zaton\\zat_b22_logic.ltx","on_actor_in_zone","sr_idle@4","sr_idle@6",2,medic},
    {"zaton","zat_b22_logic","zat_b22_stalker_medic_identified","scripts\\zaton\\zat_b22_logic.ltx","on_actor_in_zone","sr_idle@5","sr_idle@6",1,medic}
}};
inline bool named(const Rule& r)noexcept{return std::string_view(r.condition)!="on_actor_inside";}

struct Flag{std::string name;bool required{};};
using Flags=std::vector<Flag>;
struct Descriptor{Flags required,give;};
inline bool same(const Flags& a,const Flags& b)noexcept{
    if(a.size()!=b.size())return false;
    for(std::size_t i=0;i<a.size();++i)if(a[i].name!=b[i].name||a[i].required!=b[i].required)return false;
    return true;
}
inline bool same(const Descriptor& a,const Descriptor& b)noexcept{return same(a.required,b.required)&&same(a.give,b.give);}
inline bool info_name(char c)noexcept{return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_';}
inline bool parse_flags(std::string_view text,Flags& out,bool effects){
    while(!text.empty()){
        const char sign=text.front();text.remove_prefix(1);
        if(sign!='+'&&(sign!='-'||effects))return false;
        std::size_t n=0;while(n<text.size()&&info_name(text[n]))++n;
        if(!n||n>128||out.size()>=8)return false;
        const auto token=text.substr(0,n);
        for(const auto& f:out)if(std::string_view(f.name)==token)return false;
        out.push_back({std::string(token),sign=='+'});text.remove_prefix(n);
    }
    return true;
}
inline std::optional<Descriptor> describe(const Rule& safety,std::string_view raw){
    if(raw.empty()||raw.size()>2048)return {};
    std::string compact;for(char c:raw)if(c!=' '&&c!='\t'&&c!='\r'&&c!='\n')compact.push_back(c);
    std::string_view text(compact);Descriptor d;
    if(named(safety)){
        const auto n=text.find('|');
        if(n==std::string_view::npos||text.substr(0,n)!=safety.zone)return {};
        text.remove_prefix(n+1);
    }
    // Stock parse_condlist extracts braces before interpreting the destination;
    // these two active restrictors place the signed check AFTER the state name.
    // Accept only the complete fixed destination at that boundary, never two
    // destinations or an empty check; the parsed Lua row must still agree.
    const std::string_view next(safety.next);
    const bool target_first=!next.empty()&&text.size()>next.size()&&
        text.compare(0,next.size(),next)==0&&text[next.size()]=='{';
    if(target_first)text.remove_prefix(next.size());
    if(!text.empty()&&text.front()=='{'){
        const auto n=text.find('}');
        if(n==std::string_view::npos||!parse_flags(text.substr(1,n-1),d.required,false)||d.required.empty())return {};
        text.remove_prefix(n+1);
    }
    const auto effect=text.find('%');
    if(effect==std::string_view::npos||text.substr(0,effect)!=(target_first?std::string_view{}:next)||text.back()!='%')return {};
    text.remove_prefix(effect+1);if(text.empty())return {};text.remove_suffix(1);
    if(!parse_flags(text,d.give,true)||d.give.empty())return {};
    return d;
}
inline constexpr std::size_t insertion=31200; // original line 798, before its then; no line shifts
inline constexpr std::size_t named_insertion=30281; // original line 782
inline constexpr int logic_line=798,named_logic_line=782,logic_begin=720,logic_end=817;
// Original actor0 test remains first. The additional result is read-only
// and opted into only by the actual private native body and exact stock row.
// The unmodified following stock line applies the original information and
// original switch_to_section; this adapter never performs those writes.
inline constexpr std::string_view fallback=" or (level and type(level.oxrmp_story_party_inside)=='function' and level.oxrmp_story_party_inside(npc,actor))";
inline std::optional<std::string> adapt(std::string_view source,const original_surge_task::Digest& digest,bool inputs){
    if(!inputs||!matches(logic,source,digest)||insertion>=source.size()||source.substr(insertion,5)!=" then"||source.substr(named_insertion,5)!=" then")return {};
    std::string out(source);out.insert(insertion,fallback);out.insert(named_insertion,fallback);return out;
}
}
