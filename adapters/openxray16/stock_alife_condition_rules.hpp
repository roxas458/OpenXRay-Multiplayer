#pragma once
#include <algorithm>
#include <array>
#include <optional>
#include <string_view>

namespace oxrmp::stock_alife_condition {
// All source ranges are from the exact privately supplied original CoP
// scripts. They identify whole leaf bodies, including their closing end.
// Only identifiers/Boolean semantics are authored here, not retail scripts.
enum class Logic { toolkit, different, not_all, either, neither, medic, scan, no_pending, helicopters_pending, scientists_ready, scientists_unavailable, employment_open, both, owl_information };
struct Rule {
    std::string_view callback;
    unsigned file,begin,end,count;
    Logic logic;
    std::array<std::string_view,6> flags;
    std::string_view delegate{};
};
inline constexpr std::array<Rule,18> rules{{
    {"dialogs.quest_dialog_heli_precond",0,21067,21424,6,Logic::helicopters_pending,
        {"jup_b9_heli_1_searched","zat_b100_heli_2_searched","zat_b28_heli_3_searched","jup_b8_heli_4_searched","zat_b101_heli_5_searched","pri_b305_actor_wondered_done"}},
    {"dialogs.quest_dialog_toolkits_precond",0,22050,22315,4,Logic::toolkit,
        {"zat_a2_mechanic_toolkit_search","zat_b3_task_end","jup_b217_tech_instruments_start","jup_b217_task_end"}},
    {"dialogs.quest_dialog_military_precond",0,21497,21752,2,Logic::different,
        {"zat_b28_heli_3_searched","jup_b9_blackbox_decrypted"}},
    {"dialogs.quest_dialog_squad_precond",0,21822,21977,3,Logic::not_all,
        {"jup_b218_monolith_hired","jup_b218_soldier_hired","jup_a10_vano_agree_go_und"}},
    {"dialogs.dolg_can_not_work_for_sci",0,25608,25741,2,Logic::either,
        {"jup_a6_freedom_leader_bunker_guards_work","jup_a6_freedom_leader_bunker_scan_work"}},
    {"dialogs.dolg_can_work_for_sci",0,25400,25539,2,Logic::neither,
        {"jup_a6_freedom_leader_bunker_guards_work","jup_a6_freedom_leader_bunker_scan_work"}},
    {"dialogs.freedom_can_work_for_sci",0,25809,25942,2,Logic::neither,
        {"jup_a6_duty_leader_bunker_guards_work","jup_a6_duty_leader_bunker_scan_work"}},
    {"dialogs.freedom_can_not_work_for_sci",0,26014,26141,2,Logic::either,
        {"jup_a6_duty_leader_bunker_guards_work","jup_a6_duty_leader_bunker_scan_work"}},
    {"dialogs_jupiter.jup_b202_medic_dialog_precondition",1,31595,31780,3,Logic::medic,
        {"jup_b218_gather_squad_complete","jup_b202_polustanok","jup_b52_medic_testimony"}},
    {"dialogs_jupiter.jup_b6_scientist_nuclear_physicist_scan_anomaly_precond",1,17560,17772,3,Logic::scan,
        {"jup_b6_b32_quest_active","jup_b6_give_task","jup_b32_task_addon_start"}},
    {"dialogs_jupiter.jup_b32_task_give_dialog_precond",1,17848,17981,2,Logic::no_pending,
        {"jup_b32_task_start","jup_b32_task_end"}},
    {"dialogs_jupiter.jup_b6_actor_can_start",1,25632,25924,5,Logic::scientists_ready,
        {"jup_b1_squad_is_dead","jup_b6_freedom_employed","jup_b6_duty_employed","jup_b6_gonta_employed","jup_b6_exprisoner_work_on_sci"}},
    {"dialogs_jupiter.jup_b6_actor_can_not_start",1,25994,26066,5,Logic::scientists_unavailable,
        {"jup_b1_squad_is_dead","jup_b6_freedom_employed","jup_b6_duty_employed","jup_b6_gonta_employed","jup_b6_exprisoner_work_on_sci"},
        "dialogs_jupiter.jup_b6_actor_can_start"},
    {"dialogs_jupiter.jup_b47_actor_can_take_task",1,44088,44293,2,Logic::different,
        {"jup_b6_task_done","jup_b6_task_fail"}},
    {"dialogs_zaton.zat_b106_soroka_gone",2,55438,55562,2,Logic::either,
        {"jup_b25_flint_blame_done_to_duty","jup_b25_flint_blame_done_to_freedom"}},
    // Original scientist employment is global campaign progress. It must not depend on host inventory.
    {"dialogs_jupiter.jup_b47_employ_squad",1,44357,44740,4,Logic::employment_open,
        {"jup_b47_bunker_guards_started","jup_b47_bunker_guards_done","jup_b6_employ_stalker","jup_b6_employed_stalker"}},
    {"dialogs_pripyat.pri_a17_sokolov_is_not_at_base",3,8773,9056,2,Logic::both,
        {"pri_a15_sokolov_out","pas_b400_sokolov_dead"}},
    {"dialogs_zaton.zat_b30_owl_can_say_about_heli",2,1712,2151,6,Logic::owl_information,
        {"zat_b28_heli_3_searched","zat_b100_heli_2_searched","zat_b101_heli_5_searched","zat_b30_owl_scat_1","zat_b30_owl_scat_2","zat_b30_owl_scat_3"}}
}};
inline const Rule* find(std::string_view name) noexcept {
    const auto found=std::find_if(rules.begin(),rules.end(),[&](const Rule& rule){return rule.callback==name;});
    return found==rules.end()?nullptr:&*found;
}
// Read EVERY bound canonical flag even where the original Boolean expression
// would short-circuit. This preserves stale-visit detection when a masked
// world flag changes and never observes another member's private inventory.
template<class Read> std::optional<bool> evaluate(const Rule& rule,Read&& read){
    if(rule.count==0||rule.count>rule.flags.size())return {};
    std::array<bool,6> f{};
    for(unsigned i=0;i<rule.count;++i){
        if(rule.flags[i].empty())return {};
        const auto value=read(rule.flags[i]);
        if(!value)return {};
        f[i]=*value;
    }
    switch(rule.logic){
    case Logic::toolkit: return rule.count==4?std::optional<bool>((f[0]&&!f[1])||(f[2]&&!f[3])):std::nullopt;
    case Logic::different: return rule.count==2?std::optional<bool>(f[0]!=f[1]):std::nullopt;
    case Logic::not_all: return rule.count==3?std::optional<bool>(!(f[0]&&f[1]&&f[2])):std::nullopt;
    case Logic::either: return rule.count==2?std::optional<bool>(f[0]||f[1]):std::nullopt;
    case Logic::neither: return rule.count==2?std::optional<bool>(!f[0]&&!f[1]):std::nullopt;
    case Logic::medic: return rule.count==3?std::optional<bool>(f[0]?!f[1]:!f[2]):std::nullopt;
    case Logic::scan: return rule.count==3?std::optional<bool>(f[0]&&!(f[1]&&f[2])):std::nullopt;
    case Logic::no_pending: return rule.count==2?std::optional<bool>(!f[0]||f[1]):std::nullopt;
    case Logic::helicopters_pending: return rule.count==6?std::optional<bool>(!f[5]&&!(f[0]&&f[1]&&f[2]&&f[3]&&f[4])):std::nullopt;
    case Logic::scientists_ready: return rule.count==5?std::optional<bool>(!f[0]||f[1]||f[2]||f[3]||f[4]):std::nullopt;
    case Logic::scientists_unavailable: return rule.count==5?std::optional<bool>(f[0]&&!f[1]&&!f[2]&&!f[3]&&!f[4]):std::nullopt;
    case Logic::employment_open: return rule.count==4?std::optional<bool>((f[0]&&!f[1])||(f[2]&&!f[3])):std::nullopt;
    case Logic::both: return rule.count==2?std::optional<bool>(f[0]&&f[1]):std::nullopt;
    case Logic::owl_information: return rule.count==6?std::optional<bool>((!f[0]&&!f[3])||(!f[1]&&!f[4])||(!f[2]&&!f[5])):std::nullopt;

    }
    return {};
}
}
