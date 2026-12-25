#pragma once
#include "oxrmp/equipment.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <utility>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <set>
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
template<class Map,class Keys> void prune(Map& entries,const Keys& desired) {
    for(auto it=entries.begin();it!=entries.end();) {
        if(!desired.count(it->first)) it=entries.erase(it); else ++it;
    }
}
}
