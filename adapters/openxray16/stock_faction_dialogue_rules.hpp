#pragma once
#include <algorithm>
#include <array>
#include <optional>
#include <string_view>

namespace oxrmp::stock_faction_dialogue {
enum class Relation{friend_,neutral,enemy};
enum class Test{friend_,neutral,enemy,not_enemy};
struct Rule{std::string_view callback;unsigned begin,end;bool duty;Test test;std::string_view delegate{};};
// Exact original leaf ranges in the already pinned dialogs_jupiter.script.
// No reproduced script bodies. Recruitment decisions use canonical story
// faction goodwill, never a guest's default profile or a synthesized flag.
inline constexpr std::array<Rule,8> rules{{
    {"dialogs_jupiter.jup_b4_is_actor_not_enemies_to_freedom",40003,40088,false,Test::not_enemy,"dialogs_jupiter.jup_b4_is_actor_enemies_to_freedom"},
    {"dialogs_jupiter.jup_b4_is_actor_enemies_to_freedom",40165,40265,false,Test::enemy},
    {"dialogs_jupiter.jup_b4_is_actor_friend_to_freedom",40341,40442,false,Test::friend_},
    {"dialogs_jupiter.jup_b4_is_actor_neutral_to_freedom",40519,40621,false,Test::neutral},
    {"dialogs_jupiter.jup_b4_is_actor_not_enemies_to_dolg",40701,40783,true,Test::not_enemy,"dialogs_jupiter.jup_b4_is_actor_enemies_to_dolg"},
    {"dialogs_jupiter.jup_b4_is_actor_enemies_to_dolg",40857,40957,true,Test::enemy},
    {"dialogs_jupiter.jup_b4_is_actor_friend_to_dolg",41030,41131,true,Test::friend_},
    {"dialogs_jupiter.jup_b4_is_actor_neutral_to_dolg",41205,41307,true,Test::neutral}
}};
inline const Rule* find(std::string_view name)noexcept{auto f=std::find_if(rules.begin(),rules.end(),[&](const Rule& r){return r.callback==name;});return f==rules.end()?nullptr:&*f;}
inline constexpr std::string_view topic(bool duty){return duty?"jup_a6_duty_leader_b4_monolith_squad_dialog":"jup_a6_freedom_leader_b4_monolith_squad_dialog";}
inline constexpr std::string_view leader(bool duty){return duty?"jup_a6_duty_leader":"jup_a6_freedom_leader";}
inline constexpr std::string_view community(bool duty){return duty?"dolg":"freedom";}
inline constexpr std::string_view told(bool duty){return duty?"jup_a6_duty_leader_b4_monolith_squad_dialog_1_told":"jup_a6_freedom_leader_b4_monolith_squad_dialog_1_told";}
inline constexpr bool allows(const Rule& r,std::string_view id,std::string_view phrase,bool npc_first)noexcept{
    if(!npc_first||id!=topic(r.duty))return false;
    switch(r.test){
    case Test::not_enemy:return phrase=="1";
    case Test::enemy:return phrase=="3";
    case Test::neutral:return phrase==(r.duty?"1111111":"11111");
    case Test::friend_:return phrase==(r.duty?"1111112":"11112");
    }return false;
}
// The exact original Duty leader NPC-first greeting asks the same
// reviewed canonical relation, selecting one of three terminal NPC lines.
inline constexpr std::string_view duty_start="jup_a6_duty_leader_start_dialog";
inline constexpr bool allows_start(const Rule& r,std::string_view id,std::string_view phrase)noexcept{
    return r.duty&&id==duty_start&&((r.test==Test::enemy&&phrase=="11")||
        (r.test==Test::neutral&&phrase=="12")||(r.test==Test::friend_&&phrase=="13"));
}
inline constexpr bool evaluate(const Rule& r,Relation relation)noexcept{
    switch(r.test){
    case Test::friend_:return relation==Relation::friend_;
    case Test::neutral:return relation==Relation::neutral;
    case Test::enemy:return relation==Relation::enemy;
    case Test::not_enemy:return relation!=Relation::enemy;
    }return false;
}
}
