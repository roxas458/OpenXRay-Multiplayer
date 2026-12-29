#pragma once
#include "stock_universal_dialogue.hpp"
#include <array>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <utility>

// Host-only proof for the four actual vanilla NPC "about quests" graphs.
// Never send internal Lua pointers, raw IDs or quest cache to a peer.
namespace oxrmp::stock_quest_inquiry {
struct Topic {std::string_view id,community,predicate;unsigned nodes;};
inline constexpr Topic topics[]{
    {"about_quests_dialog_stalkers","stalker","dialogs.npc_stalker",96},
    {"about_quests_dialog_bandit","bandit","dialogs.npc_bandit",71},
    {"about_quests_dialog_freedom","freedom","dialogs.npc_freedom",75},
    {"about_quests_dialog_dolg","dolg","dialogs.npc_dolg",75}
};
inline const Topic* find(std::string_view id){for(const auto& t:topics)if(t.id==id)return &t;return nullptr;}
inline constexpr std::string_view disabled="dialog_manager.precondition_is_phrase_disabled",disable="dialog_manager.action_disable_quest_phrase";
inline const std::vector<std::string>& original_choices(){
    static const std::vector<std::string> ids{"2","3","4","5","50","6","8","9","10","11","12","13","14","15","18","19","20","17","30","40","7","16","98"};
    return ids;
}
// Stock callbacks use these literal smart aliases (not the misleading
// suffix in the Lua function name). The original helper obtains the exact
// registered native NPC terrain; an unknown lookup is not a negative result.
struct TerrainRule{std::string_view callback,terrain;unsigned begin,end;bool invert;};
inline constexpr TerrainRule terrain_rules[]{
    {"dialogs.squad_not_in_smart_b101","zat_b101",22384,22491,true},
    {"dialogs.squad_not_in_smart_b103","zat_b103",22558,22665,true},
    {"dialogs.squad_not_in_smart_b104","zat_b104",22732,22839,true},
    {"dialogs.squad_not_in_smart_b213","jup_b213",22906,23013,true},
    {"dialogs.squad_not_in_smart_b214","jup_b214",23080,23187,true},
    {"dialogs.squad_not_in_smart_b304","pri_b304_monsters_smart_terrain",23254,23384,true},
    {"dialogs.squad_not_in_smart_b303","pri_b303",23451,23558,true},
    {"dialogs.squad_not_in_smart_b40","zat_b40_smart_terrain",23624,23744,true},
    {"dialogs.squad_not_in_smart_b18","zat_b18",23810,23916,true},
    {"dialogs.squad_not_in_smart_b6","jup_b41",23981,24087,true},
    {"dialogs.squad_not_in_smart_b205","jup_b205_smart_terrain",24154,24275,true},
    {"dialogs.squad_not_in_smart_b47","jup_b47",24341,24447,true},
    {"dialogs.squad_in_smart_zat_base","zat_stalker_base_smart",24514,24631,false},
    {"dialogs.squad_in_smart_jup_b25","jup_a6",24697,24798,false}
};
inline const TerrainRule* terrain_rule(std::string_view cb){for(const auto& r:terrain_rules)if(r.callback==cb)return &r;return nullptr;}
inline std::optional<bool> terrain_pass(const TerrainRule& rule,const std::optional<stock_universal::Smart>& terrain){
    if(!terrain||!stock_universal::valid(*terrain))return {};
    return (terrain->entity&&std::string_view(terrain->name)==rule.terrain)!=rule.invert;
}
struct Cache{
    const void* predicate{};const void* action{};const void* ordinary{};const void* quest{};
    const void* ordinary_owner{};const void* quest_owner{};
    std::map<std::string,std::pair<int,int>> states; // -1=nil, 0=false, 1=true
    bool operator==(const Cache& b)const{return predicate==b.predicate&&action==b.action&&ordinary==b.ordinary&&quest==b.quest&&
        ordinary_owner==b.ordinary_owner&&quest_owner==b.quest_owner&&states==b.states;}
};
inline bool available(const Cache& cache,std::string_view id){
    const auto at=cache.states.find(std::string(id));
    return at!=cache.states.end()&&at->second.first!=1&&at->second.second!=1;
}
inline bool valid(const Cache& c){
    if(!c.predicate||!c.action||!c.ordinary||!c.quest||c.ordinary==c.quest||c.states.size()!=22)return false;
    for(const auto& id:original_choices()){
        if(id=="98")continue;
        const auto row=c.states.find(id);if(row==c.states.end())return false;
        const auto [a,b]=row->second;
        if(a< -1||a>1||b< -1||b>1||(!c.ordinary_owner&&a!= -1)||(!c.quest_owner&&b!= -1))return false;
    }
    return true;
}
struct Question{
    std::string id;std::vector<std::string> replies; // actual native reply IDs in stock goodwill order
    bool operator==(const Question& b)const{return id==b.id&&replies==b.replies;}
};
struct Read{
    const void* graph{};Cache cache;std::vector<Question> questions;std::optional<stock_universal::Smart> terrain;
    bool operator==(const Read& b)const{return graph==b.graph&&cache==b.cache&&questions==b.questions&&terrain==b.terrain;}
};
inline bool valid(const Read& r){
    if(!r.graph||!valid(r.cache)||r.questions.empty()||r.questions.size()>7||(r.terrain&&!stock_universal::valid(*r.terrain)))return false; // one authentic exit in 8-row native offer
    std::set<std::string> used;
    for(const auto& q:r.questions){
        if(!available(r.cache,q.id)||!used.insert(q.id).second||q.replies.empty()||q.replies.size()>9)return false;
        std::set<std::string> replies;for(const auto& id:q.replies)if(id.empty()||!replies.insert(id).second)return false;
    }
    return true;
}
}
