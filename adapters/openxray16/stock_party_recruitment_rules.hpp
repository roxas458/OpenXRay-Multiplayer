#pragma once
#include <string_view>

namespace oxrmp::stock_party_recruitment {
inline constexpr std::string_view predicate="dialog_manager.precondition_is_phrase_disabled";
inline constexpr std::string_view inert_action="dialog_manager.action_disable_phrase";
inline constexpr std::string_view vano="jup_a10_stalker_vano_pripyat_group";
inline constexpr std::string_view monolith="jup_b4_monolith_squad_leader_pripyat_group";
inline constexpr bool topic(std::string_view id)noexcept{return id==vano||id==monolith;}
inline constexpr bool allowed(std::string_view name,std::string_view id,std::string_view phrase)noexcept{
    return name==predicate&&topic(id)&&phrase.empty(); // stock topic Precondition passes empty next-phrase ID
}
inline constexpr bool contact(std::string_view id,std::string_view specific,std::string_view community)noexcept{
    if(id==vano)return specific=="jup_a10_stalker_vano"&&community=="stalker";
    if(id!=monolith)return false;
    return (community=="dolg"&&(specific=="jup_b4_monolith_squad_leader_duty_skin"||specific=="jup_b4_monolith_squad_leader_duty_mon_skin"))||
        (community=="freedom"&&(specific=="jup_b4_monolith_squad_leader_freedom_skin"||specific=="jup_b4_monolith_squad_leader_freedom_mon_skin"));
}
inline constexpr bool available(bool disabled,bool quest_disabled)noexcept{return !disabled&&!quest_disabled;}
}
