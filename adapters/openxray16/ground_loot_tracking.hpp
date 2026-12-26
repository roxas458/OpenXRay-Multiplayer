#pragma once
#include "oxrmp/equipment.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <utility>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <set>
#include <map>
#include <vector>

namespace oxrmp::ground_tracking {
// The origin is a successful local CActor ownership-reject event, not a scan of all
// objects in an independent save. The native object is revalidated on every sample.
struct Context {
    std::uint64_t epoch{}, level{};
    std::uint32_t generation{};
};
inline bool same(Context a,Context b) noexcept {
    return a.epoch==b.epoch && a.level==b.level && a.generation==b.generation;
}
struct Facts {
    bool generated{},takeable{},live{},eatable{},quest{},story{},script{},special{};
};
inline bool ordinary(Facts f) noexcept {
    return f.generated && f.takeable && f.live && f.eatable &&
        !f.quest && !f.story && !f.script && !f.special;
}
inline bool foreign(std::uint64_t owner,std::uint64_t local,std::uint32_t token) noexcept {
    return owner && local && owner!=local && token;
}
struct Binding {
    std::uint16_t local=UINT16_MAX;
    std::uint32_t token{};
    std::uint64_t section{};
};
// Private non-owning birth and both ordinary registry addresses. The host
// resolves the registries afresh before reading either object. These marks
// are never serialized and cannot turn an observation into a pickup.
struct WorldItem {
    std::uint16_t local=UINT16_MAX;const void* object=nullptr;const void* server=nullptr;lifetime::Mark birth{};
    bool matches(const void* live,const void* current)const noexcept{return birth.alive()&&live&&current&&object==live&&server==current;}
};
template<std::size_t Capacity> class ManagedWorld {
    std::array<WorldItem,Capacity> entries_{};
public:
    const WorldItem* get(std::uint16_t local)const noexcept{
        if(local!=UINT16_MAX)for(const auto& row:entries_)if(row.local==local)return &row;
        return nullptr;
    }
    void gone(std::uint16_t local) noexcept{for(auto& row:entries_)if(row.local==local)row={};}
    bool keep(std::uint16_t local,const void* object,const void* server,lifetime::Mark birth) noexcept{
        if(local==UINT16_MAX||!object||!server||!birth.alive())return false;
        if(const auto* old=get(local))return old->matches(object,server)&&old->birth.same(birth);
        for(auto& row:entries_)if(row.local==UINT16_MAX){row={local,object,server,std::move(birth)};return true;}
        return false;
    }
};
template<std::size_t Capacity> class Tracker {
    std::array<Binding,Capacity> slots_{};
    std::uint32_t next_{};
    Context scope_{};
public:
    bool enter(Context c) noexcept {
        if(same(c,scope_)) return false;
        scope_=c; slots_={};
        // Keep the high-water mark across rebind; a late local callback cannot
        // accidentally pair a new incarnation with a recently retired token.
        return true;
    }
    void gone(std::uint16_t local) noexcept {
        for(auto& row:slots_) if(row.local==local) row={};
    }
    std::size_t size()const noexcept{
        std::size_t n=0;for(const auto& row:slots_)if(row.token)++n;return n;
    }
    const Binding* binding(std::uint16_t local)const noexcept{
        for(const auto& b:slots_)if(b.token&&b.local==local)return &b;
        return nullptr;
    }
    const Binding* by_token(std::uint32_t token)const noexcept{
        if(token)for(const auto& b:slots_)if(b.token==token)return &b;
        return nullptr;
    }
    bool note(std::uint16_t local,std::uint64_t section) noexcept {
        if(!scope_.epoch || !scope_.level || !scope_.generation || !section || local==UINT16_MAX) return false;
        for(auto& row:slots_) if(row.local==local) {
            if(row.section==section) return true;
            row={}; break;
        }
        if(next_==UINT32_MAX) return false;
        // Preserve token order at creation time (tombstones can leave holes).
        // Even a full snapshot needs no sort or scratch allocation at sample time.
        std::size_t n=0;
        for(std::size_t i=0;i<Capacity;++i) if(slots_[i].token) {
            if(n!=i)slots_[n]=slots_[i];
            ++n;
        }
        if(n==Capacity)return false;
        slots_[n++]={local,++next_,section};
        while(n<Capacity) slots_[n++]={};
        return true;
    }
    template<class Alive> std::vector<Binding> collect(Alive alive) {
        std::vector<Binding> rows;
        for(auto& row:slots_) if(row.token) {
            if(alive(row)) rows.push_back(row);
            else row={};
        }
        return rows;
    }
};
// A stock H_SetParent event is an ownership transition, NOT an inventory
// commit. Keep a pending edge until the engine-owner thread proves its actual
// CSE parent and child lists agree with the resulting game object and bag.
struct PlacementEdge {std::uint16_t local=UINT16_MAX,parent=UINT16_MAX;const void* object=nullptr;bool destroyed=false;};
template<std::size_t Capacity> class StockEdges {
    std::map<std::uint16_t,PlacementEdge> edges_;
    bool overflow_=false;
    bool put(PlacementEdge edge)noexcept{
        if(edge.local==UINT16_MAX||!edge.object||overflow_)return false;
        auto it=edges_.find(edge.local);
        if(it!=edges_.end()){
            auto& e=it->second;if(e.object!=edge.object&&!e.destroyed){overflow_=true;return false;}e=edge;return true;
        }
        if(edges_.size()>=Capacity){overflow_=true;return false;}
        try{return edges_.emplace(edge.local,edge).second;}catch(...){overflow_=true;return false;}
    }
public:
    bool note(std::uint16_t id,std::uint16_t parent,const void* object)noexcept{return put({id,parent,object,false});}
    bool retire(std::uint16_t id,const void* object)noexcept{return put({id,UINT16_MAX,object,true});}
    void reset()noexcept{edges_.clear();overflow_=false;}
    void invalidate()noexcept{overflow_=true;}
    bool pending(std::uint16_t local)const noexcept{return overflow_||edges_.count(local)!=0;}
    bool clear()const noexcept{return !overflow_&&edges_.empty();}
    template<class Verify> bool reconcile(Verify actual){
        if(overflow_)return false;
        for(auto it=edges_.begin();it!=edges_.end();)if(actual(it->second))it=edges_.erase(it);else ++it;
        return clear();
    }
};
struct NearCandidate {std::uint16_t local;std::array<std::int32_t,3> cm;};
inline std::vector<std::uint16_t> nearest(const std::vector<NearCandidate>& candidates,
    const std::vector<std::array<std::int32_t,3>>& centers,std::size_t limit,std::uint32_t radius){
    std::vector<std::pair<double,std::uint16_t>> ranked;
    for(const auto& item:candidates){
        if(item.local==UINT16_MAX)continue;
        double best=double(radius)*radius+1;
        for(const auto& at:centers){double d=0;for(unsigned i=0;i<3;++i){const double dx=double(item.cm[i])-at[i];d+=dx*dx;}best=(std::min)(best,d);}
        if(best<=double(radius)*radius)ranked.emplace_back(best,item.local);
    }
    std::sort(ranked.begin(),ranked.end());std::vector<std::uint16_t> rows;
    for(const auto& item:ranked){if(rows.size()==limit)break;if(std::find(rows.begin(),rows.end(),item.second)==rows.end())rows.push_back(item.second);}
    return rows;
}
// A single union snapshot is shared by all peers. Give each genuine
// interest center its nearest still-unselected item in turn, then continue
// filling remaining slots. A dense cluster around actor0 cannot exhaust
// everyone else's relevance allowance. Identical centers are one interest.
inline std::vector<std::uint16_t> nearest_fair(const std::vector<NearCandidate>& candidates,
    std::vector<std::array<std::int32_t,3>> centers,std::size_t limit,std::uint32_t radius,
    const std::vector<std::uint16_t>& excluded={}){
    if(!limit)return {};
    std::sort(centers.begin(),centers.end());centers.erase(std::unique(centers.begin(),centers.end()),centers.end());
    std::vector<std::vector<std::pair<double,std::uint16_t>>> ranked(centers.size());
    const double bound=double(radius)*radius;
    for(std::size_t n=0;n<centers.size();++n){
        for(const auto& item:candidates){
            if(item.local==UINT16_MAX||std::find(excluded.begin(),excluded.end(),item.local)!=excluded.end())continue;
            double distance=0;for(unsigned i=0;i<3;++i){const double dx=double(item.cm[i])-centers[n][i];distance+=dx*dx;}
            if(distance>bound)continue;
            // Keep at most the small output budget per center. At most
            // limit-1 unique rows can have been selected elsewhere, so the
            // top limit unique candidates suffice without sorting the whole
            // (potentially thousands of items) native level census.
            auto& queue=ranked[n];const auto key=std::make_pair(distance,item.local);
            const auto prior=std::find_if(queue.begin(),queue.end(),[&](const auto& row){return row.second==item.local;});
            if(prior!=queue.end()){if(*prior<=key)continue;queue.erase(prior);}
            const auto pos=std::lower_bound(queue.begin(),queue.end(),key);
            if(queue.size()==limit&&pos==queue.end())continue;
            queue.insert(pos,key);if(queue.size()>limit)queue.pop_back();
        }
    }
    std::vector<std::size_t> at(centers.size());std::vector<std::uint16_t> rows;
    while(rows.size()<limit){
        bool progress=false;
        for(std::size_t n=0;n<ranked.size()&&rows.size()<limit;++n){
            auto& i=at[n];const auto& queue=ranked[n];
            while(i<queue.size()&&std::find(rows.begin(),rows.end(),queue[i].second)!=rows.end())++i;
            if(i<queue.size()){rows.push_back(queue[i++].second);progress=true;}
        }
        if(!progress)break;
    }
    return rows;
}
template<class Map,class Keys> void prune(Map& entries,const Keys& desired) {
    for(auto it=entries.begin();it!=entries.end();) {
        if(!desired.count(it->first)) it=entries.erase(it); else ++it;
    }
}
}
