#pragma once
#include <cstdint>
#include <string_view>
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
// Exact original evacuation inquiry, a single canonical authored info flag.
inline constexpr char evacuation_topic[]="zat_a2_stalker_barmen_army";
inline constexpr char evacuation_asked[]="zat_a2_stalker_barmen_evacuation_asked";
inline constexpr char evacuation_task[]="zat_b107_evacuation_zaton";
inline constexpr char vano_debt_flag[]="jup_a10_vano_give_task_end";
inline constexpr char vano_debt_task[]="jup_a10_actor_agree_back_vano_duties";
// Closed host-only authored choices. The peer still sends only an offer
// ordinal, never a task, flag, branch name or proposed speaker.
struct CommitRule{Person person;const char *topic,*phrase,*flag,*task,*required,*other_have,*other_lack;};
inline constexpr CommitRule commits[]={
    {Person::beard,evacuation_topic,"0",evacuation_asked,evacuation_task,"zat_b28_heli_3_searched",nullptr,"jup_b9_blackbox_decrypted"},
    {Person::vano,"jup_a10_vano_back_1","1",vano_debt_flag,vano_debt_task,"jup_a10_vano_give_task","jup_a10_bandit_out",nullptr},
    {Person::vano,"jup_a10_vano_back_2","1",vano_debt_flag,vano_debt_task,"jup_a10_vano_give_task","jup_a10_bandit_take_money",nullptr},
    {Person::vano,"jup_a10_vano_back_3","1",vano_debt_flag,vano_debt_task,"jup_a10_vano_give_task","jup_a10_bandit_take_all_money",nullptr},
};
inline constexpr const CommitRule* commit_rule(Person p,std::string_view topic)noexcept{
    for(const auto& row:commits)if(row.person==p&&topic==row.topic)return &row;
    return nullptr;
}
inline constexpr bool permits_commit(Person p)noexcept{return p==Person::beard||p==Person::vano;}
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
