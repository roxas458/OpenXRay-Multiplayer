#pragma once
#include "oxrmp/actor_bounds.hpp"
#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <vector>
#include <utility>
namespace oxrmp {
using ContactPair=std::pair<std::uint64_t,std::uint64_t>;
struct ContactEvent { ContactPair pair; bool entered; };
class Contacts {
    std::set<ContactPair> active_;
public:
    std::vector<ContactEvent> update(const std::map<std::uint64_t,ActorBounds>& bounds) {
        std::set<ContactPair> next;
        for(auto a=bounds.begin();a!=bounds.end();++a) {
            auto b=a; ++b;
            for(;b!=bounds.end();++b)
                if(a->second.overlaps(b->second)) next.emplace(a->first,b->first);
        }
        std::vector<ContactEvent> result;
        for(const auto& pair:active_) if(!next.count(pair)) result.push_back({pair,false});
        for(const auto& pair:next) if(!active_.count(pair)) result.push_back({pair,true});
        active_.swap(next); return result;
    }
    void clear() { active_.clear(); }
};
}
