#pragma once
#include <array>
#include <string_view>
namespace oxrmp::stock_shared_turnin {
// The two authored two-phrase task hand-ins which transfer a single
// original shared quest PDA before the NPC's terminal info list. No
// personal supply, arbitrary Lua selector or caller-provided item ID.
struct Rule{
    const char* topic;const char* condition;const char* action;const char* item;const char* level;const char* profile;const char* faction;
    const char* task;std::array<const char*,2> have,lacks,gives;
    unsigned condition_first,condition_last,action_first,action_last;bool paid;
};
inline constexpr std::array<Rule,2> rules{{
    {"zat_b22_barmen_about_vampire_actor4","dialogs_zaton.zat_b22_actor_has_proof","dialogs_zaton.zat_b22_transfer_proof","zat_b22_medic_pda","zaton","zat_a2_stalker_barmen","stalker","zat_b38_disappearance_stalkers",
     {"zat_b38_disappearance_stalkers_tell_barmen_about_medic_give","zat_b22_actor_has_proof"},{"zat_b22_medic_story_talked","zat_b22_barmen_gave_reward"},{"zat_b22_barmen_gave_reward",nullptr},1592,1594,1596,1598,true},
    {"jup_b6_scientist_biochemist_anomalous_plant","dialogs_jupiter.actor_has_plant","dialogs_jupiter.actor_relocate_plant","jup_b206_plant","jupiter","jup_b6_scientist_biochemist","ecolog","jup_b206_anomalous_grove",
     {nullptr,nullptr},{"jup_b6_scientist_biochemist_anomalous_plant_done",nullptr},{"jup_b206_anomalous_grove_done","jup_b6_scientist_biochemist_anomalous_plant_done"},246,248,250,252,false}
}};
inline const Rule* find(std::string_view topic){for(const auto& r:rules)if(topic==r.topic)return &r;return nullptr;}
}
