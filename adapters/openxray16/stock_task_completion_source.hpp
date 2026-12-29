#pragma once
#include "stock_task_reward_source.hpp"
#include "stock_story_zone_script.hpp"

namespace oxrmp::stock_task_completion {
namespace src=stock_dynamic_reward::source;
enum class Condition { info, actor_on_level, squad_exist };
struct Check{std::string name;bool required{};Condition kind=Condition::info;std::string argument;};
using Checks=std::vector<Check>;
struct CompletionRow {
    unsigned slot{},index{},list_size{};
    std::string source;
    Checks requirements;
    std::vector<src::Effect> effects;
};
struct WorldRow {Checks requirements;std::vector<src::Effect> effects;};
struct Recipe {
    std::string task;
    unsigned dependency{};
    std::string on_complete;
    std::vector<CompletionRow> terminals;
    std::vector<WorldRow> world_rows;
    // Aggregate only for exact original source/callback checks; the stock
    // Lua engine still chooses and performs its actual branch exactly once.
    std::vector<src::Effect> completion_effects,world_effects;
};
inline std::optional<std::vector<std::string_view>> branches(std::string_view source){
    std::vector<std::string_view> result;
    if(source.empty())return result;
    while(!source.empty()){
        const auto comma=source.find(',');const auto row=source.substr(0,comma);
        if(row.empty()||result.size()>=8)return {};
        result.push_back(row);if(comma==source.npos)break;
        source.remove_prefix(comma+1);if(source.empty())return {};
    }
    return result;
}
inline bool checks(std::string_view& text,Checks& result,bool required){
    if(text.empty()||text.front()!='{')return !required;
    const auto close=text.find('}');if(close==text.npos)return false;
    auto body=text.substr(1,close-1);
    while(!body.empty()){
        if(result.size()>=8)return false;Check check;const char sign=body.front();body.remove_prefix(1);
        check.required=sign=='+'||sign=='=';
        if(sign=='+'||sign=='-'){
            const auto stop=body.find_first_of("+-=!");
            const auto name=body.substr(0,stop);if(!src::identifier(name))return false;
            check.name=std::string(name);body.remove_prefix(name.size());
        }else if(sign=='='||sign=='!'){
            const auto open=body.find('('),end=body.find(')');if(open==body.npos||end==body.npos||end<=open+1)return false;
            const auto fn=body.substr(0,open),arg=body.substr(open+1,end-open-1);
            if(!src::identifier(arg))return false;
            if(fn=="actor_on_level")check.kind=Condition::actor_on_level;
            else if(fn=="squad_exist")check.kind=Condition::squad_exist;
            else return false; // no personal items, counter mutation, random or arbitrary Lua
            check.name=std::string(fn);check.argument=std::string(arg);body.remove_prefix(end+1);
        }else return false;
        for(const auto& old:result)if(old.kind==check.kind&&old.name==check.name&&old.argument==check.argument)return false;
        result.push_back(std::move(check));
    }
    if(result.empty())return false;text.remove_prefix(close+1);return true;
}
inline std::optional<Recipe> recipe(std::string_view file,std::string_view task,unsigned dependency){
    // No personal payout and bounded, explicit original conditional
    // completion rows. Keep original stock order and do not replay the
    // effects. An ambiguous currently eligible branch earns no receipt.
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
    Recipe result;result.task=std::string(task);result.dependency=dependency;result.on_complete=values["on_complete"];
    const auto world=branches(result.on_complete);if(!world)return {};
    for(std::size_t i=0;i<world->size();++i){
        auto tail=(*world)[i];WorldRow row;
        if(!checks(tail,row.requirements,false)||(row.requirements.empty()&&i+1!=world->size()))return {};
        auto effects=src::effects(tail);if(!effects||effects->empty())return {};
        row.effects=std::move(*effects);
        result.world_effects.insert(result.world_effects.end(),row.effects.begin(),row.effects.end());
        result.world_rows.push_back(std::move(row));
    }
    constexpr std::string_view prefix="condlist_",complete="complete";
    for(const auto& row:values){
        if(row.first.substr(0,prefix.size())!=prefix||row.second.find("}complete")==std::string::npos)continue;
        const auto number=src::number(std::string_view(row.first).substr(prefix.size()));if(!number||*number>=64||row.first!="condlist_"+std::to_string(*number))return {};
        const auto list=branches(row.second);if(!list||list->empty())return {};
        for(std::size_t i=0;i<list->size();++i){
            auto tail=(*list)[i];CompletionRow entry{*number,unsigned(i+1),unsigned(list->size()),row.second,{},{}};
            if(!checks(tail,entry.requirements,true)||tail.substr(0,complete.size())!=complete||result.terminals.size()>=16)return {};
            tail.remove_prefix(complete.size());
            auto effects=src::effects(tail);if(!effects)return {};
            entry.effects=std::move(*effects);
            result.completion_effects.insert(result.completion_effects.end(),entry.effects.begin(),entry.effects.end());
            result.terminals.push_back(std::move(entry));
        }
    }
    // Stock check_task is called by task_fail before task_complete.
    // Reject a completion effect that could alter a competing terminal
    // condition during that original double evaluation. Ordinary stock
    // effects still occur exactly as authored; the receipt never reruns them.
    for(const auto& effect:result.completion_effects)if(effect.flag){
        for(const auto& row:result.terminals)for(const auto& f:row.requirements)if(f.kind==Condition::info&&effect.name==f.name)return {};
    }
    return result.terminals.empty()?std::nullopt:std::optional<Recipe>(std::move(result));
}
inline bool trigger(const CompletionRow& r,std::string_view flag,bool positive=true){
    return std::any_of(r.requirements.begin(),r.requirements.end(),[&](const auto& f){return f.kind==Condition::info&&f.required==positive&&f.name==flag;});
}
inline bool trigger(const Recipe& r,std::string_view flag,bool positive=true){
    return std::any_of(r.terminals.begin(),r.terminals.end(),[&](const auto& b){return trigger(b,flag,positive);});
}
// Only an already-authored, uniquely eligible completion branch that
// includes the exact new guest flag can be attributed. Never choose for
// stock, execute a condition, or fabricate an original task result.
template<class Read>
std::optional<std::size_t> unique_satisfied(const Recipe& r,Read&& read){
    std::optional<std::size_t> result;
    for(std::size_t i=0;i<r.terminals.size();++i){
        bool pass=true;
        for(const auto& f:r.terminals[i].requirements){
            const auto actual=read(f);
            if(!actual)return {}; // unknown world identity cannot be treated as false
            if(*actual!=f.required){pass=false;break;}
        }
        if(pass){if(result)return {};result=i;}
    }
    return result;
}
}
