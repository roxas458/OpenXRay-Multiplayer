#pragma once
#include "oxrmp/handoff_wire.hpp"
#include <algorithm>
#include <mutex>
#include <vector>
namespace oxrmp::handoff_receipts {
// A receipt witnesses consent at one endpoint, NOT physical inventory state.
namespace w=handoff_wire;
struct Receipt { w::Packet p{};std::uint64_t local{}; };
enum class Restored { none, valid, stale, invalid };
struct Batch {std::array<Receipt,16> rows{};std::size_t count{};};
inline bool add(Batch& b,Receipt r){
 if(r.p.stage!=w::Stage::consented||!w::valid(true,r.local,r.p))return false;
 for(std::size_t i=0;i<b.count;++i)if(b.rows[i].p.tx==r.p.tx)return false;
 if(b.count==b.rows.size()){std::move(b.rows.begin()+1,b.rows.end(),b.rows.begin());--b.count;}
 b.rows[b.count++]=r;return true;
}
inline constexpr unsigned version=1,record_size=8+w::size,limit=8+16*record_size;
inline std::vector<std::uint8_t> encode(const Batch& b){
 if(!b.count||b.count>b.rows.size())return {};
 std::vector<std::uint8_t> v{'H','O','F','R',version,static_cast<std::uint8_t>(b.count),0,0};
 auto put=[&](std::uint64_t x,unsigned k){while(k--){v.push_back(static_cast<std::uint8_t>(x));x>>=8;}};
 Batch unique;for(std::size_t i=0;i<b.count;++i){const auto& r=b.rows[i];if(!add(unique,r))return {};put(r.local,8);w::write(r.p,put);}return v;
}
inline std::optional<Batch> decode(const std::uint8_t* v,std::size_t n){
 if(!v||n<8||n>limit||v[0]!='H'||v[1]!='O'||v[2]!='F'||v[3]!='R'||v[4]!=version||!v[5]||v[5]>16||
    v[6]||v[7]||n!=8u+v[5]*record_size)return {};
 std::size_t i=8;auto get=[&](unsigned k){std::uint64_t x=0;for(unsigned j=0;j<k;++j)x|=std::uint64_t(v[i++])<<(8*j);return x;};
 Batch b;while(i<n){auto who=get(8);auto p=w::read(get);if(!add(b,{p,who}))return {};}return b;
}
struct Storage {std::mutex lock;Batch data{};Restored status{};std::uint64_t content{},last_content{},generation{};};
inline Storage& state(){static Storage s;return s;}
inline void remember(const w::Packet& p,std::uint64_t local){auto& s=state();std::lock_guard<std::mutex> l(s.lock);add(s.data,{p,local});}
inline Batch snapshot(){auto& s=state();std::lock_guard<std::mutex> l(s.lock);return s.data;}
inline Restored restored_state(){auto& s=state();std::lock_guard<std::mutex> l(s.lock);return s.status;}
inline std::uint64_t generation(){auto& s=state();std::lock_guard<std::mutex> l(s.lock);return s.generation;}
inline void replace(std::optional<Batch> b,bool present){
 auto& s=state();std::lock_guard<std::mutex> l(s.lock);
 // Every load invalidates in-flight offers. A previous save, a mod's unknown
 // chunk, and partial/corrupt data never authorize replay or native mutations.
 s.data=b.value_or(Batch{});s.status=!present?Restored::none:b?Restored::valid:Restored::invalid;
 s.content=0;++s.generation;
}
inline void loaded_content(std::uint64_t id){
 auto& s=state();std::lock_guard<std::mutex> l(s.lock);s.content=id;
 if(s.status==Restored::valid&&(!id||(s.last_content&&s.last_content!=id)))s.status=Restored::stale;
}
inline void saved_content(std::uint64_t id){auto& s=state();std::lock_guard<std::mutex> l(s.lock);s.last_content=id;}
}
