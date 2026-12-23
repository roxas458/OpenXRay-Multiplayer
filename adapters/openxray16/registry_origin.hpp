#pragma once
#include "oxrmp/dropin_bootstrap.hpp"
#include <bitset>
#include <map>
#include <optional>
#include <string>
#include <tuple>

namespace oxrmp::registry_origin {
// Identity is meaningful ONLY with a verified image; never on an arbitrary
// independently started SP world. No engine pointers or mutation API here.
struct Scope {
    party_profile::World world{};
    party_profile::Guid campaign{};
    bootstrap::BaselineId base{};
    bool valid()const noexcept{return world.valid()&&campaign!=party_profile::Guid{}&&base.epoch&&base.generation&&base.level&&base.receipt&&
        checkpoint_size::valid_image(base.byte_count);}
};
inline bool operator==(const Scope& a,const Scope& b)noexcept{return a.world==b.world&&a.campaign==b.campaign&&a.base==b.base;}
struct Row {
    std::uint32_t ordinal{}; // actual 1-based position in recursive stock object save/load order
    std::uint16_t server=UINT16_MAX,spawn=UINT16_MAX;
    AgentKind kind{};
    std::uint64_t class_id{};
    std::string section;
};
inline bool valid_section(const std::string& s){
    if(s.empty()||s.size()>127)return false;
    for(const char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return false;
    return true;
}
inline bool valid(const Row& r){return r.ordinal&&r.ordinal<=UINT16_MAX&&r.server!=UINT16_MAX&&r.class_id&&
    (r.kind==AgentKind::stalker||r.kind==AgentKind::mutant)&&valid_section(r.section);}
inline bool descriptor(const Row& a,const Row& b){return std::tie(a.server,a.spawn,a.kind,a.class_id,a.section)==
    std::tie(b.server,b.spawn,b.kind,b.class_id,b.section);}
struct Bound { Scope scope;Row origin; };
inline bool same_origin(const Bound& a,const Bound& b){
    return a.scope.valid()&&a.scope==b.scope&&valid(a.origin)&&valid(b.origin)&&a.origin.ordinal==b.origin.ordinal&&descriptor(a.origin,b.origin);
}
// Rows from every stock object (including actor/inventory) count toward
// complete traversal & ID uniqueness. Store descriptors only for non-story
// stalkers and supported mutant classes; too many candidates => unavailable.
class Trace {
public:
    static constexpr unsigned max_candidates=4096;
    using Rows=std::map<std::uint16_t,Row>;
    void begin(){reset();open_=true;}
    void reset(){open_=sealed_=false;count_=0;seen_.reset();rows_.clear();}
    bool row(std::uint32_t i,std::uint16_t id,std::optional<Row> r){
        if(!open_)return false;
        if(!i||i!=count_+1||i>UINT16_MAX||id==UINT16_MAX||seen_[id]||
           (r&&(r->server!=id||r->ordinal!=i||!valid(*r)||rows_.size()>=max_candidates))){
            reset();return false;
        }
        seen_.set(id);++count_;if(r)rows_.emplace(id,std::move(*r));return true;
    }
    bool seal(unsigned expected){
        if(!open_||!expected||count_!=expected){reset();return false;}
        open_=false;sealed_=true;return true;
    }
    void remove(std::uint16_t id){rows_.erase(id);}
    bool sealed()const{return sealed_;}
    const Rows& rows()const{return rows_;}
    std::uint32_t count()const{return count_;}
private:
    bool open_=false,sealed_=false;std::uint32_t count_=0;
    std::bitset<65536> seen_{};Rows rows_{};
};
class Lease {
    Scope scope_{};Trace::Rows rows_{};
public:
    void clear(){scope_={};rows_.clear();}
    void remove(std::uint16_t id){rows_.erase(id);}
    bool install(const Scope& s,const Trace& t){
        clear();if(!s.valid()||!t.sealed())return false;
        rows_=t.rows();scope_=s;return true;
    }
    std::optional<Bound> scene(const Scope& s,std::uint16_t id,AgentKind kind,std::uint64_t class_id,
                               const char* section)const{
        if(!section||!s.valid()||!(s==scope_))return {};
        const auto i=rows_.find(id);if(i==rows_.end()||i->second.kind!=kind||i->second.class_id!=class_id||
                                       i->second.section!=section)return {};
        return Bound{s,i->second};
    }
    std::optional<Bound> lookup(const Scope& s,std::uint16_t id,const Row& live)const{
        if(!s.valid()||!(s==scope_)||live.server!=id)return {};
        const auto i=rows_.find(id);if(i==rows_.end()||!descriptor(i->second,live))return {};
        return Bound{s,i->second};
    }
};
}
