#pragma once
#include <cstdint>
#include <string_view>
namespace oxrmp::script_dialogue {
// Tagged identity source, never a substitute numeric ALife story id.
// registered denotes the exact host-derived stock registry identity of any
// authored NPC, not a peer-supplied alias. Existing tag ordinals stay fixed.
enum class Person : std::uint8_t { none, kovalsky, vano, beard, registered };
inline constexpr bool is_generic(Person p)noexcept{return p==Person::registered;}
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
struct CommitRule{
    Person person;
    const char *topic,*phrase,*flag,*task,*required,*other_have,*other_lack;
    // Some original topics list earlier exclusions before their own give.
    // Keep that authored order for exact comparison with the installed XML.
    const char *before_lack=nullptr,*before_lack2=nullptr;
};
inline constexpr CommitRule commits[]={
    {Person::beard,evacuation_topic,"0",evacuation_asked,evacuation_task,"zat_b28_heli_3_searched",nullptr,"jup_b9_blackbox_decrypted"},
    {Person::vano,"jup_a10_vano_back_1","1",vano_debt_flag,vano_debt_task,"jup_a10_vano_give_task","jup_a10_bandit_out",nullptr},
    {Person::vano,"jup_a10_vano_back_2","1",vano_debt_flag,vano_debt_task,"jup_a10_vano_give_task","jup_a10_bandit_take_money",nullptr},
    {Person::vano,"jup_a10_vano_back_3","1",vano_debt_flag,vano_debt_task,"jup_a10_vano_give_task","jup_a10_bandit_take_all_money",nullptr},
    {Person::vano,"jup_a10_stalker_vano_need_outfit","1","jup_a10_stalker_vano_need_outfit_told","jup_b218_stalker","jup_a9_tech_way_info","jup_b218_stalker_agreed",nullptr},
    {Person::beard,"zat_b22_barmen_about_vampire_actor1","1","zat_b38_disappearance_stalkers_find_cop_near_port_krans_give","zat_b38_disappearance_stalkers","zat_b22_stalker_cop_place",nullptr,nullptr,"zat_b22_stalker_vampire"},
    {Person::beard,"zat_b22_barmen_about_vampire_actor3","1","zat_b22_find_proof","zat_b38_disappearance_stalkers","zat_b38_disappearance_stalkers_tell_barmen_about_medic_give",nullptr,nullptr,"zat_b22_stalker_vampire_story","zat_b22_actor_has_proof"},
};
inline constexpr const CommitRule* commit_rule(Person p,std::string_view topic)noexcept{
    for(const auto& row:commits)if(row.person==p&&topic==row.topic)return &row;
    return nullptr;
}
inline constexpr bool permits_commit(Person p)noexcept{return p==Person::beard||p==Person::vano||p==Person::kovalsky||is_generic(p);}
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
    return numeric==UINT32_MAX?(rule(p)!=nullptr||is_generic(p)):p==Person::none;
}
}
