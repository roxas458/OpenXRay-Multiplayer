#pragma once
#include "stock_task_reward_source.hpp"
#include "stock_story_zone_script.hpp"

namespace oxrmp::stock_task_completion {
using Flags=stock_story_zone::Flags;
namespace src=stock_dynamic_reward::source;
struct Recipe {
    std::string task;
    unsigned dependency{},slot{};
    std::string condition,on_complete;
    Flags requirements,completion_effects,world_effects;
};
inline std::optional<Flags> pure_flags(std::string_view text){
    Flags result;if(text.empty())return result;
    if(text.front()!='%'||text.back()!='%')return {};
    text.remove_prefix(1);text.remove_suffix(1);
    if(!stock_story_zone::parse_flags(text,result,true)||result.empty())return {};
    return result;
}
inline std::optional<Recipe> recipe(std::string_view file,std::string_view task,unsigned dependency){
    // These are declarative, no-personal-payout task completions. Leave all
    // callbacks to the original script engine; this only describes their
    // existing unambiguous positive/negative condition and flag-only effects.
    if(!src::identifier(task)||dependency<6||dependency>8)return {};
    const std::string wanted="["+std::string(task)+"]";std::map<std::string,std::string> values;bool active=false,seen=false;
    while(!file.empty()){
        auto end=file.find('\n');if(end==file.npos)end=file.size();auto line=src::trim(file.substr(0,end));
        file.remove_prefix(std::min(file.size(),end+1));line=src::trim(line.substr(0,line.find(';')));
        if(line.empty())continue;
        if(line.front()=='['){active=line==wanted;if(active){if(seen)return {};seen=true;}continue;}
        if(!active)continue;
        const auto eq=line.find('=');if(eq==line.npos)return {};
        const auto key=src::trim(line.substr(0,eq));if(!src::name(key)||!values.emplace(std::string(key),src::compact(line.substr(eq+1))).second)return {};
    }
    if(!seen||values.count("reward_item")||values.count("reward_money"))return {};
    const auto world=pure_flags(values["on_complete"]);if(!world)return {};
    std::optional<Recipe> result;constexpr std::string_view prefix="condlist_";
    for(const auto& row:values){
        if(row.first.substr(0,prefix.size())!=prefix||row.second.find("}complete")==std::string::npos)continue;
        if(result)return {};
        const auto number=src::number(std::string_view(row.first).substr(prefix.size()));if(!number||*number>=64||row.second.empty()||row.second.front()!='{')return {};
        const auto close=row.second.find('}');if(close==row.second.npos)return {};
        Flags need;if(!stock_story_zone::parse_flags(std::string_view(row.second).substr(1,close-1),need,false)||
            !std::any_of(need.begin(),need.end(),[](const auto& f){return f.required;}))return {};
        constexpr std::string_view complete="complete";
        auto tail=std::string_view(row.second).substr(close+1);if(tail.substr(0,complete.size())!=complete)return {};tail.remove_prefix(complete.size());
        const auto effects=pure_flags(tail);if(!effects)return {};
        result=Recipe{std::string(task),dependency,*number,row.second,values["on_complete"],std::move(need),*effects,*world};
    }
    return result;
}
inline bool trigger(const Recipe& r,std::string_view flag){
    return std::any_of(r.requirements.begin(),r.requirements.end(),[&](const auto& f){return f.required&&f.name==flag;});
}
}
