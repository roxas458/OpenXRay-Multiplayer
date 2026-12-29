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
    // Closed two-phrase original lead. Its one shared flag is committed
    // by the original dialogue Gate; this predicate cannot sell the item.
    std::string_view grant{},required{},excluded{};
    bool member_gives{};
    // Closed original first-speaker object(section) tests only. Their
    // item is a protected shared quest object retained in actor-zero's
    // physical stash, never an ordinary member's private equipment.
    std::string_view extra_excluded{},story_key{};
    bool shared_speaker{},terminal_close{};
};
inline constexpr std::array<Rule,18> rules{{
    {"dialogs_zaton.actor_has_gas",lair,"13","zat_a2_stalker_barmen",2,53707,53759,0,0,"actor_has_gas","",Logic::present,{"zat_b57_gas",""}},
    {"dialogs_zaton.actor_has_not_gas",lair,"11","zat_a2_stalker_barmen",2,53820,53883,53707,53759,"actor_has_not_gas","actor_has_gas",Logic::absent,{"zat_b57_gas",""}},
    {"dialogs_jupiter.jup_b10_actor_has_ufo_memory",memory,"","zat_a2_stalker_mechanic",1,46907,46966,0,0,"jup_b10_actor_has_ufo_memory","",Logic::present,{"jup_b10_ufo_memory",""}},
    {"dialogs_jupiter.if_actor_has_jup_b9_blackbox",blackbox,"","zat_a2_stalker_mechanic",1,34461,34517,0,0,"if_actor_has_jup_b9_blackbox","",Logic::present,{"jup_b9_blackbox",""}},
    {"dialogs_zaton.zat_b44_actor_has_not_pda_global",friends,"","zat_a2_stalker_mechanic",2,49975,50086,0,0,"zat_b44_actor_has_not_pda_global","",Logic::any_absent,{"zat_b39_joker_pda","zat_b44_barge_pda"}},
    {"dialogs_jupiter.jup_b47_actor_has_hauss_rifle_docs",gauss_docs,"","jup_b6_scientist_nuclear_physicist",1,45375,45440,0,0,"jup_b47_actor_has_hauss_rifle_docs","",Logic::present,{"zat_a23_gauss_rifle_docs",""},"jupiter","ecolog"},
    {"dialogs_jupiter.jup_b207_actor_has_dealers_pda","jup_a6_stalker_medik_jup_b217_pda_sell","","jup_a6_stalker_medik",1,21316,21381,0,0,"jup_b207_actor_has_dealers_pda","",Logic::present,{"device_pda_zat_b5_dealer",""},"jupiter","stalker","jup_b207_medic_to_owl"},
    {"dialogs_jupiter.jup_b207_actor_has_dealers_pda","jup_a6_stalker_barmen_jup_b217_pda_sell","","jup_a6_stalker_barmen",1,21316,21381,0,0,"jup_b207_actor_has_dealers_pda","",Logic::present,{"device_pda_zat_b5_dealer",""},"jupiter","stalker","jup_b207_barmen_to_freedom"},
    {"dialogs_jupiter.jup_b207_actor_has_dealers_pda","jup_b217_stalker_tech_jup_b207_pda_sell","","jup_b217_stalker_tech",1,21316,21381,0,0,"jup_b207_actor_has_dealers_pda","",Logic::present,{"device_pda_zat_b5_dealer",""},"jupiter","stalker","jup_b207_nitro_to_duty"},
    {"dialogs_jupiter.if_actor_has_jup_b1_art","jup_a6_stalker_barmen_about_halfartefact_jup_b1","","jup_a6_stalker_barmen",1,23121,23182,0,0,"if_actor_has_jup_b1_art","",Logic::present,{"jup_b1_half_artifact",""},"jupiter","stalker","jup_a6_stalker_barmen_about_halfartefact_jup_b1_asked"},
    {"dialogs_jupiter.if_actor_has_jup_b1_art","zat_a2_stalker_barmen_b30_about_halfart_jup_b1","","zat_a2_stalker_barmen",1,23121,23182,0,0,"if_actor_has_jup_b1_art","",Logic::present,{"jup_b1_half_artifact",""},"zaton","stalker","zat_a2_stalker_barmen_b30_about_halfart_jup_b1_dialog_done","","",true},
    {"dialogs_zaton.zat_b33_aractor_has_habar","jup_b6_scientist_tech_b33_about_snags_container","","jup_b6_scientist_tech",2,16474,16537,0,0,"zat_b33_aractor_has_habar","",Logic::present,{"zat_b33_safe_container",""},"jupiter","ecolog","jup_b6_scientist_tech_b33_about_snags_container"},
    {"dialogs_zaton.zat_b33_aractor_has_habar","jup_b217_stalker_tech_b33_open_package_dialog","","jup_b217_stalker_tech",2,16474,16537,0,0,"zat_b33_aractor_has_habar","",Logic::present,{"zat_b33_safe_container",""},"jupiter","stalker","jup_b217_stalker_tech_b33_open_package_dialog","zat_b33_find_package","zat_b33_package_returned",true},
    {"dialogs_jupiter.if_actor_has_jup_b16_oasis_artifact","zat_a2_stalker_barmen_oasis_art_sell","","zat_a2_stalker_barmen",1,13096,13156,0,0,"if_actor_has_jup_b16_oasis_artifact","",Logic::present,{"af_oasis_heart",""},"zaton","stalker","zat_a2_stalker_barmen_oasis_art_sell","","",false,"","jup_b16_oasis_artifact",true},
    {"dialogs_jupiter.if_actor_has_jup_b16_oasis_artifact","jup_a6_barmen_oasis_art_sell","","jup_a6_stalker_barmen",1,13096,13156,0,0,"if_actor_has_jup_b16_oasis_artifact","",Logic::present,{"af_oasis_heart",""},"jupiter","stalker","jup_a6_barmen_oasis_art_sell","","",false,"","jup_b16_oasis_artifact",true},
    {"dialogs_zaton.actor_has_artefact","zat_a2_linker_b14_quest_strange_item","","zat_a2_stalker_barmen",2,8803,8869,0,0,"actor_has_artefact","",Logic::present,{"af_quest_b14_twisted",""},"zaton","stalker","zat_a2_linker_b14_quest_strange_item_told","zat_b14_take_item","zat_b14_quest_sell_artefact",true,"zat_b14_recon_place","",true},
    {"dialogs_zaton.actor_has_artefact","jup_a6_stalker_barmen_about_halfartefact_zat_b14","","jup_a6_stalker_barmen",2,8803,8869,0,0,"actor_has_artefact","",Logic::present,{"af_quest_b14_twisted",""},"jupiter","stalker","jup_a6_stalker_barmen_about_halfartefact_zat_b14_asked","","",false,"","",true},
    {"dialogs_zaton.if_actor_has_gauss_rifle","zat_b3_stalker_tech_produce_62_show","","zat_a2_stalker_mechanic",2,44680,44745,0,0,"if_actor_has_gauss_rifle","",Logic::present,{"pri_a17_gauss_rifle",""},"zaton","stalker","zat_b3_tech_see_produce_62","","",true,"","pri_a17_gauss_rifle",true,true}
}};
inline const Rule* find(std::string_view callback){
    // Only a unique legacy callback may be identified without a topic.
    const Rule* result=nullptr;
    for(const auto& r:rules)if(r.callback==callback){if(result||r.shared_speaker)return nullptr;result=&r;}
    return result;
}
inline const Rule* find(std::string_view callback,std::string_view topic,std::string_view phrase){
    for(const auto& r:rules)if(r.callback==callback&&r.topic==topic&&r.node==phrase)return &r;
    return nullptr;
}
inline const Rule* lead(std::string_view topic){
    for(const auto& r:rules)if(r.topic==topic&&!r.grant.empty())return &r;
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
