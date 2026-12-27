#pragma once
#include <algorithm>
#include <array>
#include <optional>
#include <string_view>
namespace oxrmp::stock_story_life_condition {
enum class Mode{alive,dead_or_hired,dead_or_dolg,dead_or_freedom};
struct Rule{std::string_view callback;unsigned begin,end;Mode mode;};
inline constexpr std::array<Rule,4> rules{{
    {"dialogs.monolith_leader_is_alive",26209,26748,Mode::alive},
    {"dialogs.monolith_leader_dead_or_hired",26821,27445,Mode::dead_or_hired},
    {"dialogs.monolith_leader_dead_or_dolg",27517,28064,Mode::dead_or_dolg},
    {"dialogs.monolith_leader_dead_or_freedom",28139,28689,Mode::dead_or_freedom}
}};
inline const Rule* find(std::string_view name)noexcept{auto f=std::find_if(rules.begin(),rules.end(),[&](const Rule& r){return r.callback==name;});return f==rules.end()?nullptr:&*f;}
inline constexpr std::string_view freedom="jup_b4_monolith_squad_in_freedom",duty="jup_b4_monolith_squad_in_duty",hired="jup_b218_soldier_hired";
inline constexpr std::array<std::string_view,3> leaders{{"jup_b4_monolith_squad_leader_monolith_skin","jup_b4_monolith_squad_leader_freedom_skin","jup_b4_monolith_squad_leader_duty_skin"}};
struct Decision{std::optional<bool> direct;unsigned leader{};bool invert{};};
// Original branch ordering is significant: the Freedom flag is first if
// both faction flags are set. No synthetic death, faction or hiring state.
template<class Read>std::optional<Decision> decide(const Rule& rule,Read&& read){
    const auto f=read(freedom),d=read(duty);if(!f||!d)return {};
    if(rule.mode!=Mode::alive){const auto h=read(hired);if(!h)return {};if(*h)return Decision{true,0,false};}
    const unsigned selected=*f?1u:(*d?2u:0u);
    if((rule.mode==Mode::dead_or_dolg&&selected==1)||(rule.mode==Mode::dead_or_freedom&&selected==2))return Decision{true,selected,false};
    return Decision{{},selected,rule.mode!=Mode::alive};
}
}
