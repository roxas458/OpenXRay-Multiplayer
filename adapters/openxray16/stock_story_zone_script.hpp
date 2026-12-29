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
struct Spawn{const char* latch{};const char* squad{};const char* smart{};};
struct Rule{const char* level;const char* owner;const char* zone;const char* config;const char* condition;const char* start;const char* next;unsigned lines;Pin pin;Spawn spawn{};};
inline constexpr Pin plateau{124,{{0x66,0x7b,0x22,0x84,0x03,0x91,0x42,0xfb,0xe8,0x4d,0xa8,0xa6,0xf1,0x7f,0x63,0xea,0x14,0x4a,0x7a,0x3f}},UINT64_C(0x76b36d5a3301cf63)};
inline constexpr Pin package{621,{{0xe6,0x3b,0x33,0x11,0x42,0x12,0x88,0xf5,0x85,0x6f,0xbf,0xc0,0x2b,0x80,0x45,0x8f,0x44,0xbb,0x18,0xc9}},UINT64_C(0x8499a44988343722)};
inline constexpr Pin medic{2146,{{0x47,0xdf,0x53,0xc8,0xc7,0x14,0xc6,0xac,0x05,0xe4,0x6b,0x8b,0x97,0xe1,0xaf,0xf4,0x5a,0xc0,0xcb,0x0d}},UINT64_C(0xc91f317cb448c91)};
inline constexpr Pin snag{2125,{{0x0c,0x3f,0x4a,0x50,0xb7,0x58,0x60,0x1b,0x5f,0x52,0xe0,0x0b,0x27,0xb7,0x0e,0x6d,0xd6,0xee,0x24,0x64}},UINT64_C(0xff19b4d96954b171)};
// Only current positive physical observations with pure original
// shared story flags. Actor-specific cutscenes, puzzles, health, item
// effects, exits and reversible presence states remain on their stock path.
inline constexpr Pin damaged_rooms{312,{{0x9e,0x70,0x45,0x9e,0x3d,0xfa,0xf3,0xf5,0x08,0x51,0xc1,0x35,0xe0,0xe9,0xe2,0xf1,0x4f,0x09,0x90,0x7b}},UINT64_C(0xb0aa6f25858057bb)};
inline constexpr Pin zone_labx8{1443,{{0x4d,0x1b,0xb2,0xb6,0x93,0xc9,0xa9,0xc1,0x4f,0x37,0x2e,0x4e,0xa7,0x35,0x6a,0x19,0xab,0xa1,0x82,0xe2}},UINT64_C(0xe88f76cf2b267180)};
inline constexpr Pin descr_labx8{3045,{{0x5b,0x23,0x33,0x3c,0xb8,0x4e,0x2e,0xc5,0x64,0x84,0x5f,0x2c,0xaf,0x24,0xcf,0x25,0x73,0x28,0x77,0x5e}},UINT64_C(0xb8a47b4d44574701)};
inline constexpr Pin zone_pripyat{328,{{0x63,0x86,0x3d,0x82,0x10,0x01,0x71,0xe1,0x26,0xb2,0x3c,0x5f,0x61,0xe3,0x62,0xb9,0x48,0xae,0xbd,0xa1}},UINT64_C(0x2aaa86a6b78f50c0)};
inline constexpr Pin descr_pripyat{25975,{{0x2e,0xa4,0x87,0x51,0x7f,0x32,0x87,0x0c,0xa6,0x29,0x1c,0x74,0x5b,0x5a,0x5a,0x2b,0x0e,0xcc,0x77,0x67}},UINT64_C(0x32228d56abed860d)};
inline constexpr Pin zone_zaton{621,{{0xe6,0x3b,0x33,0x11,0x42,0x12,0x88,0xf5,0x85,0x6f,0xbf,0xc0,0x2b,0x80,0x45,0x8f,0x44,0xbb,0x18,0xc9}},UINT64_C(0x8499a44988343722)};
inline constexpr Pin descr_zaton{17681,{{0x56,0x0e,0x1c,0x0d,0x9c,0xe1,0xac,0x18,0x4f,0x98,0x3f,0xb3,0xed,0xff,0x06,0xaf,0x2b,0x4f,0x89,0xf0}},UINT64_C(0xb7b1fe6716ec0ca4)};
inline constexpr Pin spawn_effects{92841,{{0xac,0x7e,0x43,0xd9,0xd2,0x90,0xe4,0xcd,0x3c,0x7a,0xf1,0x31,0xeb,0x66,0xb0,0xf8,0xf9,0xa9,0xaa,0x63}},UINT64_C(0x67fd981c414a29b0)};
struct SquadMembers{const char* section;const char* patrol;const char* faction;std::uint64_t list;};
inline constexpr std::array<SquadMembers,5> squad_members{{
    {"lx8_tushkano_lab_squad","lx8_tushkano_lab_spawn","monster_predatory_night",UINT64_C(0xad89f18442a87bd7)},
    {"lx8_tushkano_upper_squad","lx8_tushkano_upper_spawn","monster_predatory_night",UINT64_C(0xd8289cbbc10db17e)},
    {"lx8_tushkano_lift_squad","lx8_tushkano_lift_spawn","monster_predatory_night",UINT64_C(0x6be1f0235a15bc0b)},
    {"pri_b304_tushkano_5","pri_b304_monsters_smart_terrain_spawn_5","monster_predatory_night",UINT64_C(0xcd82486a4e856afe)},
    {"zat_b33_snork_second_wave","zat_b33_snork_jump_05_walk","monster_zombied_day",UINT64_C(0xc50dd10e6368e2a1)}
}};
struct SquadSource{const char* level;const char* config;Pin pin;};
inline constexpr std::array<SquadSource,3> squad_sources{{
    {"labx8","misc\\squad_descr_labx8.ltx",descr_labx8},
    {"pripyat","misc\\squad_descr_pripyat.ltx",descr_pripyat},
    {"zaton","misc\\squad_descr_zaton.ltx",descr_zaton}
}};
inline constexpr std::array<Rule,22> rules{{
    {"labx8","lx8_sr_tushkano_raid","lx8_sr_lab","scripts\\labx8\\lx8_sr_tushkano_raid.ltx","on_actor_in_zone","sr_idle@one","sr_idle@two",3,zone_labx8,{"lx8_lab_tushkano_spawn","lx8_tushkano_lab_squad","lx8_smart_terrain"}},
    {"labx8","lx8_sr_tushkano_raid","lx8_sr_upper","scripts\\labx8\\lx8_sr_tushkano_raid.ltx","on_actor_in_zone2","sr_idle@one","sr_idle@two",3,zone_labx8,{"lx8_upper_tushkano_spawn","lx8_tushkano_upper_squad","lx8_smart_terrain"}},
    {"labx8","lx8_sr_tushkano_raid","lx8_sr_lift","scripts\\labx8\\lx8_sr_tushkano_raid.ltx","on_actor_in_zone3","sr_idle@one","sr_idle@two",3,zone_labx8,{"lx8_lift_tushkano_spawn","lx8_tushkano_lift_squad","lx8_smart_terrain"}},
    {"labx8","lx8_sr_tushkano_raid","lx8_sr_lab","scripts\\labx8\\lx8_sr_tushkano_raid.ltx","on_actor_in_zone","sr_idle@two","sr_idle@three",3,zone_labx8,{"lx8_lab_tushkano_spawn","lx8_tushkano_lab_squad","lx8_smart_terrain"}},
    {"labx8","lx8_sr_tushkano_raid","lx8_sr_upper","scripts\\labx8\\lx8_sr_tushkano_raid.ltx","on_actor_in_zone2","sr_idle@two","sr_idle@three",3,zone_labx8,{"lx8_upper_tushkano_spawn","lx8_tushkano_upper_squad","lx8_smart_terrain"}},
    {"labx8","lx8_sr_tushkano_raid","lx8_sr_lift","scripts\\labx8\\lx8_sr_tushkano_raid.ltx","on_actor_in_zone3","sr_idle@two","sr_idle@three",3,zone_labx8,{"lx8_lift_tushkano_spawn","lx8_tushkano_lift_squad","lx8_smart_terrain"}},
    {"labx8","lx8_sr_tushkano_raid","lx8_sr_lab","scripts\\labx8\\lx8_sr_tushkano_raid.ltx","on_actor_in_zone","sr_idle@three","sr_idle@nil",3,zone_labx8,{"lx8_lab_tushkano_spawn","lx8_tushkano_lab_squad","lx8_smart_terrain"}},
    {"labx8","lx8_sr_tushkano_raid","lx8_sr_upper","scripts\\labx8\\lx8_sr_tushkano_raid.ltx","on_actor_in_zone2","sr_idle@three","sr_idle@nil",3,zone_labx8,{"lx8_upper_tushkano_spawn","lx8_tushkano_upper_squad","lx8_smart_terrain"}},
    {"labx8","lx8_sr_tushkano_raid","lx8_sr_lift","scripts\\labx8\\lx8_sr_tushkano_raid.ltx","on_actor_in_zone3","sr_idle@three","sr_idle@nil",3,zone_labx8,{"lx8_lift_tushkano_spawn","lx8_tushkano_lift_squad","lx8_smart_terrain"}},
    {"pripyat","pri_b304_tushkano_corridor_attack","pri_b304_tushkano_corridor_attack","scripts\\pripyat\\pri_b304_tushkano_corridor_attack.ltx","on_actor_inside","sr_idle@start","sr_idle@timer",1,zone_pripyat,{"pri_b304_tushkano_corridor_attack","pri_b304_tushkano_5","pri_b304_monsters_smart_terrain"}},
    {"zaton","zat_b33_logic","zat_b33_space_restrictor_snork_jump_05_01","scripts\\zaton\\zat_b33_logic.ltx","on_actor_in_zone1","sr_idle@zat_b33_pic_habar","",3,zone_zaton,{"zat_b33_snork_spawn_05","zat_b33_snork_second_wave","zat_b33"}},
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
    if(safety.spawn.latch){
        // Only the exact pinned, ordered, one-shot stock row. The embedded
        // function and arguments are never dispatched or evaluated here.
        const std::string literal="+"+std::string(safety.spawn.latch)+"=create_squad("+
            safety.spawn.squad+":"+safety.spawn.smart+")";
        if(text!=literal)return {};
        bool negative_latch=false;
        for(const auto& f:d.required)if(f.name==safety.spawn.latch){if(f.required)return {};negative_latch=true;}
        if(next.empty()&&!negative_latch)return {};
        d.give.push_back({safety.spawn.latch,true});return d;
    }
    if(!parse_flags(text,d.give,true)||d.give.empty())return {};
    return d;
}
// Only the two reviewed actual original scripted-monster schemes: eight
// Tushkano warning-zone/approach/return cycles, and the original Burer
// waiting/home encounter. No generic Lua function or target substitution.
struct MonsterFile{const char* level;const char* config;unsigned kind;Pin pin;};
struct MonsterAnchor{unsigned file;const char* start;const char* condition;unsigned ini_lines,logic_lines;std::uint64_t compact_stamp;};
inline constexpr std::array<MonsterFile,2> monster_files{{
    {"jupiter","scripts\\jupiter\\jup_b205_evil_tushkano.ltx",0,{11269,{{0xf5,0x30,0xb3,0x77,0x25,0x8b,0x72,0x33,0xaa,0xdb,0x93,0x50,0x2b,0x42,0x7f,0x8e,0xb8,0xee,0x5b,0x1d}},UINT64_C(0x8b5d7cc70d7d72ff)}},
    {"pripyat","scripts\\pripyat\\pri_b303_burer_01.ltx",1,{1907,{{0x36,0x6f,0x25,0x7a,0xb7,0x4a,0x97,0x76,0xd1,0x43,0x2e,0x1b,0x1d,0x9e,0x68,0xb7,0xcc,0x21,0x90,0x4b}},UINT64_C(0x6d6d9c3bb6851008)}}
}};
inline constexpr std::array<MonsterAnchor,68> monster_anchors{{
    {0,"mob_walker@eat_01","on_info",6,2,UINT64_C(0xb0f98bf6d73d3cf0)},
    {0,"mob_walker@eat_01","on_info2",6,2,UINT64_C(0x654c620549e7eef4)},
    {0,"mob_walker@attack_stairs_01","on_info",4,2,UINT64_C(0x7d28b0c9b01af00b)},
    {0,"mob_walker@attack_stairs_01","on_actor_dist_le_nvis",4,2,UINT64_C(0x4bb4bbcc161a6ea7)},
    {0,"mob_home@attack_stairs_01","on_info",6,1,UINT64_C(0x7d28b0c9b01af00b)},
    {0,"mob_walker@attack_gate_01","on_info",4,2,UINT64_C(0x4922ffae8bbd8ffc)},
    {0,"mob_walker@attack_gate_01","on_actor_dist_le_nvis",4,2,UINT64_C(0x84cbd9d45f4afa40)},
    {0,"mob_home@attack_gate_01","on_info",6,1,UINT64_C(0x4922ffae8bbd8ffc)},
    {0,"mob_walker@eat_02","on_info",5,2,UINT64_C(0xb0f98ef6d73d4209)},
    {0,"mob_walker@eat_02","on_info2",5,2,UINT64_C(0x654c650549e7f40d)},
    {0,"mob_walker@attack_stairs_02","on_info",4,2,UINT64_C(0x7d28b1c9b01af1be)},
    {0,"mob_walker@attack_stairs_02","on_actor_dist_le_nvis",4,2,UINT64_C(0x4bb4bccc161a705a)},
    {0,"mob_home@attack_stairs_02","on_info",5,1,UINT64_C(0x7d28b1c9b01af1be)},
    {0,"mob_walker@attack_gate_02","on_info",4,2,UINT64_C(0x492302ae8bbd9515)},
    {0,"mob_walker@attack_gate_02","on_actor_dist_le_nvis",4,2,UINT64_C(0x84cbdcd45f4aff59)},
    {0,"mob_home@attack_gate_02","on_info",5,1,UINT64_C(0x492302ae8bbd9515)},
    {0,"mob_walker@eat_03","on_info",5,2,UINT64_C(0xb0f98df6d73d4056)},
    {0,"mob_walker@eat_03","on_info2",5,2,UINT64_C(0x654c640549e7f25a)},
    {0,"mob_walker@attack_stairs_03","on_info",4,2,UINT64_C(0x7d28b2c9b01af371)},
    {0,"mob_walker@attack_stairs_03","on_actor_dist_le_nvis",4,2,UINT64_C(0x4bb4bdcc161a720d)},
    {0,"mob_home@attack_stairs_03","on_info",5,1,UINT64_C(0x7d28b2c9b01af371)},
    {0,"mob_walker@attack_gate_03","on_info",4,2,UINT64_C(0x492301ae8bbd9362)},
    {0,"mob_walker@attack_gate_03","on_actor_dist_le_nvis",4,2,UINT64_C(0x84cbdbd45f4afda6)},
    {0,"mob_home@attack_gate_03","on_info",5,1,UINT64_C(0x492301ae8bbd9362)},
    {0,"mob_walker@eat_04","on_info",5,2,UINT64_C(0xb0f990f6d73d456f)},
    {0,"mob_walker@eat_04","on_info2",5,2,UINT64_C(0x654c5f0549e7e9db)},
    {0,"mob_walker@attack_stairs_04","on_info",4,2,UINT64_C(0x7d28b3c9b01af524)},
    {0,"mob_walker@attack_stairs_04","on_actor_dist_le_nvis",4,2,UINT64_C(0x4bb4b6cc161a6628)},
    {0,"mob_home@attack_stairs_04","on_info",5,1,UINT64_C(0x7d28b3c9b01af524)},
    {0,"mob_walker@attack_gate_04","on_info",4,2,UINT64_C(0x4922fcae8bbd8ae3)},
    {0,"mob_walker@attack_gate_04","on_actor_dist_le_nvis",4,2,UINT64_C(0x84cbded45f4b02bf)},
    {0,"mob_home@attack_gate_04","on_info",5,1,UINT64_C(0x4922fcae8bbd8ae3)},
    {0,"mob_walker@eat_05","on_info",5,2,UINT64_C(0xb0f98ff6d73d43bc)},
    {0,"mob_walker@eat_05","on_info2",5,2,UINT64_C(0x654c5e0549e7e828)},
    {0,"mob_walker@attack_stairs_05","on_info",4,2,UINT64_C(0x7d28b4c9b01af6d7)},
    {0,"mob_walker@attack_stairs_05","on_actor_dist_le_nvis",4,2,UINT64_C(0x4bb4b7cc161a67db)},
    {0,"mob_home@attack_stairs_05","on_info",5,1,UINT64_C(0x7d28b4c9b01af6d7)},
    {0,"mob_walker@attack_gate_05","on_info",4,2,UINT64_C(0x4922fbae8bbd8930)},
    {0,"mob_walker@attack_gate_05","on_actor_dist_le_nvis",4,2,UINT64_C(0x84cbddd45f4b010c)},
    {0,"mob_home@attack_gate_05","on_info",5,1,UINT64_C(0x4922fbae8bbd8930)},
    {0,"mob_walker@eat_06","on_info",5,2,UINT64_C(0xb0f992f6d73d48d5)},
    {0,"mob_walker@eat_06","on_info2",5,2,UINT64_C(0x654c610549e7ed41)},
    {0,"mob_walker@attack_stairs_06","on_info",4,2,UINT64_C(0x7d28b5c9b01af88a)},
    {0,"mob_walker@attack_stairs_06","on_actor_dist_le_nvis",4,2,UINT64_C(0x4bb4b8cc161a698e)},
    {0,"mob_home@attack_stairs_06","on_info",5,1,UINT64_C(0x7d28b5c9b01af88a)},
    {0,"mob_walker@attack_gate_06","on_info",4,2,UINT64_C(0x4922feae8bbd8e49)},
    {0,"mob_walker@attack_gate_06","on_actor_dist_le_nvis",4,2,UINT64_C(0x84cbe0d45f4b0625)},
    {0,"mob_home@attack_gate_06","on_info",5,1,UINT64_C(0x4922feae8bbd8e49)},
    {0,"mob_walker@eat_07","on_info",5,2,UINT64_C(0xb0f991f6d73d4722)},
    {0,"mob_walker@eat_07","on_info2",5,2,UINT64_C(0x654c600549e7eb8e)},
    {0,"mob_walker@attack_stairs_07","on_info",4,2,UINT64_C(0x7d28b6c9b01afa3d)},
    {0,"mob_walker@attack_stairs_07","on_actor_dist_le_nvis",4,2,UINT64_C(0x4bb4b9cc161a6b41)},
    {0,"mob_home@attack_stairs_07","on_info",5,1,UINT64_C(0x7d28b6c9b01afa3d)},
    {0,"mob_walker@attack_gate_07","on_info",4,2,UINT64_C(0x4922fdae8bbd8c96)},
    {0,"mob_walker@attack_gate_07","on_actor_dist_le_nvis",4,2,UINT64_C(0x84cbdfd45f4b0472)},
    {0,"mob_home@attack_gate_07","on_info",5,1,UINT64_C(0x4922fdae8bbd8c96)},
    {0,"mob_walker@eat_08","on_info",5,2,UINT64_C(0xb0f994f6d73d4c3b)},
    {0,"mob_walker@eat_08","on_info2",5,2,UINT64_C(0x654c5b0549e7e30f)},
    {0,"mob_walker@attack_stairs_08","on_info",4,2,UINT64_C(0x7d28a7c9b01ae0c0)},
    {0,"mob_walker@attack_stairs_08","on_actor_dist_le_nvis",4,2,UINT64_C(0x4bb4b2cc161a5f5c)},
    {0,"mob_home@attack_stairs_08","on_info",5,1,UINT64_C(0x7d28a7c9b01ae0c0)},
    {0,"mob_walker@attack_gate_08","on_info",4,2,UINT64_C(0x492308ae8bbd9f47)},
    {0,"mob_walker@attack_gate_08","on_actor_dist_le_nvis",4,2,UINT64_C(0x84cbe2d45f4b098b)},
    {0,"mob_home@attack_gate_08","on_info",5,1,UINT64_C(0x492308ae8bbd9f47)},
    {1,"mob_walker@save","on_info",6,2,UINT64_C(0x7c29094b57072e87)},
    {1,"mob_walker@wait","on_actor_dist_le_nvis",12,5,UINT64_C(0x2c43938fa9868108)},
    {1,"mob_walker@wait","on_info",12,5,UINT64_C(0x703e3a9006d43b15)},
    {1,"mob_home@attack","on_info",8,3,UINT64_C(0x703e3a9006d43b15)}
}};
inline constexpr Pin monster_bind_monster{11503,{{0x3a,0x07,0x98,0xf1,0xf0,0x1d,0x20,0x2c,0xce,0xb4,0x2c,0x75,0x7c,0x51,0xce,0x65,0x43,0xaf,0x60,0xdd}},UINT64_C(0x6a49eef564a2f2ea)};
inline constexpr Pin monster_mob_walker{9735,{{0xbe,0xf1,0x3f,0x6d,0x19,0x1c,0x9a,0x1b,0x4e,0x41,0x0f,0xe6,0x05,0x6a,0x2f,0x65,0xc8,0x6c,0xdb,0x27}},UINT64_C(0x6b641ae86d9d0ff8)};
inline constexpr Pin monster_mob_home{5265,{{0x5d,0x46,0xe8,0xe3,0x2e,0x1a,0xe4,0x07,0x80,0x59,0x1f,0xb3,0xb0,0x71,0xf5,0x0d,0x38,0x88,0x5f,0x4c}},UINT64_C(0xa9f70376e028bcf)};
struct MonsterCheck{std::string zone;bool expected;};
struct MonsterBranch{std::string next;std::vector<MonsterCheck> checks;};
struct MonsterDescriptor{unsigned distance{};std::vector<MonsterBranch> rows;};
inline bool monster_distance(const MonsterAnchor& r){return std::string_view(r.condition)=="on_actor_dist_le_nvis";}
inline bool monster_next(std::string_view v){
    if(v.substr(0,11)!="mob_walker@"&&v.substr(0,9)!="mob_home@")return false;
    const auto offset=v.find('@');if(offset==std::string_view::npos||offset+1>=v.size()||v.size()>128)return false;
    for(char c:v.substr(offset+1))if(!info_name(c))return false;
    return true;
}
inline std::optional<MonsterDescriptor> describe_monster(const MonsterAnchor& anchor,std::string_view value){
    if(value.empty()||value.size()>512)return {};
    std::string compact;for(char c:value)if(c!=' '&&c!='\t'&&c!='\r'&&c!='\n')compact.push_back(c);
    // Compare the actual merged native INI row, not just its section name.
    if(original_surge_task::fingerprint(compact)!=anchor.compact_stamp)return {};
    std::string_view text(compact);MonsterDescriptor out;
    if(monster_distance(anchor)){
        const auto bar=text.find('|');if(bar==std::string_view::npos||!bar||bar>2)return {};
        for(char c:text.substr(0,bar)){if(c<'0'||c>'9')return {};out.distance=out.distance*10+unsigned(c-'0');}
        text.remove_prefix(bar+1);if(!out.distance||out.distance>16||!monster_next(text))return {};
        out.rows.push_back({std::string(text),{}});return out;
    }
    while(!text.empty()){
        if(out.rows.size()>=2||text.front()!='{')return {};text.remove_prefix(1);MonsterBranch branch;
        while(!text.empty()&&text.front()!='}'){
            if(branch.checks.size()>=2||(text.front()!='='&&text.front()!='!'))return {};
            const bool expected=text.front()=='=';text.remove_prefix(1);
            constexpr std::string_view prefix="actor_in_zone(";
            if(text.substr(0,prefix.size())!=prefix)return {};text.remove_prefix(prefix.size());
            const auto end=text.find(')');if(!end||end==std::string_view::npos||end>128)return {};
            const auto zone=text.substr(0,end);for(char c:zone)if(!info_name(c))return {};
            for(const auto& old:branch.checks)if(std::string_view(old.zone)==zone)return {};
            branch.checks.push_back({std::string(zone),expected});text.remove_prefix(end+1);
        }
        if(text.empty()||branch.checks.empty())return {};text.remove_prefix(1);
        const auto comma=text.find(',');const auto next=text.substr(0,comma);
        if(!monster_next(next))return {};branch.next=next;out.rows.push_back(std::move(branch));
        if(comma==std::string_view::npos)break;text.remove_prefix(comma+1);if(text.empty())return {};
    }
    return out.rows.empty()?std::nullopt:std::optional<MonsterDescriptor>(std::move(out));
}
inline constexpr std::size_t monster_distance_insertion=28056,monster_zone_insertion=23094;
inline constexpr int monster_distance_line=743,monster_zone_line=597;
inline constexpr std::size_t insertion=31200; // original line 798, before its then; no line shifts
inline constexpr std::size_t named_insertion=30281; // original line 782
inline constexpr int logic_line=798,named_logic_line=782,logic_begin=720,logic_end=817;
// Original actor0 test remains first. The additional result is read-only
// and opted into only by the actual private native body and exact stock row.
// The unmodified following stock line applies the original information and
// original switch_to_section; this adapter never performs those writes.
inline constexpr std::string_view fallback=" or (level and type(level.oxrmp_story_party_inside)=='function' and level.oxrmp_story_party_inside(npc,actor))";
// Only the original positive actor_in_zone result is extended. Negative
// stock tests still use the same boolean and preserve the original ordering.
inline constexpr std::string_view monster_zone_fallback=" or (infop.func=='actor_in_zone' and type(npc)=='userdata' and type(actor)=='userdata' and level and type(level.oxrmp_story_party_inside)=='function' and (function(ok,v) return ok and v==true end)(pcall(level.oxrmp_story_party_inside,npc,actor)))";
inline std::optional<std::string> adapt(std::string_view source,const original_surge_task::Digest& digest,bool inputs){
    if(!inputs||!matches(logic,source,digest)||insertion>=source.size()||source.substr(insertion,5)!=" then"||source.substr(named_insertion,5)!=" then"||source.substr(monster_distance_insertion,5)!=" then"||source.substr(monster_zone_insertion,5)!=" then")return {};
    std::string out(source);out.insert(insertion,fallback);out.insert(named_insertion,fallback);out.insert(monster_distance_insertion,fallback);out.insert(monster_zone_insertion,monster_zone_fallback);return out;
}
}
