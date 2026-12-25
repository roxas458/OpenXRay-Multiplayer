#pragma once
#include "oxrmp/native_npc_identity.hpp"
#include <chrono>
namespace oxrmp::native_npc_perception {
// OV10: observed selected target and actual native visual memory only. Never
// a command to force an enemy, rerun AI, damage, or admit a player. A missing
// row is unknown (not proof that an NPC is idle or unable to see anyone).
using Scope=native_npc_identity::Scope;
using native_npc_identity::same_owner;
using Clock=std::chrono::steady_clock;
using native_guest_actor::GameIdentity;
constexpr std::size_t max_rows=32;
constexpr std::uint64_t ttl_ms=1000;
enum class Target:std::uint8_t {none,story,other,managed};
enum class Engagement:std::uint8_t {none,story,other,self};
// Host-only identity; never serialize a selected managed target's raw IDs.
struct HostRow{std::uint64_t id{},model{};Target target{};bool visible{};std::optional<GameIdentity> managed;};
inline bool valid(const HostRow& r){return r.id&&r.model&&r.target<=Target::managed&&(r.target==Target::managed?(r.managed&&native_guest_actor::valid(*r.managed)):!r.managed)&&(r.target!=Target::none||!r.visible);}
// The stock manager may retain a selected pointer. Resolve it only against
// the current exact live source set before invoking native visual memory.
// A stale, self or unknown selection is unknown, never an idle row.
template<class Object,class Known,class Visible>
std::optional<HostRow> observe_target(std::uint64_t id,std::uint64_t model,const Object* self,const Object* selected,const Known& known,Visible visible){
    HostRow row{id,model,Target::none,false,{}};
    if(selected){
        if(selected==self)return {};
        const auto found=known.find(selected);if(found==known.end())return {};
        row.target=found->second.target;row.managed=found->second.managed;
        if(row.target==Target::none||!valid(row))return {};
        row.visible=visible(selected);
    }
    return valid(row)?std::optional<HostRow>(row):std::nullopt;
}
using HostRows=std::vector<HostRow>;
struct Row{std::uint64_t id{},model{};Engagement engagement{};bool visible{};
    bool operator==(const Row& b)const{return std::tie(id,model,engagement,visible)==std::tie(b.id,b.model,b.engagement,b.visible);}};
inline bool valid(const Row& r){return r.id&&r.model&&r.engagement<=Engagement::self&&(r.engagement!=Engagement::none||!r.visible);}
inline Row for_recipient(const HostRow& source,const GameIdentity& own){
    const auto target=source.target==Target::managed?(source.managed&&*source.managed==own?Engagement::self:Engagement::other):Engagement(source.target);
    return {source.id,source.model,target,source.visible};
}
using Rows=std::vector<Row>;
enum class Op:std::uint8_t{subscribe=1,snapshot=2};
struct Frame {Op op;Scope scope;std::uint32_t sequence{};std::uint16_t source_age_ms{};Rows rows;};
inline bool valid(const Frame& f){
    if(!native_npc_identity::valid(f.scope))return false;
    if(f.op==Op::subscribe)return !f.sequence&&!f.source_age_ms&&f.rows.empty();
    if(f.op!=Op::snapshot||!f.sequence||f.source_age_ms>=ttl_ms||f.rows.size()>max_rows)return false;
    std::bitset<max_campaign_agents> used;std::uint64_t last=0;
    for(const auto& r:f.rows){if(!valid(r)||r.id<=last||used.test(campaign_agent_slot(r.id)))return false;used.set(campaign_agent_slot(r.id));last=r.id;}
    return true;
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=89,width=18,limit=header+max_rows*width;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==10;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    const auto& s=f.scope;Bytes b{'O','V',10,std::uint8_t(f.op)};c::put_token(b,s.token);c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);c::put(b,f.sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);
    c::put(b,f.source_age_ms,2);c::put(b,f.rows.size(),1);
    for(const auto& r:f.rows){c::put(b,r.id,8);c::put(b,r.model,8);c::put(b,std::uint8_t(r.engagement),1);c::put(b,r.visible?1:0,1);}return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4)),0,{}};
    auto& i=f.scope.identity;i.id=std::uint16_t(r.get(2));i.native_client=std::uint32_t(r.get(4));i.birth=r.get(8);for(auto& x:i.member)x=r.get(8);
    f.source_age_ms=std::uint16_t(r.get(2));const auto count=r.get(1);if(count>max_rows||r.n!=count*width)return {};
    for(std::size_t j=0;j<count;++j){Row row{r.get(8),r.get(8),Engagement(r.get(1)),false};const auto seen=r.get(1);if(seen>1)return {};row.visible=seen!=0;f.rows.push_back(row);}
    return !r.n&&valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
}
using View=std::shared_ptr<const Frame>;
inline const Row* match(const View& view,std::uint64_t id,std::uint64_t model){
    if(!view||!id||!model)return nullptr;
    auto i=std::lower_bound(view->rows.begin(),view->rows.end(),id,[](const Row& r,std::uint64_t v){return r.id<v;});
    return i!=view->rows.end()&&i->id==id&&i->model==model?&*i:nullptr;
}
class Mirror final{
    std::array<std::uint64_t,max_campaign_agents> highest_{};View view_;Clock::time_point received_{};std::uint32_t sequence_{};
public:
    std::uint32_t sequence()const noexcept{return sequence_;}
    bool apply(const native_guest_actor::View& own,const Frame& f,Clock::time_point now){
        if(!valid(f)||f.op!=Op::snapshot||f.sequence<=sequence_||!native_npc_identity::matches(own,f.scope)||
           (view_&&(!same_owner(view_->scope,f.scope)||f.scope.actor_sequence<view_->scope.actor_sequence||now<received_)))return false;
        auto next_highest=highest_;
        for(const auto& r:f.rows){auto& highest=next_highest[campaign_agent_slot(r.id)];if(r.id<highest)return false;highest=r.id;}
        auto copy=std::make_shared<const Frame>(f);highest_=next_highest;sequence_=f.sequence;received_=now;view_=std::move(copy);return true;
    }
    View fresh(Clock::time_point now)const{
        if(!view_||now<received_)return {};
        return now-received_+std::chrono::milliseconds(view_->source_age_ms)<std::chrono::milliseconds(ttl_ms)?view_:View{};
    }
};
}
