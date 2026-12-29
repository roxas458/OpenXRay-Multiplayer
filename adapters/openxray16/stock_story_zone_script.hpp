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
struct Relocate{const char* latch{};const char* squad{};const char* patrol{};const char* member{};const char* prereq{};};
struct Rule{const char* level;const char* owner;const char* zone;const char* config;const char* condition;const char* start;const char* next;unsigned lines;Pin pin;Spawn spawn{};const char* anomaly{};Relocate relocate{};unsigned occupancy{};std::uint64_t row_stamp{};};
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
// These are the only original physical-entry enable_anomaly triggers.
// Their stock 15-second disable/re-arm lifecycle belongs to the host Lua.
inline constexpr std::array<Rule,2> anomaly_rules{{
    {"pripyat","pri_b302_logic","pri_b302_logic","scripts\\pripyat\\pri_b302_logic.ltx","on_actor_inside","sr_idle@2","sr_idle@3",1,
      {235,{{0xf7,0x8d,0xcf,0xec,0xb4,0x71,0xf8,0xd8,0x8d,0xdb,0xce,0x4f,0x34,0x71,0x6e,0x40,0x2f,0x90,0x04,0x06}},UINT64_C(0xd0df8c86e7aa0bf2)}, {},"pri_b302_electric_ball"},
    {"pripyat","pri_b302_logic_2","pri_b302_logic_2","scripts\\pripyat\\pri_b302_logic_2.ltx","on_actor_inside","sr_idle@2","sr_idle@3",1,
      {237,{{0x2c,0xa2,0xa5,0x4c,0x43,0x98,0xfc,0x00,0x7a,0xee,0x64,0xfd,0x42,0x21,0xfa,0xe5,0xa5,0xf8,0xd4,0x7a}},UINT64_C(0x702ef9038053d005)}, {},"pri_b302_electric_ball_2"}
}};
// Original Gluhar missing-hunter group rendezvous. No player teleport.
inline constexpr std::array<Rule,1> relocation_rules{{
    {"zaton","zat_b38_hunter_point_zone","zat_b38_hunter_point_zone","scripts\\zaton\\zat_b38_hunter_point_zone.ltx","on_actor_inside","sr_idle@wait","sr_idle@timer",1,
      {1015,{{0x6f,0xb1,0x40,0xba,0x11,0xf9,0x42,0x3d,0xac,0xb7,0xb2,0x1a,0xfe,0xb0,0x13,0x41,0x1b,0xe7,0x66,0xf5}},UINT64_C(0x41592715716911de)}, {},nullptr,
      {"zat_b38_lair_started","zat_b38_stalker_cop_squad","zat_b38_research_first_hall_walk","zat_b38_stalker_cop","zat_b38_disappearance_stalkers_find_to_be_missing_hunter_give_task"}}
}};
inline constexpr Pin relocate_squad_script{36167,{{0xd0,0xec,0xe9,0xf3,0xc1,0x92,0x53,0xd6,0xc3,0xb6,0xfe,0x75,0x5c,0xf0,0x8b,0x09,0x7d,0xbd,0x16,0x40}},UINT64_C(0xdfbfadbdfcb3d350)};
// Only these three mounted original occupancy state machines. Entry is ANY;
// original exit requires ALL verified party members outside the exact authored
// exit shape (the department store deliberately uses a different restrictor).
inline constexpr Pin occupancy_file_0{218,{{0xcd,0x26,0xd0,0x73,0xc9,0xb4,0x89,0xda,0xe1,0x21,0x1e,0x32,0x24,0x9e,0x46,0x0d,0xfe,0x0c,0x1d,0xe6}},UINT64_C(0xc3bdf1927448a44f)};
inline constexpr Pin occupancy_file_1{996,{{0xc4,0x00,0x9f,0x63,0x21,0x79,0x5d,0xf2,0x50,0xb1,0x0b,0x69,0xf0,0x74,0x65,0xca,0x96,0x9f,0xfa,0xdb}},UINT64_C(0x8acb2634b4af4179)};
inline constexpr Pin occupancy_file_2{294,{{0xc1,0xdf,0x6f,0x01,0xe5,0x3f,0x4b,0xc3,0xcd,0xc1,0x2f,0x52,0x71,0x7e,0xd3,0xb4,0x23,0x93,0x89,0x57}},UINT64_C(0x3acac50970f11f88)};
inline constexpr std::array<Rule,6> occupancy_rules{{
    {"pripyat","pri_b304_store_hall","pri_b304_store_hall",R"(scripts\pripyat\pri_b304_store_hall.ltx)","on_actor_inside","sr_idle@out","sr_idle@in",1,occupancy_file_0,{},nullptr,{},1,UINT64_C(0x78115f8ab9dfcdfe)},
    {"pripyat","pri_b304_store_hall","pri_b304_actor_run_away",R"(scripts\pripyat\pri_b304_store_hall.ltx)","on_actor_not_in_zone","sr_idle@in","sr_idle@out",1,occupancy_file_0,{},nullptr,{},1,UINT64_C(0xd29023200e1ea223)},
    {"jupiter","jup_b4_monolit_logic_2","jup_b4_space_restrictor",R"(scripts\jupiter\jup_b4_monolit_logic_2.ltx)","on_actor_in_zone","sr_idle@1","sr_idle@2",1,occupancy_file_1,{},nullptr,{},2,UINT64_C(0xa704d296974cd364)},
    {"jupiter","jup_b4_monolit_logic_2","jup_b4_space_restrictor",R"(scripts\jupiter\jup_b4_monolit_logic_2.ltx)","on_actor_not_in_zone","sr_idle@2","sr_idle@1",7,occupancy_file_1,{},nullptr,{},2,UINT64_C(0x114e3ae8ec9e85bb)},
    {"zaton","zat_b18_sr_actor_in_zone_noah_quest","zat_b18_sr_actor_in_zone_noah_quest",R"(scripts\zaton\zat_b18_sr_actor_in_zone_noah_quest.ltx)","on_actor_inside","sr_idle@out","sr_idle@in",1,occupancy_file_2,{},nullptr,{},3,UINT64_C(0x79b186586cd57732)},
    {"zaton","zat_b18_sr_actor_in_zone_noah_quest","zat_b18_sr_actor_in_zone_noah_quest",R"(scripts\zaton\zat_b18_sr_actor_in_zone_noah_quest.ltx)","on_actor_outside","sr_idle@in","sr_idle@out",2,occupancy_file_2,{},nullptr,{},3,UINT64_C(0x8a9bc6dcbe1706c4)}
}};
struct OccupancySection{unsigned file;const char* name;unsigned lines;std::uint64_t stamp;};
inline constexpr std::array<OccupancySection,13> occupancy_sections{{
    {1,"logic",1,UINT64_C(0x88bad8e90814fe29)},
    {1,"sr_idle@out",1,UINT64_C(0x9bb724c09b81f8aa)},
    {1,"sr_idle@in",1,UINT64_C(0x80767cec526a72cb)},
    {2,"logic",1,UINT64_C(0x408d606e5b681428)},
    {2,"sr_idle@1",1,UINT64_C(0xecffdd7a8048f8a8)},
    {2,"sr_idle@2",7,UINT64_C(0x7cef37d26283a2f9)},
    {2,"sr_idle@duty",1,UINT64_C(0x2ad19a09cb64d1af)},
    {2,"sr_idle@freedom",1,UINT64_C(0xd5b9ea6a192cc093)},
    {2,"sr_idle@nill",0,UINT64_C(0xcbf29ce484222325)},
    {3,"logic",1,UINT64_C(0x88bad8e90814fe29)},
    {3,"sr_idle@out",1,UINT64_C(0x91ded83b965da8c6)},
    {3,"sr_idle@in",2,UINT64_C(0xc85428c2eb5701d0)},
    {3,"sr_idle@nil",0,UINT64_C(0xcbf29ce484222325)}
}};
inline constexpr auto all_rules=[](){std::array<Rule,rules.size()+anomaly_rules.size()+relocation_rules.size()+occupancy_rules.size()> all{};std::size_t n=0;
    for(const auto& row:rules)all[n++]=row;for(const auto& row:anomaly_rules)all[n++]=row;for(const auto& row:relocation_rules)all[n++]=row;for(const auto& row:occupancy_rules)all[n++]=row;return all;}();
inline bool named(const Rule& r)noexcept{return std::string_view(r.condition)!="on_actor_inside"&&std::string_view(r.condition)!="on_actor_outside";}

inline bool exit_rule(const Rule& r)noexcept{return r.occupancy&&(std::string_view(r.condition)=="on_actor_outside"||std::string_view(r.condition)=="on_actor_not_in_zone");}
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
    if(safety.occupancy&&original_surge_task::fingerprint(compact)!=safety.row_stamp)return {};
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
    if(safety.occupancy&&!next.empty()&&text==next)return d; // exact pinned no-effect entry
    const auto effect=text.find('%');
    if(effect==std::string_view::npos||text.substr(0,effect)!=(target_first?std::string_view{}:next)||text.back()!='%')return {};
    text.remove_prefix(effect+1);if(text.empty())return {};text.remove_suffix(1);
    if(safety.anomaly){
        if(named(safety)||!d.required.empty()||next!="sr_idle@3")return {};
        const std::string literal=std::string("=enable_anomaly(")+safety.anomaly+")";
        return text==literal?std::optional<Descriptor>(std::move(d)):std::nullopt;
    }
    if(safety.relocate.latch){
        if(named(safety)||!d.required.empty()||next!="sr_idle@timer")return {};
        const auto& r=safety.relocate;
        const std::string literal=std::string("+")+r.latch+"=teleport_squad("+r.squad+":"+r.patrol+":1)";
        if(text!=literal)return {};d.give.push_back({r.latch,true});return d;
    }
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
    if(safety.occupancy){if(!parse_flags(text,d.give,false)||d.give.empty())return {};return d;}
    if(!parse_flags(text,d.give,true)||d.give.empty())return {};
    return d;
}
// Reviewed original pure monster scheme transitions from nineteen mounted
// configurations. Each active merged section/condition is independently
// pinned: not a generic actor substitution, AI override or effect dispatcher.
struct MonsterFile{const char* level;const char* config;unsigned kind;Pin pin;};
struct MonsterAnchor{unsigned file;const char* start;const char* condition;unsigned ini_lines,logic_lines;std::uint64_t compact_stamp;};
inline constexpr std::array<MonsterFile,19> monster_files{{
    {"jupiter","scripts\\jupiter\\jup_b205_evil_tushkano.ltx",0,{11269,{{0xf5,0x30,0xb3,0x77,0x25,0x8b,0x72,0x33,0xaa,0xdb,0x93,0x50,0x2b,0x42,0x7f,0x8e,0xb8,0xee,0x5b,0x1d}},UINT64_C(0x8b5d7cc70d7d72ff)}},
    {"pripyat","scripts\\pripyat\\pri_b303_burer_01.ltx",1,{1907,{{0x36,0x6f,0x25,0x7a,0xb7,0x4a,0x97,0x76,0xd1,0x43,0x2e,0x1b,0x1d,0x9e,0x68,0xb7,0xcc,0x21,0x90,0x4b}},UINT64_C(0x6d6d9c3bb6851008)}},
    {"jupiter","scripts\\jupiter\\jup_b203_tushkano_room_1.ltx",0,{1230,{{0x4f,0x8a,0x73,0xf7,0xf1,0x94,0x09,0xc9,0x98,0x01,0xac,0xbb,0x26,0x22,0xd8,0xc9,0x65,0x91,0x59,0x71}},UINT64_C(0xf60e9b06bccca053)}},
    {"jupiter","scripts\\jupiter\\jup_b203_tushkano_room_2.ltx",0,{1227,{{0x59,0x83,0x4c,0xc0,0x9f,0x50,0xf1,0x9c,0xc7,0xf1,0xe3,0x1c,0x4e,0xcf,0xaa,0xbc,0x6d,0xd9,0x3c,0x3a}},UINT64_C(0x918d499249c5f786)}},
    {"jupiter","scripts\\jupiter\\jup_b203_tushkano_room_3.ltx",0,{1836,{{0xf2,0xf6,0x90,0x32,0xe2,0x38,0xfb,0xf5,0x07,0x5d,0x39,0x85,0x21,0x09,0x73,0x89,0xa2,0x4c,0x2e,0x3a}},UINT64_C(0x80189fbb66242fcf)}},
    {"jupiter","scripts\\jupiter\\jup_b205_burer.ltx",1,{645,{{0xa9,0xd7,0xb6,0x22,0xea,0x2d,0xf1,0x79,0x25,0xb1,0xf5,0x51,0x37,0x89,0x1d,0x4e,0x4a,0xb2,0xfb,0x53}},UINT64_C(0x8134a0e8e90a62cc)}},
    {"jupiter","scripts\\jupiter\\jup_b212_chimera_logic.ltx",3,{1587,{{0x9b,0xe4,0x6c,0x1e,0x0f,0x8d,0x2d,0x7f,0x4a,0x16,0x85,0x84,0xe7,0x3d,0x7f,0xdf,0xd9,0xc7,0xd4,0xb0}},UINT64_C(0x14b547846b82cbeb)}},
    {"labx8","scripts\\labx8\\lx8_snork_1_jump.ltx",2,{951,{{0x71,0x8b,0xb9,0x2e,0x8e,0xae,0xaf,0x0c,0x95,0x2c,0xfe,0x95,0x87,0xe0,0x93,0x18,0x0c,0x34,0xc7,0xbc}},UINT64_C(0xcc951ffaefc9895c)}},
    {"labx8","scripts\\labx8\\lx8_snork_2_jump.ltx",2,{1133,{{0x10,0xd7,0x92,0x1b,0x54,0xd7,0x82,0x01,0xc5,0x00,0x46,0x49,0x44,0xbc,0x07,0x23,0xc7,0x2c,0x30,0xa6}},UINT64_C(0xbf6090047cda0c2b)}},
    {"labx8","scripts\\labx8\\lx8_snork_down.ltx",2,{799,{{0xeb,0x9c,0x26,0xeb,0x61,0x40,0x64,0xec,0xf6,0x3f,0x07,0x10,0xae,0x65,0xb0,0x22,0xa6,0x68,0xa4,0xd2}},UINT64_C(0xd64712d479961abf)}},
    {"labx8","scripts\\labx8\\lx8_tushkano_1.ltx",0,{2590,{{0x35,0xd7,0x0f,0xa5,0x52,0x0d,0x0f,0x71,0xd8,0xce,0xa0,0x9c,0xe0,0x48,0x4b,0x1e,0x61,0xc2,0xf0,0x2e}},UINT64_C(0x3c26d9142874a286)}},
    {"pripyat","scripts\\pripyat\\pri_b301_monsters.ltx",2,{16428,{{0x99,0x8b,0x7c,0x64,0x7e,0xeb,0xfe,0xb7,0x59,0xcc,0x4d,0x34,0xf3,0x85,0x71,0x18,0x30,0x09,0x22,0xf9}},UINT64_C(0xb56c0e71e9f30883)}},
    {"jupiter_underground","scripts\\underpass\\pas_b400_elevator_monsters.ltx",2,{1103,{{0xae,0x63,0xcf,0x14,0x97,0xaf,0x75,0x56,0x4b,0xbf,0xd5,0x06,0xe4,0x6b,0xd3,0x5d,0x1f,0x5e,0x70,0xc9}},UINT64_C(0xd9f09f8a83d0a061)}},
    {"jupiter_underground","scripts\\underpass\\pas_b400_track_monsters.ltx",2,{1708,{{0x59,0x98,0x73,0xc3,0xee,0x64,0x35,0x96,0x4a,0xaa,0xbf,0x1b,0xed,0x6e,0x26,0xbc,0x01,0x39,0xdd,0x9e}},UINT64_C(0x59fbb2ad77e2877)}},
    {"jupiter_underground","scripts\\underpass\\pas_b400_tunnel_monsters.ltx",2,{8472,{{0x00,0x6d,0x86,0x64,0xcb,0x65,0x0d,0xb1,0x98,0x87,0xee,0x51,0x26,0x2a,0x3f,0xcc,0x39,0x5c,0x01,0xfe}},UINT64_C(0xf0813d469ce30427)}},
    {"zaton","scripts\\zaton\\zat_a23_giant.ltx",4,{637,{{0x90,0xfd,0x01,0x25,0xa5,0xd6,0x60,0x76,0x4d,0x29,0xa0,0xc7,0x3c,0x9c,0x35,0x0d,0x46,0xe9,0x2c,0xf0}},UINT64_C(0xa30c4963e50239ff)}},
    {"zaton","scripts\\zaton\\zat_b18_dog_noah.ltx",6,{3107,{{0xd8,0x0e,0xd8,0xdb,0xd1,0x8a,0x18,0xe1,0xf9,0x37,0xbf,0xd0,0x24,0x8d,0x93,0xeb,0x99,0xe1,0x31,0xe1}},UINT64_C(0x1b088d766a537ce9)}},
    {"zaton","scripts\\zaton\\zat_b33_snork_jump.ltx",2,{5593,{{0xf3,0xe9,0x0d,0xec,0x35,0xc5,0x63,0x7c,0x84,0xe7,0x18,0x38,0x9b,0x89,0xf2,0x91,0x32,0xce,0xa2,0x90}},UINT64_C(0x89b54a931dc27d63)}},
    {"zaton","scripts\\zaton\\zat_b42_controller.ltx",5,{779,{{0x4e,0xd9,0x3b,0x80,0x1e,0xbc,0x8d,0xdc,0xe4,0xe8,0xc7,0xbc,0x29,0xaf,0x43,0x69,0x67,0xdd,0xd9,0x5e}},UINT64_C(0x96fe22e221a89c7b)}}
}};
inline constexpr std::array<MonsterAnchor,133> monster_anchors{{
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
    {1,"mob_home@attack","on_info",8,3,UINT64_C(0x703e3a9006d43b15)},
    {2,"mob_home@tushkano_1","on_info",6,1,UINT64_C(0x56929a35b586617e)},
    {2,"mob_home@tushkano_1_1","on_info",6,1,UINT64_C(0x294eaebfb5471c62)},
    {2,"mob_home@tushkano_2","on_info",6,1,UINT64_C(0x4bdde535aee1f5ef)},
    {2,"mob_home@tushkano_2_1","on_info",6,1,UINT64_C(0x294eadbfb5471aaf)},
    {3,"mob_home@tushkano_1","on_info",6,1,UINT64_C(0x56929a35b586617e)},
    {3,"mob_home@tushkano_1_1","on_info",6,1,UINT64_C(0x294eaebfb5471c62)},
    {3,"mob_home@tushkano_2","on_info",6,1,UINT64_C(0x4bdde535aee1f5ef)},
    {3,"mob_home@tushkano_2_1","on_info",6,1,UINT64_C(0x294eadbfb5471aaf)},
    {4,"mob_home@tushkano_1","on_info",6,1,UINT64_C(0x56929a35b586617e)},
    {4,"mob_home@tushkano_1_1","on_info",6,1,UINT64_C(0x294eaebfb5471c62)},
    {4,"mob_home@tushkano_2","on_info",6,1,UINT64_C(0x4bdde535aee1f5ef)},
    {4,"mob_home@tushkano_2_1","on_info",6,1,UINT64_C(0x294eadbfb5471aaf)},
    {4,"mob_home@tushkano_3","on_info",6,1,UINT64_C(0x4568cc35abd9ad34)},
    {4,"mob_home@tushkano_3_1","on_info",6,1,UINT64_C(0x294eacbfb54718fc)},
    {5,"mob_walker@passive","on_info2",7,2,UINT64_C(0xedb174794df5fa96)},
    {6,"mob_walker@selector","on_info",3,2,UINT64_C(0xd36475b878ff904c)},
    {6,"mob_walker@selector","on_info2",3,2,UINT64_C(0x15e05249f7f0e94e)},
    {6,"mob_walker@going","on_info",3,2,UINT64_C(0xe05ebe5749b2bbf4)},
    {6,"mob_home@01","on_info",5,2,UINT64_C(0x2fbfaf1d5ebe8061)},
    {6,"mob_home@02","on_info",6,2,UINT64_C(0x2fbfaf1d5ebe8061)},
    {6,"mob_home@cheat","on_info",7,1,UINT64_C(0xe65cde52ee529d79)},
    {7,"mob_walker@stay","on_actor_in_zone",4,1,UINT64_C(0xb192f6fa39f5e69)},
    {8,"mob_walker@jump","on_info",6,2,UINT64_C(0x83a48d06ff54d4f5)},
    {8,"mob_walker@jump","on_info2",6,2,UINT64_C(0x8ecd4b7cdc523b87)},
    {9,"mob_walker@wait","on_info",5,2,UINT64_C(0x51da730bf5485272)},
    {9,"mob_walker@wait","on_info2",5,2,UINT64_C(0x8ecd4b7cdc523b87)},
    {10,"mob_home@tushkano_1_1","on_info",7,1,UINT64_C(0x3412e8aa058c37f1)},
    {10,"mob_home@tushkano_11_1","on_info",6,1,UINT64_C(0x24e1d778caf4b556)},
    {10,"mob_home@tushkano_1_2","on_info",7,1,UINT64_C(0x3412e5aa058c32d8)},
    {10,"mob_home@tushkano_11_2","on_info",6,1,UINT64_C(0x24e1d678caf4b3a3)},
    {10,"mob_home@tushkano_1_3","on_info",7,1,UINT64_C(0x3412e6aa058c348b)},
    {10,"mob_home@tushkano_11_3","on_info",6,1,UINT64_C(0x24e1d578caf4b1f0)},
    {10,"mob_home@tushkano_1_4","on_info",7,1,UINT64_C(0x3412ebaa058c3d0a)},
    {10,"mob_home@tushkano_11_4","on_info",6,1,UINT64_C(0x24e1dc78caf4bdd5)},
    {11,"mob_home@spawn_1","on_info2",6,3,UINT64_C(0xa39724ab01fb7f14)},
    {11,"mob_home@spawn_1","on_info3",6,3,UINT64_C(0x8758e7d58e46d93a)},
    {11,"mob_home@spawn_2","on_info2",6,3,UINT64_C(0xa39727ab01fb842d)},
    {11,"mob_home@spawn_2","on_info3",6,3,UINT64_C(0x8758e6d58e46d787)},
    {11,"mob_home@spawn_3","on_info2",6,3,UINT64_C(0xa39726ab01fb827a)},
    {11,"mob_home@spawn_3","on_info3",6,3,UINT64_C(0x8758e5d58e46d5d4)},
    {11,"mob_home@spawn_4","on_info2",6,3,UINT64_C(0xa39721ab01fb79fb)},
    {11,"mob_home@spawn_4","on_info3",6,3,UINT64_C(0x8758e4d58e46d421)},
    {11,"mob_home@spawn_5","on_info2",6,3,UINT64_C(0xa39720ab01fb7848)},
    {11,"mob_home@spawn_5","on_info3",6,3,UINT64_C(0x8758e3d58e46d26e)},
    {12,"mob_home@pas_b400_snork_elevator_4","on_info",5,1,UINT64_C(0x1bfa222041b36c77)},
    {13,"mob_walker@snork_track_2_1_wait","on_info2",7,2,UINT64_C(0x247833b3f9dad944)},
    {13,"mob_walker@snork_track_2_2_wait","on_info2",7,2,UINT64_C(0x4b9557510f852f45)},
    {14,"mob_walker@snork_tunnel_2_walk","on_info",7,2,UINT64_C(0xa19e015f9973abe7)},
    {14,"mob_walker@snork_tunnel_3_1_walk","on_info",5,1,UINT64_C(0x3df39ae342886b3a)},
    {14,"mob_walker@snork_tunnel_3_2_walk","on_info",5,1,UINT64_C(0xa274283df5e98525)},
    {14,"mob_walker@snork_tunnel_3_3_walk","on_info",5,1,UINT64_C(0xc8bee89dda76ca80)},
    {14,"mob_walker@snork_tunnel_3_4_walk","on_info",5,1,UINT64_C(0x88a2cda610f62b93)},
    {15,"mob_walker@zat_a23_giant","on_info",5,1,UINT64_C(0x31fb125c20321beb)},
    {16,"mob_walker@sit","on_actor_dist_le_nvis",9,3,UINT64_C(0xb76d158358060a01)},
    {16,"mob_walker@sleep","on_actor_dist_le_nvis",9,3,UINT64_C(0xb76d158358060a01)},
    {17,"mob_walker@zat_b33_snork_jump_01","on_actor_dist_le_nvis",8,4,UINT64_C(0x9e2ca2bc829eaf99)},
    {17,"mob_walker@zat_b33_snork_jump_01","on_actor_in_zone1",8,4,UINT64_C(0xe233a3e60d5878c7)},
    {17,"mob_walker@zat_b33_snork_jump_01","on_actor_in_zone2",8,4,UINT64_C(0xa8c7a21f41faf67)},
    {17,"mob_walker@zat_b33_snork_jump_02","on_actor_dist_le_nvis",6,2,UINT64_C(0xb84141c31b81e752)},
    {17,"mob_walker@zat_b33_snork_jump_03","on_actor_dist_le_nvis",8,4,UINT64_C(0x66c72574891ead2c)},
    {17,"mob_walker@zat_b33_snork_jump_03","on_actor_in_zone",8,4,UINT64_C(0x82dc345ea3dd4e97)},
    {17,"mob_walker@zat_b33_snork_jump_03","on_actor_in_zone2",8,4,UINT64_C(0x68a2471de329c00b)},
    {17,"mob_walker@zat_b33_snork_jump_04","on_actor_dist_le_nvis",6,2,UINT64_C(0x90174ffebb169aa5)},
    {18,"mob_home@2","on_info",6,2,UINT64_C(0x4cf061e1436f1c26)},
    {18,"mob_home@1","on_info",5,1,UINT64_C(0x65324e7d2f0aa0ef)}
}};
// Merged original source and destination sections, including original
// path_home/path_jump, radii, restrictions, conditions and inherited keys.
// Canonical digest covers the sorted native key/value bytes, not Lua state.
struct MonsterSection{unsigned file;const char* name;unsigned lines;std::uint64_t stamp;};
inline constexpr std::array<MonsterSection,131> monster_sections{{
    {0,"mob_home@attack_gate_01",6,UINT64_C(0xf52a87be1b58a21b)},
    {0,"mob_home@attack_gate_02",5,UINT64_C(0x6b70b5659194322e)},
    {0,"mob_home@attack_gate_03",5,UINT64_C(0x7c3e8c531f5ac7b1)},
    {0,"mob_home@attack_gate_04",5,UINT64_C(0xb986fedb40fb8ed7)},
    {0,"mob_home@attack_gate_05",5,UINT64_C(0xe96221a18821341c)},
    {0,"mob_home@attack_gate_06",5,UINT64_C(0x4d5890b78f58eb49)},
    {0,"mob_home@attack_gate_07",5,UINT64_C(0xd8a71442d950289e)},
    {0,"mob_home@attack_gate_08",5,UINT64_C(0x3109a86733ae3070)},
    {0,"mob_home@attack_stairs_01",6,UINT64_C(0x2ee0d6fb369f7eb5)},
    {0,"mob_home@attack_stairs_02",5,UINT64_C(0x20ffd015ab031383)},
    {0,"mob_home@attack_stairs_03",5,UINT64_C(0x7a6fd4939e427dc5)},
    {0,"mob_home@attack_stairs_04",5,UINT64_C(0xb81a5158eff277eb)},
    {0,"mob_home@attack_stairs_05",5,UINT64_C(0x90ee0bffabc29aa9)},
    {0,"mob_home@attack_stairs_06",5,UINT64_C(0x46ca3e253285e98b)},
    {0,"mob_home@attack_stairs_07",5,UINT64_C(0xca23c7737f3cd040)},
    {0,"mob_home@attack_stairs_08",5,UINT64_C(0xea679b6de199d83a)},
    {0,"mob_walker@attack_gate_01",4,UINT64_C(0xa9b73fed472a3f5d)},
    {0,"mob_walker@attack_gate_02",4,UINT64_C(0x802d0583122e998d)},
    {0,"mob_walker@attack_gate_03",4,UINT64_C(0xb5485e69d23d39a5)},
    {0,"mob_walker@attack_gate_04",4,UINT64_C(0xe8abd5d99a4295fe)},
    {0,"mob_walker@attack_gate_05",4,UINT64_C(0xe29ca6a831961cae)},
    {0,"mob_walker@attack_gate_06",4,UINT64_C(0xff05dd4cad24b0ee)},
    {0,"mob_walker@attack_gate_07",4,UINT64_C(0xe8c840982ddef5f6)},
    {0,"mob_walker@attack_gate_08",4,UINT64_C(0x5595fa742d8a143d)},
    {0,"mob_walker@attack_stairs_01",4,UINT64_C(0xbcc0a05a03440888)},
    {0,"mob_walker@attack_stairs_02",4,UINT64_C(0x519f018bae10c33b)},
    {0,"mob_walker@attack_stairs_03",4,UINT64_C(0xfea780f28b4507d6)},
    {0,"mob_walker@attack_stairs_04",4,UINT64_C(0xfec81e03ac68c421)},
    {0,"mob_walker@attack_stairs_05",4,UINT64_C(0x7cf64752185777e9)},
    {0,"mob_walker@attack_stairs_06",4,UINT64_C(0x3f35b45675c8fc77)},
    {0,"mob_walker@attack_stairs_07",4,UINT64_C(0x5c2b7d124235d59f)},
    {0,"mob_walker@attack_stairs_08",4,UINT64_C(0x124a4062756f26a4)},
    {0,"mob_walker@eat_01",6,UINT64_C(0x81ca0596b0ed57ed)},
    {0,"mob_walker@eat_02",5,UINT64_C(0xc6447d362b026a02)},
    {0,"mob_walker@eat_03",5,UINT64_C(0x2ecc84d8458c4717)},
    {0,"mob_walker@eat_04",5,UINT64_C(0xc64d8e669397541c)},
    {0,"mob_walker@eat_05",5,UINT64_C(0xa2c4a2053cc84de1)},
    {0,"mob_walker@eat_06",5,UINT64_C(0xea282d307c8b0d46)},
    {0,"mob_walker@eat_07",5,UINT64_C(0x5275af1b365679f4)},
    {0,"mob_walker@eat_08",5,UINT64_C(0x71fb53eefb83b083)},
    {1,"mob_home@attack",8,UINT64_C(0x6a06c76594a95af0)},
    {1,"mob_walker@save",6,UINT64_C(0xbbf31de308aee3e6)},
    {1,"mob_walker@wait",12,UINT64_C(0xb97380581b14351e)},
    {2,"mob_home@tushkano_1",6,UINT64_C(0x4aae03997194030e)},
    {2,"mob_home@tushkano_1_1",6,UINT64_C(0xd672f4072ea25b41)},
    {2,"mob_home@tushkano_2",6,UINT64_C(0x31b3c8640363101f)},
    {2,"mob_home@tushkano_2_1",6,UINT64_C(0x6885a6190c59998)},
    {3,"mob_home@tushkano_1",6,UINT64_C(0x4ab169997196e637)},
    {3,"mob_home@tushkano_1_1",6,UINT64_C(0x69177ca54df82870)},
    {3,"mob_home@tushkano_2",6,UINT64_C(0x31b0626403602cf6)},
    {3,"mob_home@tushkano_2_1",6,UINT64_C(0x1e0362ee113caa29)},
    {4,"mob_home@tushkano_1",6,UINT64_C(0x4a999f997182b018)},
    {4,"mob_home@tushkano_1_1",6,UINT64_C(0x3bd11e9eeb7ee013)},
    {4,"mob_home@tushkano_2",6,UINT64_C(0x8727afaee40d382a)},
    {4,"mob_home@tushkano_2_1",6,UINT64_C(0x19f218d73e417b6a)},
    {4,"mob_home@tushkano_3",6,UINT64_C(0x63ab950fd1aeaa44)},
    {4,"mob_home@tushkano_3_1",6,UINT64_C(0xd6e5dde26feccc58)},
    {5,"mob_home@active",5,UINT64_C(0x8ac082755c7237cf)},
    {5,"mob_walker@passive",7,UINT64_C(0x293db69321b78de5)},
    {6,"mob_home@01",5,UINT64_C(0x146b479fc0a9e54d)},
    {6,"mob_home@02",6,UINT64_C(0x61a825767a7c0d63)},
    {6,"mob_home@attack",5,UINT64_C(0x5d10e78bdfa60ff0)},
    {6,"mob_home@cheat",7,UINT64_C(0xbd2c8ba8ad21efd3)},
    {6,"mob_walker@going",3,UINT64_C(0x725a3ee17c156b8)},
    {6,"mob_walker@selector",3,UINT64_C(0xc85703650d00a4d7)},
    {7,"mob_walker@run",4,UINT64_C(0xdf2f6e685cc0706b)},
    {7,"mob_walker@stay",4,UINT64_C(0x77dacb26d593bc57)},
    {8,"mob_home@combat",8,UINT64_C(0x6c2126c2d05571b9)},
    {8,"mob_jump@01",4,UINT64_C(0x39e3e12af9e7ed66)},
    {8,"mob_walker@jump",6,UINT64_C(0x5fbda78c70771aba)},
    {9,"mob_home@combat",7,UINT64_C(0xae111dd24249da01)},
    {9,"mob_walker@run",4,UINT64_C(0x3a6c946b3c66574a)},
    {9,"mob_walker@wait",5,UINT64_C(0x7ac27210ed62223c)},
    {10,"mob_home@tushkano_11_1",6,UINT64_C(0xd020090f98db9418)},
    {10,"mob_home@tushkano_11_2",6,UINT64_C(0x21a1ae4f1a1ead03)},
    {10,"mob_home@tushkano_11_3",6,UINT64_C(0x89785b4833bf1e2)},
    {10,"mob_home@tushkano_11_4",6,UINT64_C(0xd0d19db9c83baa25)},
    {10,"mob_home@tushkano_1_1",7,UINT64_C(0x3df15100379401e5)},
    {10,"mob_home@tushkano_1_2",7,UINT64_C(0xec15fb6f2624d816)},
    {10,"mob_home@tushkano_1_3",7,UINT64_C(0x4828d6645c9164c7)},
    {10,"mob_home@tushkano_1_4",7,UINT64_C(0x9b3f82978b94a6d8)},
    {11,"mob_home@attack0_snork_normal_1",11,UINT64_C(0x29baebdf455c1ab5)},
    {11,"mob_home@attack0_snork_normal_2",11,UINT64_C(0x507134c4b1868d40)},
    {11,"mob_home@attack0_snork_normal_3",11,UINT64_C(0x457f81a0ad8a23f)},
    {11,"mob_home@attack0_snork_normal_4",11,UINT64_C(0xf8348c8f2b265e8a)},
    {11,"mob_home@attack0_snork_normal_5",11,UINT64_C(0xb1bc3d5ad3582151)},
    {11,"mob_home@spawn_1",6,UINT64_C(0x4c687d502628519)},
    {11,"mob_home@spawn_2",6,UINT64_C(0x2229555d5919f020)},
    {11,"mob_home@spawn_3",6,UINT64_C(0x801b579060ef36b3)},
    {11,"mob_home@spawn_4",6,UINT64_C(0xff94f8bf0b7bc492)},
    {11,"mob_home@spawn_5",6,UINT64_C(0xf6306b2fd2512b5)},
    {11,"mob_walker@snork_normal_1",7,UINT64_C(0x2f582e320bf6156c)},
    {11,"mob_walker@snork_normal_2",7,UINT64_C(0x2b9c3a9c78032d5b)},
    {11,"mob_walker@snork_normal_3",7,UINT64_C(0xa5ee56679e22cd02)},
    {11,"mob_walker@snork_normal_4",7,UINT64_C(0x2f1fd57112269741)},
    {11,"mob_walker@snork_normal_5",7,UINT64_C(0xb6e70faae8701090)},
    {12,"mob_home@pas_b400_snork_elevator_4",5,UINT64_C(0x65af54206fe651c9)},
    {12,"mob_home@pas_b400_snork_elevator_4_attack",4,UINT64_C(0x21dfffb272cc6e4f)},
    {13,"mob_jump@snork_track_2_1_jump",4,UINT64_C(0xc08b3b71a92e18ad)},
    {13,"mob_walker@snork_track_2_1_wait",7,UINT64_C(0xbbeb1746118b7247)},
    {13,"mob_walker@snork_track_2_2_wait",7,UINT64_C(0x3a049ec96f37c041)},
    {13,"mob_walker@snork_track_2_2_wait_jump",6,UINT64_C(0x52ae007752abef79)},
    {14,"mob_jump@snork_tunnel_2_jump",4,UINT64_C(0x88f9f7872fddba29)},
    {14,"mob_jump@snork_tunnel_3_1_jump",4,UINT64_C(0x4858830a84d9f18)},
    {14,"mob_jump@snork_tunnel_3_2_jump",4,UINT64_C(0x51821d3689b0c5ee)},
    {14,"mob_jump@snork_tunnel_3_3_jump",4,UINT64_C(0xff57ea70de0aaf17)},
    {14,"mob_jump@snork_tunnel_3_4_jump",4,UINT64_C(0xb75ed6bd6f7a4c96)},
    {14,"mob_walker@snork_tunnel_2_walk",7,UINT64_C(0xc9ba9be07846aeea)},
    {14,"mob_walker@snork_tunnel_3_1_walk",5,UINT64_C(0x8275da73ee51b089)},
    {14,"mob_walker@snork_tunnel_3_2_walk",5,UINT64_C(0xfe1607f01f698838)},
    {14,"mob_walker@snork_tunnel_3_3_walk",5,UINT64_C(0x9df78b5136ddd6ab)},
    {14,"mob_walker@snork_tunnel_3_4_walk",5,UINT64_C(0x7006ce045491d7a)},
    {15,"mob_home@zat_a23_giant",5,UINT64_C(0x3e4a88e60aa2100e)},
    {15,"mob_walker@zat_a23_giant",5,UINT64_C(0x22b23d71f182e1f6)},
    {16,"mob_walker@sit",9,UINT64_C(0xacf104d59cd13621)},
    {16,"mob_walker@sleep",9,UINT64_C(0x61b189979b622494)},
    {16,"mob_walker@waiting_sleep",8,UINT64_C(0x6b0f1d8d0f249e44)},
    {17,"mob_home@zat_b33_snork_jump_01_02",5,UINT64_C(0x9c48d432ca733e67)},
    {17,"mob_home@zat_b33_snork_jump_03_01",5,UINT64_C(0x2dd92c4315090bf2)},
    {17,"mob_jump@zat_b33_snork_jump_01_01",6,UINT64_C(0x910dd61b258873f7)},
    {17,"mob_jump@zat_b33_snork_jump_01_02",6,UINT64_C(0xfa140a6983fbbfe8)},
    {17,"mob_jump@zat_b33_snork_jump_02_01",6,UINT64_C(0x9ca600c3a2f99b9f)},
    {17,"mob_jump@zat_b33_snork_jump_03_01",6,UINT64_C(0xe31d73aa81b15920)},
    {17,"mob_jump@zat_b33_snork_jump_03_02",6,UINT64_C(0x55e9e0734babd678)},
    {17,"mob_jump@zat_b33_snork_jump_04_01",6,UINT64_C(0x6a051dcd70afc3da)},
    {17,"mob_walker@zat_b33_snork_jump_01",8,UINT64_C(0xed6afd7dc3d7d642)},
    {17,"mob_walker@zat_b33_snork_jump_02",6,UINT64_C(0xe266d3da98568147)},
    {17,"mob_walker@zat_b33_snork_jump_03",8,UINT64_C(0xb209f12c4e818a6c)},
    {17,"mob_walker@zat_b33_snork_jump_04",6,UINT64_C(0xfcecd816adc44190)},
    {18,"mob_home@1",5,UINT64_C(0x3386383a9cb4ca98)},
    {18,"mob_home@2",6,UINT64_C(0x5c77a64fb2f4f81e)}
}};
inline constexpr Pin monster_bind_monster{11503,{{0x3a,0x07,0x98,0xf1,0xf0,0x1d,0x20,0x2c,0xce,0xb4,0x2c,0x75,0x7c,0x51,0xce,0x65,0x43,0xaf,0x60,0xdd}},UINT64_C(0x6a49eef564a2f2ea)};
inline constexpr Pin monster_mob_walker{9735,{{0xbe,0xf1,0x3f,0x6d,0x19,0x1c,0x9a,0x1b,0x4e,0x41,0x0f,0xe6,0x05,0x6a,0x2f,0x65,0xc8,0x6c,0xdb,0x27}},UINT64_C(0x6b641ae86d9d0ff8)};
inline constexpr Pin monster_mob_home{5265,{{0x5d,0x46,0xe8,0xe3,0x2e,0x1a,0xe4,0x07,0x80,0x59,0x1f,0xb3,0xb0,0x71,0xf5,0x0d,0x38,0x88,0x5f,0x4c}},UINT64_C(0xa9f70376e028bcf)};
inline constexpr Pin monster_mob_jump{4347,{{0x9d,0x9a,0xa2,0x22,0xc8,0x1a,0x6c,0xbf,0xba,0x0a,0xb2,0xec,0x37,0x0f,0x72,0xb7,0x62,0x13,0xf3,0xf2}},UINT64_C(0xed8effe858f2841e)};
#include "stock_story_stalker_data.inc"
inline constexpr bool stalker_rule(const MonsterAnchor& r)noexcept{
    return r.file>=monster_files.size()&&r.file-monster_files.size()<stalker_files.size();
}
inline const MonsterFile* encounter_file(unsigned file)noexcept{
    if(file<monster_files.size())return &monster_files[file];
    file-=unsigned(monster_files.size());return file<stalker_files.size()?&stalker_files[file]:nullptr;
}
struct MonsterCheck{std::string zone;bool expected;unsigned distance{};};
struct MonsterBranch{std::string next;std::vector<MonsterCheck> checks;};
struct MonsterDescriptor{unsigned distance{};std::string named_zone;std::vector<MonsterBranch> rows;};
inline bool monster_distance(const MonsterAnchor& r){return std::string_view(r.condition).substr(0,21)=="on_actor_dist_le_nvis";}
inline bool monster_named(const MonsterAnchor& r){return std::string_view(r.condition).substr(0,16)=="on_actor_in_zone";}
inline bool monster_next(std::string_view v){
    if(v.substr(0,11)!="mob_walker@"&&v.substr(0,9)!="mob_home@"&&v.substr(0,9)!="mob_jump@")return false;
    const auto offset=v.find('@');if(offset==std::string_view::npos||offset+1>=v.size()||v.size()>128)return false;
    for(char c:v.substr(offset+1))if(!info_name(c))return false;
    return true;
}
inline bool stalker_next(std::string_view v){
    if(v.substr(0,7)!="walker@"||v.size()<=7||v.size()>128)return false;
    for(char c:v.substr(7))if(!info_name(c))return false;
    return true;
}
inline unsigned monster_radius(std::string_view text)noexcept{
    if(text.empty()||text.size()>2)return 0;unsigned value=0;
    for(char c:text){if(c<'0'||c>'9')return 0;value=value*10+unsigned(c-'0');}
    return value<=16?value:0;
}
inline bool monster_zone_name(std::string_view name)noexcept{
    if(name.empty()||name.size()>128)return false;
    for(char c:name)if(!info_name(c))return false;
    return true;
}
inline std::optional<MonsterDescriptor> describe_monster(const MonsterAnchor& anchor,std::string_view value){
    if(value.empty()||value.size()>512)return {};
    std::string compact;for(char c:value)if(c!=' '&&c!='\t'&&c!='\r'&&c!='\n')compact.push_back(c);
    // Compare the actual merged native INI row, not just its section name.
    if(original_surge_task::fingerprint(compact)!=anchor.compact_stamp)return {};
    std::string_view text(compact);MonsterDescriptor out;
    if(!encounter_file(anchor.file))return {};
    const auto next_ok=[&](std::string_view name){return stalker_rule(anchor)?stalker_next(name):monster_next(name);};
    if(monster_distance(anchor)||monster_named(anchor)){
        const auto bar=text.find('|');if(bar==std::string_view::npos||!bar)return {};
        if(monster_distance(anchor)){out.distance=monster_radius(text.substr(0,bar));if(!out.distance)return {};}
        else{const auto name=text.substr(0,bar);if(!monster_zone_name(name))return {};out.named_zone=name;}
        text.remove_prefix(bar+1);if(!next_ok(text))return {};
        out.rows.push_back({std::string(text),{}});return out;
    }
    while(!text.empty()){
        if(out.rows.size()>=2||text.front()!='{')return {};text.remove_prefix(1);MonsterBranch branch;
        while(!text.empty()&&text.front()!='}'){
            if(branch.checks.size()>=2||(text.front()!='='&&text.front()!='!'))return {};
            const bool expected=text.front()=='=';text.remove_prefix(1);
            constexpr std::string_view zone_prefix="actor_in_zone(",range_prefix="dist_to_actor_le(";
            const bool range=text.substr(0,range_prefix.size())==range_prefix;
            const auto prefix=range?range_prefix:zone_prefix;
            if(text.substr(0,prefix.size())!=prefix)return {};text.remove_prefix(prefix.size());
            const auto end=text.find(')');if(!end||end==std::string_view::npos||end>128)return {};
            const auto param=text.substr(0,end);
            unsigned radius=0;if(range){radius=monster_radius(param);if(!radius)return {};}
            else if(!monster_zone_name(param))return {};
            for(const auto& old:branch.checks)if(range?old.distance!=0:std::string_view(old.zone)==param)return {};
            branch.checks.push_back({range?std::string{}:std::string(param),expected,radius});text.remove_prefix(end+1);
        }
        if(text.empty()||branch.checks.empty())return {};text.remove_prefix(1);
        const auto comma=text.find(',');const auto next=text.substr(0,comma);
        if(!next_ok(next))return {};
        // This newly admitted original humanoid route family has one
        // destination even when two authored zones qualify. Guest presence
        // cannot reorder competing NPC destinations.
        if(stalker_rule(anchor)&&!out.rows.empty()&&out.rows.front().next!=next)return {};
        branch.next=next;out.rows.push_back(std::move(branch));
        if(comma==std::string_view::npos)break;text.remove_prefix(comma+1);if(text.empty())return {};
    }
    return out.rows.empty()?std::nullopt:std::optional<MonsterDescriptor>(std::move(out));
}
// End-of-campaign zone gates use the actual stock control/evacuation
// restrictors. Intermediate approach may be witnessed by any admitted
// member; final boarding requires the whole currently admitted party.
struct FinaleFile{const char* owner;const char* file;Pin pin;bool all;};
inline constexpr std::array<FinaleFile,2> finale_files{{
    {"pri_a28_sr_evac",R"(scripts\evac\pri_a28_sr_evac.ltx)",{6148,{{0x97,0x9f,0x0a,0x92,0xa1,0xb8,0x98,0xbe,0xae,0x94,0xd5,0xa9,0x85,0x1c,0x94,0x63,0x0c,0x9c,0x5c,0xa0}},UINT64_C(0xbe32c836d4a5bbdb)},true},
    {"pri_a28_sr_control",R"(scripts\evac\pri_a28_sr_control.ltx)",{10231,{{0x36,0x65,0xa3,0x7b,0x58,0xf5,0x85,0x92,0xae,0x2d,0x4c,0xd6,0x18,0x6f,0x9c,0x74,0x80,0x3a,0x58,0x91}},UINT64_C(0x60b49e667c56d932)},false}
}};
inline constexpr Pin finale_timer{4074,{{0x3a,0xd7,0x65,0x2c,0x8f,0xe2,0xf4,0xaa,0xd0,0xc5,0x12,0x27,0x8c,0x4d,0x79,0xed,0x79,0x4a,0x56,0x2b}},UINT64_C(0xa97fa958c376f370)};
struct FinaleAnchor{unsigned file;const char* start;const char* key;const char* zone;unsigned ini_lines,logic_lines;std::uint64_t compact_stamp;};
inline constexpr std::array<FinaleAnchor,12> finale_anchors{{
    {0,"sr_idle@start","on_info","pri_a28_scene_end_zone",5,5,UINT64_C(0xf39937d73b07769d)},
    {0,"sr_idle@start","on_info2","pri_a28_scene_end_zone",5,5,UINT64_C(0xae49d167abd79081)},
    {0,"sr_idle@start","on_info4","pri_a28_scene_end_zone",5,5,UINT64_C(0x367f50ce9cfa178f)},
    {0,"sr_timer@got_one_minute","on_value","pri_a28_scene_end_zone",5,2,UINT64_C(0x9388238e458a131e)},
    {0,"sr_timer@got_one_minute","on_info","pri_a28_scene_end_zone",5,2,UINT64_C(0x83d51910897c2ab6)},
    {0,"sr_timer@got_one_minute","on_info2","pri_a28_scene_end_zone",5,2,UINT64_C(0x367f50ce9cfa178f)},
    {0,"sr_idle@helis_reached_save","on_info2","pri_a28_scene_end_zone",3,3,UINT64_C(0xe746cbec267ee83b)},
    {0,"sr_idle@helis_reached_save","on_info3","pri_a28_scene_end_zone",3,3,UINT64_C(0x367f50ce9cfa178f)},
    {1,"sr_idle@check_evac_out","on_info2","pri_a28_sr_big",6,6,UINT64_C(0xc6090ff3cf7f4e21)},
    {1,"sr_idle@check_evac_out","on_info4","pri_a28_sr_big",6,6,UINT64_C(0xe7508686a88be907)},
    {1,"sr_idle@check_evac_out_go","on_info2","pri_a28_sr_small",4,4,UINT64_C(0x8267cad0bef6f398)},
    {1,"sr_idle@evac_point","on_info2","pri_a28_sr_small",3,3,UINT64_C(0x8267cad0bef6f398)}
}};
inline constexpr std::size_t finale_begin=23040,finale_expression=23043;
// One in-memory line (no offset changes in the original debug stack):
// 0 original unrelated/solo; 1 party inside; 2 party outside; -1 an
// unavailable verified finale observation. Defer the whole original
// condlist on uncertainty, including its stock timer's fallback branch.
inline constexpr std::string_view finale_prefix="local oxrmp_finale=0; if infop.func=='actor_in_zone' and type(npc)=='userdata' and type(actor)=='userdata' and level and type(level.oxrmp_story_party_finale)=='function' then local ok,result=pcall(level.oxrmp_story_party_finale,npc,actor); if not ok or result==-1 then return nil end; oxrmp_finale=result end; ";
inline constexpr std::string_view finale_expression_prefix="oxrmp_finale==1 or (oxrmp_finale==0 and (";
inline constexpr std::size_t monster_distance_insertion=28056,monster_zone_insertion=23094;
inline constexpr int monster_distance_line=743,monster_zone_line=597,monster_named_line=782;
inline constexpr std::size_t exit_insertion=31433,named_exit_insertion=30509;
inline constexpr int exit_logic_line=803,named_exit_logic_line=786;
// Decline only the proven original party departure. Solo/unrelated negated
// queries still evaluate the unchanged original utils.npc_in_zone first.
inline constexpr std::string_view exit_guard=" and (not level or type(level.oxrmp_story_party_exit)~='function' or level.oxrmp_story_party_exit(npc,actor))";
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
inline constexpr std::string_view monster_zone_fallback=" or ((infop.func=='actor_in_zone' or infop.func=='dist_to_actor_le') and type(npc)=='userdata' and type(actor)=='userdata' and level and type(level.oxrmp_story_party_inside)=='function' and (function(ok,v) return ok and v==true end)(pcall(level.oxrmp_story_party_inside,npc,actor)))";
inline std::optional<std::string> adapt(std::string_view source,const original_surge_task::Digest& digest,bool inputs){
    if(!inputs||!matches(logic,source,digest)||insertion>=source.size()||source.substr(insertion,5)!=" then"||source.substr(named_insertion,5)!=" then"||source.substr(monster_distance_insertion,5)!=" then"||source.substr(monster_zone_insertion,5)!=" then")return {};
    if(source.substr(finale_begin,3)!="if "||source.substr(finale_expression,14)!="xr_conditions[")return {};
    if(source.substr(exit_insertion,5)!=" then"||source.substr(named_exit_insertion,5)!=" then")return {};
    std::string out(source);out.insert(exit_insertion,exit_guard);out.insert(insertion,fallback);
    out.insert(named_exit_insertion,exit_guard);out.insert(named_insertion,fallback);out.insert(monster_distance_insertion,fallback);
    out.insert(monster_zone_insertion,") )");out.insert(monster_zone_insertion,monster_zone_fallback);
    out.insert(finale_expression,finale_expression_prefix);out.insert(finale_begin,finale_prefix);return out;
}
}
