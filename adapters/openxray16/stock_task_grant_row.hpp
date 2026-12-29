#pragma once
#include "stock_story_zone_script.hpp"
#include "stock_task_reward_source.hpp"
#include <algorithm>
#include <optional>
#include <set>
namespace oxrmp::stock_task_grant {
namespace authored=stock_dynamic_reward::source;
struct AuthoredRow {
    stock_story_zone::Flags required;
    std::string destination,task,latch;
    std::vector<authored::Effect> effects;
    std::size_t selected{};
};
// These are only observed literal sibling action shapes in an exact
// mounted original row, not permission to dispatch the world effects.
// The actual original host Lua call stack owns the selected native grant.
inline bool grant_action(const authored::Effect& e){
    const auto& p=e.params;
    if(e.name=="give_task")return e.has_params&&p.size()==1&&authored::identifier(p[0]);
    if(e.name=="set_counter")return e.has_params&&p.size()==2&&authored::identifier(p[0])&&authored::number(p[1]);
    if(e.name=="spawn_object"||e.name=="spawn_object_in"||e.name=="create_squad")
        return e.has_params&&p.size()==2&&authored::identifier(p[0])&&authored::identifier(p[1]);
    if(e.name=="play_sound")return e.has_params&&p.size()==1&&authored::identifier(p[0]);
    if(e.name=="run_postprocess")return e.has_params&&p.size()==1&&authored::identifier(p[0]);
    if(e.name=="stop_postprocess")return e.has_params&&p.size()==1&&authored::number(p[0]);
    if(e.name=="enable_ui")return !e.has_params&&p.empty();
    return authored::shared_call(e);
}
// Interpret the active owner's mounted CInifile value; the name index is
// never treated as authority to grant an effect or mint a task.
inline std::optional<AuthoredRow> authored_row(std::string_view value,std::string_view trigger,std::string_view task,std::string_view active){
    if(value.empty()||value.size()>2048)return {};
    const auto compact=authored::compact(value);std::string_view s(compact);if(s.empty()||s.front()!='{'||s.back()!='%')return {};
    const auto br=s.find('}'),effect=s.find('%');
    if(br==s.npos||effect==s.npos||br>=effect||effect==s.size()-1)return {};
    AuthoredRow row;
    if(!stock_story_zone::parse_flags(s.substr(1,br-1),row.required,false)||
       !std::any_of(row.required.begin(),row.required.end(),[&](const auto& f){return f.required&&f.name==trigger;}))return {};
    const auto dest=s.substr(br+1,effect-(br+1));
    if(dest.size()>128||dest.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_@")!=dest.npos)return {};
    row.destination=std::string(dest);
    const auto effects=authored::effect_list(s.substr(effect),grant_action,8);
    if(!effects)return {};
    row.effects=*effects;std::set<std::string> granted;std::optional<std::size_t> selected;
    for(std::size_t i=0;i<row.effects.size();++i){
        const auto& e=row.effects[i];
        if(e.flag){
            if(std::any_of(row.required.begin(),row.required.end(),[&](const auto& f){return f.name==e.name&&f.required!=e.required;}))
                row.latch=e.name;
        }else if(e.name=="give_task"){
            if(!granted.insert(e.params[0]).second||granted.size()>4)return {};
            if(e.params[0]==task)selected=i;
        }
    }
    if(!selected||(row.latch.empty()&&(dest.empty()||dest=="never"||dest==active)))return {};
    // The genuine guest's precise received flag must still be held at the
    // observed native call, though the original row may remove it later.
    for(std::size_t i=0;i<*selected;++i){const auto& e=row.effects[i];if(e.flag&&!e.required&&e.name==trigger)return {};}
    row.task=std::string(task);row.selected=*selected;
    return row;
}
}
