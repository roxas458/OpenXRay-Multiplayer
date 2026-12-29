#pragma once
#include <optional>
#include <string_view>
// Original CoP "The Hit": both dialogue predicates are speaker-independent.
// The victim squad is read from the canonical story registry, not the NPC
// roster near the host camera (an offline squad can still exist).
namespace oxrmp::stock_raid {
struct Rule{std::string_view callback,topic;unsigned begin,end;bool absent;};
inline constexpr Rule rules[]{
    {"dialogs_zaton.zat_b7_squad_alive","zat_a2_stalker_barmen_b7_actor_start",11091,11210,false},
    {"dialogs_zaton.zat_b7_killed_self_precond","zat_b7_killed_self_actor_dialog",10781,11029,true}
};
inline constexpr char squad[]="zat_b7_stalkers_victims_1",met[]="zat_b7_stalkers_raiders_meet",gone[]="zat_b7_victims_disappeared";
inline const Rule* find(std::string_view cb){for(const auto& r:rules)if(cb==r.callback)return &r;return nullptr;}
inline const Rule* topic(std::string_view id){for(const auto& r:rules)if(id==r.topic)return &r;return nullptr;}
inline bool contact(const Rule& r,std::string_view profile,std::string_view community){
    if(community!="stalker")return false;
    return r.absent?profile=="zat_b7_stalker_raider_leader":(profile=="zat_a2_stalker_barmen"||profile=="zat_b38_stalker_cop");
}
template<class Read>std::optional<bool> result(const Rule& r,bool squad_exists,Read flag){
    if(!r.absent)return squad_exists;
    const auto a=flag(met);const auto b=flag(gone);if(!a||!b)return {};
    return !squad_exists&&!*a&&!*b;
}
}
