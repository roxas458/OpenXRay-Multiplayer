#pragma once
#include <array>
#include <string_view>
namespace oxrmp::stock_shared_turnin {
// Authored shared quest hand-ins before their original ordered info lists.
// The Azot main-story package is a single ordered three-document exchange. No
// personal supply, arbitrary Lua selector or caller-provided item ID.
struct Rule{
    const char* topic;const char* condition;const char* action;const char* item;const char* level;const char* profile;const char* faction;
    const char* task;std::array<const char*,4> have,lacks,gives;
    unsigned condition_first,condition_last,action_first,action_last;bool paid;
    std::array<const char*,2> extra_actions{},extra_items{};
    constexpr bool bundle()const noexcept{return extra_items[0]!=nullptr;}
    constexpr unsigned item_count()const noexcept{return bundle()?3u:1u;}
    constexpr bool twisted()const noexcept{return std::string_view(item)=="af_quest_b14_twisted";}
    constexpr bool member_receipt()const noexcept{return std::string_view(topic)=="zat_a2_linker_b14_quest_sell_artefact";}
    // The original sale gives its paid-task flag on the member's line,
    // then has one pure reply. Do not invent a flag on the NPC answer.
    constexpr const char* terminal()const noexcept{return member_receipt()?"0":bundle()?"3":"1";}
    constexpr bool blackbox()const noexcept{return std::string_view(topic)=="jup_b217_stalker_tech_blackbox";}
    // Cardan's authored first-spoken info only closes that same topic. The
    // real terminal world signal follows it after verified document custody.
    constexpr bool split_flags()const noexcept{return std::string_view(topic)=="zat_b3_stalker_tech_produce_62_end";}
    constexpr bool needs_story_registration()const noexcept{return bundle()||split_flags();}
    constexpr bool accepts_terminal(std::string_view id)const noexcept{return id==terminal()||(blackbox()&&id=="2");}

};
inline constexpr std::array<Rule,7> rules{{
    {"zat_b22_barmen_about_vampire_actor4","dialogs_zaton.zat_b22_actor_has_proof","dialogs_zaton.zat_b22_transfer_proof","zat_b22_medic_pda","zaton","zat_a2_stalker_barmen","stalker","zat_b38_disappearance_stalkers",
     {"zat_b38_disappearance_stalkers_tell_barmen_about_medic_give","zat_b22_actor_has_proof"},{"zat_b22_medic_story_talked","zat_b22_barmen_gave_reward"},{"zat_b22_barmen_gave_reward",nullptr},1592,1594,1596,1598,true},
    {"jup_b6_scientist_biochemist_anomalous_plant","dialogs_jupiter.actor_has_plant","dialogs_jupiter.actor_relocate_plant","jup_b206_plant","jupiter","jup_b6_scientist_biochemist","ecolog","jup_b206_anomalous_grove",
     {nullptr,nullptr},{"jup_b6_scientist_biochemist_anomalous_plant_done",nullptr},{"jup_b206_anomalous_grove_done","jup_b6_scientist_biochemist_anomalous_plant_done"},246,248,250,252,false},
    {"jup_b217_stalker_tech_main_info","dialogs_jupiter.jupiter_a9_actor_has_all_mail_items","dialogs_jupiter.actor_relocate_conservation_info","jup_a9_conservation_info","jupiter","jup_b217_stalker_tech","stalker","jup_a9_way_to_pripyat_tech",
     {"zat_b107_evacuation_info_full",nullptr},{"jup_b217_stalker_tech_main_info_done",nullptr},{"jup_b217_stalker_tech_main_info_done","jup_a9_tech_way_info","jup_a9_tech_conservation_info","jup_b217_stalker_tech_minor_info_done"},
     17,19,157,159,false,{"dialogs_jupiter.actor_relocate_power_info","dialogs_jupiter.actor_relocate_way_info"},{"jup_a9_power_info","jup_a9_way_info"}},
    {"jup_b217_stalker_tech_blackbox","dialogs_jupiter.if_actor_has_jup_b9_blackbox","dialogs_jupiter.give_jup_b9_blackbox","jup_b9_blackbox","jupiter","jup_b217_stalker_tech","stalker","jup_b9_heli_1_crash",
     {"jup_b9_heli_1_searched",nullptr},{"jup_b9_blackbox_decrypting",nullptr},{"jup_b9_blackbox_decrypting",nullptr},996,998,975,978,false},
    {"zat_b3_stalker_tech_produce_62_end","dialogs_zaton.if_actor_has_zat_a23_gauss_rifle_docs","dialogs_zaton.give_zat_a23_gauss_rifle_docs","zat_a23_gauss_rifle_docs","zaton","zat_a2_stalker_mechanic","stalker","pri_a17_task_find_gauss_rifle",
     {},{"zat_b3_actor_give_documents"},{"zat_b3_actor_give_documents","zat_a23_produce_62_bring_documentation"},1300,1302,1292,1294,false},
    {"zat_a2_linker_b14_quest_sell_artefact","dialogs_zaton.actor_has_artefact","dialogs_zaton.zat_b14_transfer_artefact","af_quest_b14_twisted","zaton","zat_a2_stalker_barmen","stalker","zat_b14_learn_about_strange_occurrence",
     {"zat_a2_linker_b14_quest_strange_item_told"},{"zat_b14_quest_sell_artefact"},{"zat_b14_give_item_linker"},226,228,220,224,true},
    {"zat_a2_linker_b14_quest_done","dialogs_zaton.actor_has_artefact","dialogs_zaton.zat_b14_transfer_artefact","af_quest_b14_twisted","zaton","zat_a2_stalker_barmen","stalker","zat_b14_learn_about_strange_occurrence",
     {"zat_b14_take_item","zat_b14_recon_place"},{"zat_a2_linker_b14_quest_strange_item_done"},{"zat_b14_give_item_linker","zat_a2_linker_b14_quest_strange_item_done","zat_a2_linker_b14_quest_strange_item_lost_artefact"},226,228,220,224,true}
}};
inline const Rule* find(std::string_view topic){for(const auto& r:rules)if(topic==r.topic)return &r;return nullptr;}
}
