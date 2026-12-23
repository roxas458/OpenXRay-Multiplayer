#pragma once
#include "oxrmp/handoff.hpp"
#include "oxrmp/journal.hpp"
#include <algorithm>
#include <array>
#include <optional>
#include <string_view>
#include <vector>

namespace oxrmp::reserve {
// These are annotations on verified host backpack objects. No ownership, money,
// quest, spawn or inventory operation is represented in the ledger or on wire.
inline constexpr std::size_t capacity=32;
struct Item { std::uint16_t local; handoff::Section type; std::uint32_t condition; std::uint8_t remaining,maximum; };
inline bool valid(const Item& a) {
    return a.local!=UINT16_MAX && a.type>=handoff::Section::bandage && a.type<=handoff::Section::antirad &&
        a.condition<=0x3f800000u && a.remaining && a.remaining<=a.maximum;
}
inline bool operator==(const Item& a,const Item& b){
    return a.local==b.local && a.type==b.type && a.condition==b.condition &&
        a.remaining==b.remaining && a.maximum==b.maximum;
}
struct Counts { std::array<std::uint8_t,3> general{},task{}; };
inline bool operator==(const Counts& a,const Counts& b){return a.general==b.general && a.task==b.task;}
inline bool valid(const Counts& c){unsigned n=0;for(auto v:c.general)n+=v;for(auto v:c.task)n+=v;return n<=capacity;}
struct Row {Item item;JournalKey task;};
class Ledger {
    std::vector<Row> rows_;
public:
    bool marked(std::uint16_t local)const {
        return std::any_of(rows_.begin(),rows_.end(),[&](const Row& x){return x.item.local==local;});
    }
    bool mark(Item item,JournalKey task){
        if(!valid(item)||(!task.task&&(task.received||task.occurrence))||size()>=capacity||marked(item.local))return false;
        rows_.push_back({item,task});return true;
    }
    bool erase(std::uint16_t local){
        auto it=std::find_if(rows_.begin(),rows_.end(),[&](const Row& x){return x.item.local==local;});
        if(it==rows_.end())return false;
        rows_.erase(it);return true;
    }
    template<class Read> void reconcile(Read read){
        rows_.erase(std::remove_if(rows_.begin(),rows_.end(),[&](const Row& r){
            auto live=read(r.item.local);return !live || !(*live==r.item);
        }),rows_.end());
    }
    Counts counts()const {
        Counts result;for(const auto& r:rows_)++(r.task.task?result.task:result.general)[static_cast<unsigned>(r.item.type)-1];
        return result;
    }
    const std::vector<Row>& rows()const{return rows_;}
    std::size_t size()const{return rows_.size();}
};
inline constexpr std::uint32_t chunk_tag=0x56525350u; // "PSRV" LE, optional ALife root chunk
inline constexpr std::size_t header=8,row_bytes=27,max_payload=header+128+capacity*row_bytes;
inline std::vector<std::uint8_t> encode(const Ledger& bag,std::string_view world){
    if(!bag.size()||world.empty()||world.size()>128)return {};
    std::vector<std::uint8_t> b{'P','R','S','V',1,static_cast<std::uint8_t>(world.size()),static_cast<std::uint8_t>(bag.size()),0};
    b.insert(b.end(),world.begin(),world.end());
    auto put=[&](std::uint64_t x,unsigned n){while(n--){b.push_back(static_cast<std::uint8_t>(x));x>>=8;}};
    for(const auto& r:bag.rows()){
        put(r.item.local,2);put(static_cast<unsigned>(r.item.type),1);put(r.item.condition,4);
        put(r.item.remaining,1);put(r.item.maximum,1);put(r.task.task,8);put(r.task.received,8);put(r.task.occurrence,2);
    }
    return b;
}
inline std::optional<Ledger> decode(const std::uint8_t* d,std::size_t n,std::string_view world){
    if(!d||n<header||n>max_payload||d[0]!='P'||d[1]!='R'||d[2]!='S'||d[3]!='V'||d[4]!=1||d[7]||
       !d[5]||d[5]>128||!d[6]||d[6]>capacity||n!=header+d[5]+d[6]*row_bytes||
       std::string_view(reinterpret_cast<const char*>(d+header),d[5])!=world)return {};
    std::size_t pos=header+d[5];auto get=[&](unsigned width){std::uint64_t x=0;
        for(unsigned j=0;j<width;++j)x|=std::uint64_t(d[pos++])<<(8*j);
        return x;};
    Ledger bag;while(pos<n){
        Item item{static_cast<std::uint16_t>(get(2)),static_cast<handoff::Section>(get(1)),static_cast<std::uint32_t>(get(4)),
            static_cast<std::uint8_t>(get(1)),static_cast<std::uint8_t>(get(1))};
        JournalKey task{get(8),get(8),static_cast<std::uint16_t>(get(2))};
        if(!bag.mark(item,task))return {};
    }
    return bag;
}
// Parse only top-level, uncompressed TLVs without advancing the engine cursor.
inline std::vector<std::uint8_t> load_chunk(const std::uint8_t* d,std::size_t n){
    std::vector<std::uint8_t> found;
    if(!d)return found;
    auto u32at=[&](std::size_t k){return std::uint32_t(d[k])|(std::uint32_t(d[k+1])<<8)|
        (std::uint32_t(d[k+2])<<16)|(std::uint32_t(d[k+3])<<24);};
    for(std::size_t pos=0;pos<n;){
        if(n-pos<8)return {};
        auto tag=u32at(pos),len=u32at(pos+4);pos+=8;if(len>n-pos)return {};
        if((tag&0x7fffffffu)==chunk_tag){
            if(tag!=chunk_tag||!found.empty()||len<header||len>max_payload)return {};
            found.assign(d+pos,d+pos+len);
        }
        pos+=len;
    }
    return found;
}
}
