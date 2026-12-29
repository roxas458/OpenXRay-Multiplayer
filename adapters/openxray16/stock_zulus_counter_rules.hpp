#pragma once
#include <algorithm>
#include <array>
#include <optional>
#include <string_view>
namespace oxrmp::stock_zulus_counter {
inline constexpr std::string_view topic="jup_b15_zulus_group_fighters";
inline constexpr std::string_view travel="jup_b15_zulus_go_to_pripyat";
inline constexpr std::string_view counter="jup_b218_squad_members_count";
inline constexpr std::string_view told="jup_b15_zulus_group_fighters_told";
struct Rule{std::string_view callback;unsigned begin,end,expected;bool invert;};
inline constexpr std::array<Rule,3> rules{{
    {"dialogs_jupiter.jup_b218_counter_not_3",38574,38801,3,true},
    {"dialogs_jupiter.jup_b218_counter_equal_3",38868,39091,3,false},
    {"dialogs_jupiter.jup_b218_counter_not_0",39156,39383,0,true}
}};
inline const Rule* find(std::string_view id)noexcept{auto f=std::find_if(rules.begin(),rules.end(),[&](const Rule& r){return r.callback==id;});return f==rules.end()?nullptr:&*f;}
inline constexpr bool allowed(const Rule& r,std::string_view id,std::string_view phrase)noexcept{
    if(id==topic)return r.expected==3&&phrase==(r.invert?"1":"2");
    // Exact read-only original travel predicates. The separate native
    // Zulus departure escrow owns the actual NPC save and member answer;
    // this counter read alone cannot initiate any stock effect.
    if(id==travel)return (r.expected==0&&r.invert&&(phrase.empty()||phrase=="1"))||
        (r.expected==3&&phrase==(r.invert?"1":"2"));
    return false;
}
inline std::optional<bool> evaluate(const Rule& rule,unsigned count)noexcept{
    if(count>3)return {};return (count==rule.expected)!=rule.invert;
}
}
