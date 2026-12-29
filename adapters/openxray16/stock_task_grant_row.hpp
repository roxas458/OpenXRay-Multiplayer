#pragma once
#include "stock_story_zone_script.hpp"
#include <algorithm>
#include <optional>
namespace oxrmp::stock_task_grant {
struct AuthoredRow {
    stock_story_zone::Flags required;
    std::string destination, task, latch;
};
// Interpret the active owner's mounted CInifile value; the name index is
// never treated as authority to grant an effect or mint a task.
inline std::optional<AuthoredRow> authored_row(std::string_view value,std::string_view trigger,std::string_view task,std::string_view active){
    if(value.empty()||value.size()>2048)return {};
    std::string compact;for(char c:value)if(c!=' '&&c!='\t'&&c!='\r'&&c!='\n')compact.push_back(c);
    std::string_view s(compact);if(s.empty()||s.front()!='{'||s.back()!='%')return {};
    const auto br=s.find('}'),effect=s.find('%');
    if(br==s.npos||effect==s.npos||br>=effect||effect==s.size()-1)return {};
    AuthoredRow row;
    if(!stock_story_zone::parse_flags(s.substr(1,br-1),row.required,false))return {};
    unsigned positives=0;for(const auto& f:row.required)if(f.required){if(f.name!=trigger)return {};++positives;}
    if(positives!=1)return {};
    const auto dest=s.substr(br+1,effect-(br+1));
    if(dest.size()>128||dest.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_@")!=dest.npos)return {};
    row.destination=std::string(dest);
    s=s.substr(effect+1,s.size()-effect-2);
    constexpr std::string_view call="=give_task(";
    if(s.substr(0,call.size())!=call)return {};s.remove_prefix(call.size());
    const auto close=s.find(')');
    if(close==s.npos||!close||close>128||s.substr(0,close)!=task)return {};
    for(char c:task)if(!stock_story_zone::info_name(c))return {};
    row.task=std::string(task);s.remove_prefix(close+1);
    if(!s.empty()){
        if(s.front()!='+')return {};s.remove_prefix(1);
        if(!std::any_of(row.required.begin(),row.required.end(),[&](const auto& f){return !f.required&&f.name==s;}))return {};
        row.latch=std::string(s);
    }else if(dest.empty()||dest=="never"||dest==active)return {};
    return row;
}
}
