#pragma once
#include "stock_alife_condition_rules.hpp"
#include "stock_story_life_rules.hpp"
#include "stock_raid_rules.hpp"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace oxrmp::stock_registry_world {
// One frame covers one host world, including masked, ineligible branches.
struct Snapshot {
    std::optional<std::string> level;
    std::optional<bool> surge_running;
    std::optional<std::pair<std::string,std::string>> native_npc;
    std::map<unsigned,std::string> leaders;
    std::optional<std::string> raid_squad;
};
inline bool symbol(std::string_view s) {
    return !s.empty()&&s.size()<=64&&std::all_of(s.begin(),s.end(),[](char c){
        return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c==':';
    });
}
inline bool object_id(std::string_view s) {
    if(s.empty()||s.size()>5||s.front()=='0')return false;
    unsigned id=0;for(char c:s){if(c<'0'||c>'9')return false;id=id*10+unsigned(c-'0');}
    return id<65535;
}
// Independently re-read the decision from the native review's evidence;
// never evaluate Lua, use peer-supplied state, or assume missing means false.
template<class Flag> bool matches(Snapshot& snap,const std::string& cb,const std::string& shape,bool passed,Flag flag) {
    if(shape.empty()||shape.size()>128)return false;
    for(const char* zone:{"zaton","jupiter","pripyat"}){
        const bool positive=cb==std::string("dialogs.level_")+zone;
        if(!positive&&cb!=std::string("dialogs.not_level_")+zone)continue;
        const auto prefix=std::string(positive?"stock_level_is=":"stock_level_not=")+zone+";current=";
        if(shape.compare(0,prefix.size(),prefix)!=0)return false;
        const auto current=shape.substr(prefix.size());
        if(!symbol(current)||(snap.level&&*snap.level!=current)||passed!=((current==zone)==positive))return false;
        snap.level=current;return true;
    }
    const bool running=cb=="dialogs.is_surge_running";
    if(running||cb=="dialogs.is_surge_not_running"){
        const std::string prefix=running?"stock_surge_running:":"stock_surge_finished:";
        const bool started=shape==prefix+"10";
        if((!started&&shape!=prefix+"01")||(snap.surge_running&&*snap.surge_running!=started)||passed!=(started==running))return false;
        snap.surge_running=started;return true;
    }
    if(cb=="dialogs.npc_stalker"||cb=="dialogs.npc_bandit"){
        constexpr std::string_view prefix="stock_npc_community:";
        if(shape.compare(0,prefix.size(),prefix)!=0)return false;
        const auto rest=shape.substr(prefix.size());const auto split=rest.find(':');if(split==std::string::npos)return false;
        const auto id=rest.substr(0,split),faction=rest.substr(split+1);
        if(!object_id(id)||(!symbol(faction))||passed!=(faction==cb.substr(12)))return false;
        const auto row=std::make_pair(id,faction);
        if(snap.native_npc&&*snap.native_npc!=row)return false;snap.native_npc=row;return true;
    }
    if(const auto* rule=stock_raid::find(cb)){
        const std::string prefix="stock_raid_squad:";
        if(shape.compare(0,prefix.size(),prefix)!=0)return false;
        const auto id=shape.substr(prefix.size());const bool exists=id!="absent";
        if((exists&&!object_id(id))||(snap.raid_squad&&*snap.raid_squad!=id))return false;
        const auto value=stock_raid::result(*rule,exists,flag);if(!value||*value!=passed)return false;
        snap.raid_squad=id;return true;
    }
    if(const auto* rule=stock_alife_condition::find(cb)){
        if(shape!="stock_alife_info:"+cb)return false;
        const auto value=stock_alife_condition::evaluate(*rule,flag);
        return value&&*value==passed;
    }
    if(const auto* rule=stock_story_life_condition::find(cb)){
        const auto decision=stock_story_life_condition::decide(*rule,flag);if(!decision)return false;
        const auto prefix="stock_monolith:"+cb+":";
        if(decision->direct)return shape==prefix+"direct:"+std::to_string(decision->leader)&&passed==*decision->direct;
        const auto branch=prefix+std::to_string(decision->leader)+":";
        if(shape.compare(0,branch.size(),branch)!=0)return false;
        const auto row=shape.substr(branch.size());const auto split=row.find(':');if(split==std::string::npos)return false;
        const auto id=row.substr(0,split),state=row.substr(split+1);const bool alive=state=="alive";
        if((!alive&&state!="dead")||(id=="absent"?alive:!object_id(id))||passed!=(alive!=decision->invert))return false;
        const auto prior=snap.leaders.emplace(decision->leader,row);return prior.second||prior.first->second==row;
    }
    return false;
}
}
