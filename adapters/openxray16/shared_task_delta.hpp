#pragma once
#include "oxrmp/dialogue.hpp"
#include <map>
#include <optional>
#include <utility>

// Host-only read model. An entry cannot be used to address a task on a client.
namespace oxrmp::shared_tasks {
using Key=std::pair<std::string,std::uint64_t>; // native ID + receive time
struct Entry { TaskChange state{}; std::string title{}; };
using Book=std::map<Key,Entry>;
struct Result { std::uint64_t task{}; TaskCard card{}; };
template<class Hash>
Result delta(const std::optional<Book>& before,const std::optional<Book>& after,Hash hash){
    Result result;
    if(!before||!after)return result;
    for(const auto& [key,v]:*after){
        const auto prev=before->find(key);
        if(v.state==TaskChange::none || (prev==before->end()?v.state!=TaskChange::accepted:
             prev->second.state!=TaskChange::accepted || v.state==TaskChange::accepted))continue;
        if(result.task)return {}; // multiple transitions: journal is canonical, do not misattribute one
        const auto id=hash(key.first);
        if(!id||!valid_dialogue_label(v.title))return {};
        result={id,{v.state,v.title}};
    }
    return result;
}
}
