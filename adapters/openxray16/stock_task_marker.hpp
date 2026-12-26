#pragma once
#include "typed_stock_quest.hpp"

// A frozen local owner-frame census of the actual stock MapManager vector.
// This helper cannot add/remove a map location; only stock SetTaskState may
// do that. Address cookies are compared, never serialized or dereferenced.
namespace oxrmp::typed_stock_quest::marker {
struct Row{
    const void* marker{};std::uint16_t object{};std::string type,owner;
    bool actual{},serializable{},user_defined{};
    bool operator==(const Row& b)const{return std::tie(marker,object,type,owner,actual,serializable,user_defined)==std::tie(b.marker,b.object,b.type,b.owner,b.actual,b.serializable,b.user_defined);}
};
struct Roster{
    const void* manager{};const void* registry{};
    std::vector<Row> rows;std::vector<const void*> deferred;
    bool operator==(const Roster& b)const{return manager==b.manager&&registry==b.registry&&rows==b.rows&&deferred==b.deferred;}
};
inline bool valid(const Roster& r){
    if(!r.manager||!r.registry||r.rows.size()>8192||r.deferred.size()>8192)return false;
    std::set<const void*> identities;
    for(const auto& row:r.rows)if(!row.marker||row.type.empty()||row.type.size()>128||row.owner.size()>128||!identities.insert(row.marker).second)return false;
    for(const auto* ptr:r.deferred)if(!ptr||!identities.insert(ptr).second)return false;
    return true;
}
inline bool selected_marker(const TaskMap& map,std::string_view task,const Roster& r){
    if(!id(task)||!typed_stock_quest::valid(map)||!valid(r)||map.manager!=r.manager||map.rows!=r.registry)return false;
    unsigned selected=0;
    for(const auto& row:r.rows)if(std::string_view(row.owner)==task||row.marker==map.marker){
        if(std::string_view(row.owner)!=task||row.marker!=map.marker||row.object!=map.object||row.type!=map.source.type||!row.actual||!row.serializable||row.user_defined)return false;
        ++selected;
    }
    return selected==1;
}
inline bool grant_factory(const TaskMapGrant& grant,std::string_view task,const Roster& r){
    if(!id(task)||!typed_stock_quest::valid(grant)||!valid(r)||grant.manager!=r.manager||grant.rows!=r.registry)return false;
    unsigned found=0;
    for(const auto& row:r.rows){
        if(std::string_view(row.owner)==task)return false; // no existing marker of the new task
        if(row.marker==grant.factory){
            if(row.type!=grant.factory_type||row.object!=grant.factory_object||!row.actual||!row.serializable||row.user_defined)return false;
            ++found;
        }
    }
    return found==1;
}
inline bool exact_marker_added(const TaskMapGrant& grant,const TaskMap& actual,std::string_view task,const Roster& before,const Roster& after){
    if(!grant_factory(grant,task,before)||!selected_marker(actual,task,after)||!(actual.source==grant.source)||actual.story!=grant.story||actual.object!=grant.object||
       actual.entity!=grant.entity||actual.manager!=grant.manager||actual.rows!=grant.rows)return false;
    if(std::any_of(before.rows.begin(),before.rows.end(),[&](const Row& row){return row.marker==actual.marker;})||
       std::find(before.deferred.begin(),before.deferred.end(),actual.marker)!=before.deferred.end())return false;
    auto expected=before;
    expected.rows.push_back({actual.marker,actual.object,actual.source.type,std::string(task),true,true,false});
    return expected==after;
}
inline bool exact_marker_removed(const TaskMap& map,std::string_view task,const Roster& before,const Roster& after){
    if(!selected_marker(map,task,before)||!valid(after))return false;
    auto expected=before;
    const auto found=std::find_if(expected.rows.begin(),expected.rows.end(),[&](const Row& row){return row.marker==map.marker;});
    if(found==expected.rows.end())return false;
    expected.rows.erase(found);
    expected.deferred.push_back(map.marker);
    return expected==after;
}
}
