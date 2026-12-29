#pragma once
#include <array>
#include <optional>
#include <string_view>
// Read-only canonical original quest custody. No inventory creation or
// transfer capability. Names/ranges are compatibility metadata only.
namespace oxrmp::stock_campaign_custody {
inline constexpr char lair[]="zat_b57_barmen_about_bloodsucker_lair_dialog", friends[]="zat_b3_tech_buddies_apologies_both";
inline constexpr char memory[]="zat_b3_stalker_mechanic_ufo_memory_repair", blackbox[]="zat_b3_stalker_mechanic_b207_about_dealer_pda";
inline constexpr char gauss_docs[]="jup_b6_scientist_nuclear_physicist_gauss_rifle_docs", gauss_read[]="jup_b47_gauss_rifle_docs_readed";
inline constexpr char lair_done[]="zat_b57_barmen_about_bloodsucker_lair_dialog_done", gas_task[]="zat_b57_den_of_the_bloodsucker_search_gas_give";
enum class Logic{present,absent,any_absent};
struct Rule{
    std::string_view callback,topic,node,profile;
    unsigned file,begin,end,delegate_begin,delegate_end;
    std::string_view function,delegate;
    Logic logic;
    std::array<std::string_view,2> sections;
    std::string_view level="zaton",community="stalker";
};
inline constexpr std::array<Rule,6> rules{{
    {"dialogs_zaton.actor_has_gas",lair,"13","zat_a2_stalker_barmen",2,53707,53759,0,0,"actor_has_gas","",Logic::present,{"zat_b57_gas",""}},
    {"dialogs_zaton.actor_has_not_gas",lair,"11","zat_a2_stalker_barmen",2,53820,53883,53707,53759,"actor_has_not_gas","actor_has_gas",Logic::absent,{"zat_b57_gas",""}},
    {"dialogs_jupiter.jup_b10_actor_has_ufo_memory",memory,"","zat_a2_stalker_mechanic",1,46907,46966,0,0,"jup_b10_actor_has_ufo_memory","",Logic::present,{"jup_b10_ufo_memory",""}},
    {"dialogs_jupiter.if_actor_has_jup_b9_blackbox",blackbox,"","zat_a2_stalker_mechanic",1,34461,34517,0,0,"if_actor_has_jup_b9_blackbox","",Logic::present,{"jup_b9_blackbox",""}},
    {"dialogs_zaton.zat_b44_actor_has_not_pda_global",friends,"","zat_a2_stalker_mechanic",2,49975,50086,0,0,"zat_b44_actor_has_not_pda_global","",Logic::any_absent,{"zat_b39_joker_pda","zat_b44_barge_pda"}},
    {"dialogs_jupiter.jup_b47_actor_has_hauss_rifle_docs",gauss_docs,"","jup_b6_scientist_nuclear_physicist",1,45375,45440,0,0,"jup_b47_actor_has_hauss_rifle_docs","",Logic::present,{"zat_a23_gauss_rifle_docs",""},"jupiter","ecolog"}
}};
inline const Rule* find(std::string_view callback){
    for(const auto& r:rules)if(r.callback==callback)return &r;
    return nullptr;
}
inline bool topic(std::string_view id){for(const auto& r:rules)if(r.topic==id)return true;return false;}
template<class Read>std::optional<bool> evaluate(const Rule& r,Read&& read){
    const auto first=read(r.sections[0]);if(!first)return {};
    switch(r.logic){
    case Logic::present:return *first;
    case Logic::absent:return !*first;
    case Logic::any_absent:{const auto second=read(r.sections[1]);if(!second)return {};return !*first||!*second;}
    }return {};
}
}
