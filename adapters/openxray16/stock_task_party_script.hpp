#pragma once
#include "original_cop_surge.hpp"
#include <array>
#include <string_view>

namespace oxrmp::stock_task_party {
using Pin=original_surge_task::cop::Pin;
using original_surge_task::cop::matches;
struct NamedPin{const char* alias;const char* path;Pin pin;};
// Original CoP task_objects.script, exact owner-supplied source. Only a new
// positive completion predicate is inserted; the retail text is not shipped.
inline constexpr Pin objects_pin{12607,{{0xa5,0x8d,0x9b,0x40,0xde,0x8c,0x0d,0x6d,0xbc,0xd7,0x1a,0x35,0x95,0x57,0x67,0x1d,0xf1,0x55,0x4b,0x3b}},UINT64_C(0x5e8628ce88b784ac)};
inline constexpr std::array<NamedPin,9> dependencies{{
    {"$game_scripts$","task_manager.script",{3162,{{0xf1,0x6b,0x59,0x01,0x7f,0x0a,0x92,0xd7,0x5d,0xf4,0xcc,0xdc,0x07,0xe8,0x0b,0x98,0xe6,0x54,0x44,0x40}},UINT64_C(0x2a74d94d06d28f4)}},
    {"$game_scripts$","xr_logic.script",original_surge_task::cop::cover_inputs[0].pin},
    {"$game_scripts$","xr_conditions.script",original_surge_task::cop::cover_inputs[1].pin},
    {"$game_scripts$","dialogs.script",{31661,{{0x6d,0x88,0xb4,0x15,0xb9,0x36,0xa0,0x4d,0xa9,0x56,0x73,0xa4,0x95,0x62,0xdb,0x77,0x66,0x70,0x31,0xe5}},UINT64_C(0xa88d984bff058820)}},
    {"$game_scripts$","utils.script",{22087,{{0x08,0xa1,0x3b,0x41,0x60,0xce,0xd7,0x15,0x0c,0x29,0x39,0x7e,0x33,0xbe,0x42,0xdd,0x3a,0x5c,0x03,0xe2}},UINT64_C(0xf91d80eac3ead2e9)}},
    {"$game_config$","misc\\task_manager.ltx",{6468,{{0xf2,0x1e,0x8f,0x14,0xf3,0xe7,0x5f,0x7c,0xd9,0x85,0x96,0x72,0x74,0x4f,0x3b,0x50,0x2e,0x75,0xb1,0x0d}},UINT64_C(0x50b5adc29374f816)}},
    {"$game_config$","misc\\tm_zaton.ltx",{40941,{{0xa5,0x46,0x0b,0x57,0xb0,0x47,0xd5,0x3c,0xb2,0x76,0x5f,0xa7,0x3a,0x06,0xf5,0x6b,0xdd,0x57,0x24,0x99}},UINT64_C(0x175255708f862e74)}},
    {"$game_config$","misc\\tm_jupiter.ltx",{41409,{{0x38,0xc1,0x95,0xe4,0xbc,0x6a,0xb7,0xff,0x48,0x6b,0x48,0xca,0x97,0x7a,0x4c,0x3b,0xa5,0x7f,0xfc,0xb6}},UINT64_C(0x67fbb4a4677d77bd)}},
    {"$game_config$","misc\\tm_pripyat.ltx",{17744,{{0x7c,0x4c,0xe7,0x82,0x70,0x15,0x7b,0xb1,0x41,0x7f,0xa9,0x55,0x5d,0xa2,0x17,0x74,0x23,0x8b,0x12,0xb9}},UINT64_C(0x9fb8f1a8ab924161)}}
}};
struct Rule{std::string_view task,level,zone;};
// Only the two original pure positive actor_in_zone condlist_0 rows. The
// Jupiter row has a real on_complete shared flag, which remains stock.
inline constexpr std::array<Rule,2> rules{{
    {"zat_a2_reach_base","zaton","zat_a2_sr_noweap"},
    {"zat_b207_depot_reward_task","jupiter","jup_surge_hide_b207"}
}};
inline const Rule* rule(std::string_view task)noexcept{for(const auto& r:rules)if(r.task==task)return &r;return nullptr;}
inline constexpr std::size_t insertion=8276; // immediately after original line 224
// Authored narrow fallback, not an original task script. Read the actual
// currently parsed one-condition row, not only the file pin; never invoke
// another condition, award or callback. Preserve original success/failure
// ordering and the original CGeneralTask reward/on_complete execution.
inline constexpr std::string_view fallback=R"LUA(		if t == nil and k == 0 and self.t and level and type(level.oxrmp_task_party_zone) == 'function' then
			local name = (self.id == 'zat_a2_reach_base' and 'zat_a2_sr_noweap') or (self.id == 'zat_b207_depot_reward_task' and 'jup_surge_hide_b207')
			if name then
				local function plain(x,n)
					if type(x) ~= 'table' or getmetatable(x) ~= nil then return false end
					local count=0; for _ in next,x do count=count+1; if count>n then return false end end; return count==n
				end
				local row=plain(v,1) and rawget(v,1)
				local checks=plain(row,3) and rawget(row,'infop_check')
				local c=plain(checks,1) and rawget(checks,1)
				local p=plain(c,3) and rawget(c,'params')
				if plain(row,3) and rawget(row,'section')=='complete' and plain(rawget(row,'infop_set'),0) and plain(c,3) and rawget(c,'func')=='actor_in_zone' and rawget(c,'expected')==true and plain(p,1) and rawget(p,1)==name and plain(self.reward_money,0) and plain(self.reward_item,0) and db and type(db.zone_by_name)=='table' then
					local zone=rawget(db.zone_by_name,name)
					if zone and level.oxrmp_task_party_zone(self.t,self.id,zone) then t='complete' end
				end
			end
		end
)LUA";
inline constexpr int party_query_line=238; // original line 224 + fallback line 14
// Exact original dynamic terminal flag, native task and literal reward.
enum class RewardWorld{none,b14_one,b14_two,source_shared};
struct RewardRule{
    std::string_view task,level,flag,money_text;std::uint32_t money; // maximum original finite amount
    unsigned completion_list{};std::string_view completion_flag{};RewardWorld on_complete=RewardWorld::none;
    // One exact original negative info branch and unconditional fallback.
    std::string_view absent_flag{},absent_text{};std::uint32_t absent_money{};
    unsigned source_dependency{};
};
inline constexpr std::array<RewardRule,10> rewards{{
    {"zat_b14_learn_about_strange_occurrence","zaton","zat_b14_give_item_linker","3000",3000,0,{},RewardWorld::b14_one},
    {"zat_b14_learn_about_strange_occurrence_by_stalkers","zaton","zat_b14_give_item_linker","3000",3000,0,{},RewardWorld::b14_two},
    {"jup_b6_employ_stalkers","jupiter","jup_b6_employed_stalker_reward_taken","3000",3000},
    {"zat_b5_barmen_reward","zaton","zat_b5_barmen_give_revard","3500",3500,0,"zat_b5_task_end"},
    // Original task begins on Zaton but this completion dialogue is in
    // Jupiter, with Trapper. Do not equate LTX file region with live map.
    {"zat_b106_hunt_himera","jupiter","jup_b220_trapper_zaton_chimera_hunted_told","3000",3000,3,{},RewardWorld::none,
        "zat_b106_one_hit","2000",2000},
    // Candidate structural source rows in the mounted original task tables.
    // The following actually authored shared effects remain stock Lua on
    // the host; only the real, once-earned personal cash is routed.
    {"zat_b38_disappearance_stalkers","zaton","zat_b22_barmen_gave_reward","10000",10000,0,{},RewardWorld::source_shared,{},{},0,6},
    {"zat_b38_den_of_the_bloodsucker_inform_stalkers","zaton","zat_b38_den_of_the_bloodsucker_complete","5000",5000,0,{},RewardWorld::source_shared,{},{},0,6},
    {"jup_b212_jupiter_chimera_hunt","jupiter","jup_b212_jupiter_chimera_hunt_done","10000",10000,0,{},RewardWorld::source_shared,{},{},0,7},
    {"jup_b209_hypotheses","jupiter","jup_b209_hypotheses_end","3000",3000,0,{},RewardWorld::source_shared,{},{},0,7},
    {"jup_b19_airing_to_kopatci","jupiter","jup_b19_complete","6000",6000,0,{},RewardWorld::source_shared,{},{},0,7}
}};
inline bool reward_flag(std::string_view id)noexcept{for(const auto& r:rewards)if(r.flag==id)return true;return false;}
inline constexpr std::size_t reward_begin=9034,reward_end=9088; // original stock money invocation, line 249
inline constexpr std::size_t reward_body=8564,reward_body_end=9478;
// Preserve the original invocation verbatim for host and unrelated tasks.
// A positive/failed matching guest entitlement never pays the host alias.
inline constexpr std::string_view reward_prefix=R"LUA(		local oxrmp_payout=0
		if level and type(level.oxrmp_task_money_due)=='function' then
			oxrmp_payout=level.oxrmp_task_money_due(self.t,self.id,tonumber(money),items==nil)
		end
		if oxrmp_payout==0 then
)LUA";
inline constexpr std::string_view reward_suffix="\t\tend\n";
inline constexpr int reward_query_line=268,reward_method_begin_line=255,reward_method_end_line=289;
inline std::optional<std::string> adapt(std::string_view source,const original_surge_task::Digest& digest,bool inputs){
    if(!inputs||!matches(objects_pin,source,digest)||insertion>=source.size())return {};
    std::string out(source);out.insert(reward_end,reward_suffix);out.insert(reward_begin,reward_prefix);out.insert(insertion,fallback);return out;
}
}
