#pragma once
#include "stock_task_party_script.hpp"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace oxrmp::stock_dynamic_reward::source {
// A reward lane can preserve the stock team's actual story effects provided
// the only personal payout is a single literal money branch. Unknown calls,
// arbitrary Lua, item rewards, random/compound money or timed tasks remain closed.
struct Effect{std::string name;std::vector<std::string> params;bool flag{};bool required=true,has_params=true;};
struct Recipe{
    std::string done,on_complete,money;
    std::vector<Effect> done_effects,world_effects;
};
inline std::string_view trim(std::string_view s){
    constexpr std::string_view whitespace=" \r\n\t";
    const auto a=s.find_first_not_of(whitespace);if(a==s.npos)return {};return s.substr(a,s.find_last_not_of(whitespace)-a+1);
}
inline std::string compact(std::string_view s){std::string out;for(char c:s)if(c!=' '&&c!='\t'&&c!='\r'&&c!='\n')out.push_back(c);return out;}
inline bool name(std::string_view s){
    if(s.empty()||s.size()>128)return false;
    for(char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return false;
    return true;
}
inline std::optional<unsigned> number(std::string_view s){
    if(s.empty()||s.size()>6)return {};
    unsigned n=0;for(char c:s){if(c<'0'||c>'9')return {};n=n*10u+unsigned(c-'0');}return n;
}
inline bool identifier(std::string_view s){return name(s)&&((s.front()>='a'&&s.front()<='z')||(s.front()>='A'&&s.front()<='Z')||s.front()=='_');}
inline bool shared_call(const Effect& e){
    const auto& p=e.params;
    if(e.name=="inc_faction_goodwill_to_actor"||e.name=="dec_faction_goodwill_to_actor")return p.size()==2&&identifier(p[0])&&number(p[1])&&*number(p[1])>0&&*number(p[1])<=1000;
    if(e.name=="inc_counter")return p.size()==1&&identifier(p[0]);
    if(e.name=="give_treasure")return !p.empty()&&p.size()<=3&&std::all_of(p.begin(),p.end(),identifier);
    if(e.name=="set_active_task")return e.has_params&&p.size()==1&&identifier(p[0]);
    if(e.name=="jup_b32_pda_check")return !e.has_params&&p.empty();
    if(e.name=="set_squad_goodwill")return p.size()==2&&identifier(p[0])&&p[1]=="friend";
    return false;
}
template<class Accept>
std::optional<std::vector<Effect>> effect_list(std::string_view s,Accept&& accept,unsigned limit){
    std::vector<Effect> result;if(s.empty())return result;
    if(s.size()>2048||s.front()!='%'||s.back()!='%')return {};s.remove_prefix(1);s.remove_suffix(1);
    while(!s.empty()){
        if(result.size()>=limit)return {};Effect effect;
        if(s.front()=='+'||s.front()=='-'){
            effect.required=s.front()=='+';s.remove_prefix(1);const auto n=s.find_first_of("+-=");const auto flag=s.substr(0,n);
            if(!identifier(flag))return {};effect.name=std::string(flag);effect.flag=true;s.remove_prefix(flag.size());
        }else if(s.front()=='='){
            s.remove_prefix(1);const auto stop=s.find_first_of("(+-=");
            const auto identifier_text=s.substr(0,stop);if(!identifier(identifier_text))return {};
            effect.name=std::string(identifier_text);s.remove_prefix(identifier_text.size());
            if(!s.empty()&&s.front()=='('){
                const auto close=s.find(')');if(close==s.npos||close<=1)return {};
                auto params=s.substr(1,close-1);
                while(!params.empty()){
                    const auto sep=params.find(':');const auto arg=params.substr(0,sep);if(!name(arg)||effect.params.size()>=4)return {};
                    effect.params.emplace_back(arg);if(sep==params.npos)break;params.remove_prefix(sep+1);if(params.empty())return {};
                }
                s.remove_prefix(close+1);
            }else effect.has_params=false;
            if(!accept(effect))return {};
        }else return {};
        result.push_back(std::move(effect));
    }
    return result;
}
inline std::optional<std::vector<Effect>> effects(std::string_view s){return effect_list(s,shared_call,4);}
inline std::optional<Recipe> recipe(std::string_view file,const stock_task_party::RewardRule& rule){
    // Use literal authored section, no includes/inheritance/multiple keys,
    // and independently verify the live merged ini at the native call site.
    std::map<std::string,std::string> rows;bool active=false,seen=false;
    const auto wanted="["+std::string(rule.task)+"]";
    while(!file.empty()){
        auto end=file.find('\n');if(end==file.npos)end=file.size();auto line=trim(file.substr(0,end));
        file.remove_prefix(std::min(file.size(),end+1));line=trim(line.substr(0,line.find(';')));
        if(line.empty())continue;
        if(line.front()=='['){
            active=line==wanted;if(active){if(seen)return {};seen=true;}
            continue;
        }
        if(!active)continue;
        const auto eq=line.find('=');if(eq==line.npos)return {};
        const auto key=trim(line.substr(0,eq));if(!name(key)||!rows.emplace(std::string(key),compact(line.substr(eq+1))).second)return {};
    }
    if(!seen||rows.count("reward_item")||rows.count("time")||rows.count("wait_time")||rows["storyline"]!="false"||
       rows["reward_money"]!=rule.money_text||number(rows["reward_money"])!=rule.money||!rule.money||rule.money>20000)return {};
    const auto condition=rows.find("condlist_"+std::to_string(rule.completion_list));
    const auto prefix="{+"+std::string(rule.flag)+"}complete";
    if(condition==rows.end()||condition->second.substr(0,prefix.size())!=prefix)return {};
    const auto done=effects(std::string_view(condition->second).substr(prefix.size()));const auto world=effects(rows["on_complete"]);
    if(!done||!world)return {};
    // This lane never evaluates alternate completion conditions or dispatches
    // callbacks; the actual stock manager selects those. Exclude another
    // complete-producing list because it could earn the same root for someone else.
    for(const auto& row:rows)if(row.first.substr(0,9)=="condlist_"&&row.first!=condition->first&&row.second.find("}complete")!=std::string::npos)return {};
    return Recipe{condition->second,rows["on_complete"],rows["reward_money"],*done,*world};
}
}
