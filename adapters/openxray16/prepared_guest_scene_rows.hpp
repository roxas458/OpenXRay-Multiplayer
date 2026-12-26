#pragma once
// Local owner inventory only. These pointers never cross network/wire or
// become stock game objects; world validates the actual native spatial tree.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

namespace oxrmp::guest_actor::scene_rows {
constexpr std::size_t max_native_living=64,max_legacy_living=32,max_world_props=12,max_idle_particles=8,max_burst_particles=4;
// 64 living + 16 death clips + 4 corpses + host + 6 other participants +
// 12 native ground rows + 12 native world props + 8 idle and 4 finite actual particle groups.
// Exact spatial proof required.
constexpr std::size_t max_rows=max_native_living+16+4+1+6+12+max_world_props+max_idle_particles+max_burst_particles;
static_assert(max_rows==127,"exact combined scene budget");
// NPC alive/dying/corpse share one host-incarnation domain. Host and private
// companion rendering are separately typed even if numeric IDs happen to match.
enum class Kind{host,living,companion,dying,corpse,ground,prop,particle};
inline bool npc(Kind k)noexcept{return k==Kind::living||k==Kind::dying||k==Kind::corpse;}
template<class Ptr>struct Row{Kind kind;std::uint64_t id,model;Ptr native;};
template<class Ptr>bool normalize(std::vector<Ptr>& rows){
    const std::less<Ptr> less{};std::sort(rows.begin(),rows.end(),less);
    if(std::find(rows.begin(),rows.end(),Ptr{})!=rows.end())return false;
    return std::adjacent_find(rows.begin(),rows.end())==rows.end();
}
// Caller supplies a sorted unique expected set. Read actual tree pointers only
// through see; a missing prior pointer is never dereferenced.
template<class Ptr>class Membership final{
    const std::vector<Ptr>& expected_;std::vector<bool> seen_;std::size_t count_{};bool valid_=true;
public:
    explicit Membership(const std::vector<Ptr>& sorted):expected_(sorted),seen_(sorted.size()){}
    bool see(Ptr pointer)noexcept{
        if(!valid_||!pointer)return valid_=false;
        const auto i=std::lower_bound(expected_.begin(),expected_.end(),pointer,std::less<Ptr>{});
        if(i==expected_.end()||*i!=pointer)return valid_=false;
        const auto index=std::size_t(i-expected_.begin());
        if(seen_[index])return valid_=false;
        seen_[index]=true;++count_;return true;
    }
    bool complete()const noexcept{return valid_&&count_==expected_.size();}
};
template<class Ptr>class Inventory final{
    std::vector<Row<Ptr>> rows_;
public:
    bool add(Row<Ptr> row){
        if(rows_.size()>=max_rows||!row.native||!row.model||
           (row.kind!=Kind::host&&row.kind!=Kind::companion&&row.kind!=Kind::ground&&row.kind!=Kind::prop&&row.kind!=Kind::particle&&!npc(row.kind))||((row.kind==Kind::host)!=(row.id==0)))return false;
        for(const auto& r:rows_)if(r.native==row.native||
            (r.id==row.id&&(r.kind==row.kind||(npc(r.kind)&&npc(row.kind)))))return false;
        rows_.push_back(row);return true;
    }
    const std::vector<Row<Ptr>>& rows()const noexcept{return rows_;}
    std::vector<Ptr> pointers()const{
        std::vector<Ptr> result;result.reserve(rows_.size());for(const auto& r:rows_)result.push_back(r.native);
        std::sort(result.begin(),result.end(),std::less<Ptr>{});return result;
    }
};
}
