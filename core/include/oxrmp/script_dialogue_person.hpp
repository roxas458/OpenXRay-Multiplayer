#pragma once
#include <cstdint>
namespace oxrmp::script_dialogue {
// This is a closed identity dimension, never a substitute numeric ALife story id.
enum class Person : std::uint8_t { none, kovalsky, vano, beard };
inline constexpr char colonel[]="pri_a17_military_colonel_kovalski";
inline constexpr char greeting[]="pri_a17_military_base_commander_start";
inline constexpr char sentry[]="pri_a16_colonel_a21_about_sentry_dialog";
inline constexpr char vano_key[]="jup_a10_stalker_vano";
inline constexpr char vano_start[]="jup_a10_vano_help_dialog";
inline constexpr char vano_topic[]="jup_a10_vano_back_4";
inline constexpr char beard_key[]="zat_a2_stalker_barmen";
inline constexpr char beard_start[]="zat_a2_stalker_barmen_start_dialog";
inline constexpr char beard_topic[]="zat_a2_stalker_barmen_actor_info";
struct Rule{Person person;const char *key,*level,*faction,*start,*topic;};
inline constexpr Rule rules[]={
    {Person::kovalsky,colonel,"pripyat","army",greeting,sentry},
    {Person::vano,vano_key,"jupiter","stalker",vano_start,vano_topic},
    {Person::beard,beard_key,"zaton","stalker",beard_start,beard_topic},
};
inline constexpr const Rule* rule(Person person)noexcept{
    for(const auto& row:rules)if(row.person==person)return &row;
    return nullptr;
}
inline constexpr bool valid(std::uint32_t numeric,Person p)noexcept{
    return numeric==UINT32_MAX?rule(p)!=nullptr:p==Person::none;
}
}
