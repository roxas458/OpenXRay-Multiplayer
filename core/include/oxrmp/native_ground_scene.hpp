#pragma once
#include "oxrmp/native_npc_identity.hpp"
#include "oxrmp/ground_loot.hpp"
#include "oxrmp/corpse_pose.hpp"

namespace oxrmp::native_ground_scene {
// OV5: explicit native-host observation subscription. No stock object ID,
// take/use/drop verb, arbitrary model path or permission to create an item.
using Scope=native_npc_identity::Scope;
struct Visual {
    std::uint64_t model{};corpse_pose::Q q{};
    bool operator==(const Visual& other)const noexcept{return model==other.model&&q==other.q;}
};
struct Row {
    std::uint32_t token{};std::uint64_t section{};std::array<std::int32_t,3> cm{};
    // An actual observed item can temporarily lack a verified local visual.
    // Keep its identity, never synthesize an orientation or a different mesh.
    std::optional<Visual> visual;
    bool operator==(const Row& x)const{return token==x.token&&section==x.section&&cm==x.cm&&visual==x.visual;}
};
using Rows=std::vector<Row>;
inline bool valid(const Row& r){
    if(!r.token||!ground_loot::allowed(r.section)||(r.visual&&(!r.visual->model||!corpse_pose::valid(r.visual->q))))return false;
    return std::all_of(r.cm.begin(),r.cm.end(),[](auto n){return n>=-100000000&&n<=100000000;});
}
inline bool valid(const Rows& rows){
    if(rows.size()>ground_loot::max_drops)return false;
    std::uint32_t last=0;
    for(const auto& r:rows){if(!valid(r)||r.token<=last)return false;last=r.token;}return true;
}
inline bool matches_actual(const Rows& rows,const ground_loot::List& actual){
    if(!valid(rows)||!ground_loot::valid(actual)||rows.size()!=actual.size())return false;
    for(std::size_t n=0;n<rows.size();++n)if(rows[n].token!=actual[n].token||rows[n].section!=actual[n].section||rows[n].cm!=actual[n].position)return false;
    return true;
}
enum class Op:std::uint8_t {subscribe=1,snapshot=2,withdraw=3};
struct Frame {Op op;Scope scope;std::uint32_t sequence{};Rows rows;};
inline bool valid(const Frame& f){
    if(!native_npc_identity::valid(f.scope))return false;
    if(f.op==Op::subscribe)return !f.sequence&&f.rows.empty();
    if(f.op==Op::withdraw)return f.sequence&&f.rows.empty();
    return f.op==Op::snapshot&&f.sequence&&valid(f.rows);
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=87,row_fixed=25,row_visual=16,limit=header+ground_loot::max_drops*(row_fixed+row_visual);
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==5;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    const auto& s=f.scope;Bytes b{'O','V',5,std::uint8_t(f.op)};c::put_token(b,s.token);c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);c::put(b,f.sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);
    c::put(b,f.rows.size(),1);
    for(const auto& row:f.rows){c::put(b,row.token,4);c::put(b,row.section,8);for(auto x:row.cm)c::put(b,std::uint32_t(x),4);c::put(b,row.visual?1u:0u,1);
        if(row.visual){c::put(b,row.visual->model,8);for(auto x:row.visual->q)c::put(b,std::uint16_t(x),2);}}
    return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit||d[3]<1||d[3]>3)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4)),{}};
    auto& i=f.scope.identity;i.id=std::uint16_t(r.get(2));i.native_client=std::uint32_t(r.get(4));i.birth=r.get(8);for(auto& x:i.member)x=r.get(8);
    const auto count=r.get(1);if(count>ground_loot::max_drops)return {};
    for(std::size_t n=0;n<count;++n){
        if(r.n<row_fixed)return {};
        Row x{std::uint32_t(r.get(4)),r.get(8),{}, {}};
        for(auto& p:x.cm){const auto u=r.get(4);p=std::int32_t(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
        const auto shown=r.get(1);if(shown>1||(shown&&r.n<row_visual))return {};
        if(shown){Visual v;v.model=r.get(8);for(auto& q:v.q){const auto u=r.get(2);q=std::int16_t(u<=INT16_MAX?int(u):int(u)-65536);}x.visual=v;}
        f.rows.push_back(std::move(x));
    }
    return !r.n&&valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
}
using View=std::shared_ptr<const Frame>;
class Mirror final {
    View view_;std::optional<Scope> scope_;std::uint32_t sequence_{},highest_{};bool retired_=false;
public:
    bool apply(const native_guest_actor::View& own,const Frame& f){
        if(retired_||!valid(f)||f.op==Op::subscribe||f.sequence<=sequence_||!native_npc_identity::matches(own,f.scope)||
           (scope_&&(!native_npc_identity::same_owner(*scope_,f.scope)||f.scope.actor_sequence<scope_->actor_sequence)))return false;
        for(const auto& r:f.rows){
            const Row* prior=nullptr;if(view_){const auto it=std::lower_bound(view_->rows.begin(),view_->rows.end(),r.token,[](const Row& x,std::uint32_t t){return x.token<t;});if(it!=view_->rows.end()&&it->token==r.token)prior=&*it;}
            if((prior&&prior->section!=r.section)||(!prior&&r.token<=highest_))return false;
        }
        if(!f.rows.empty())highest_=(std::max)(highest_,f.rows.back().token);
        scope_=f.scope;sequence_=f.sequence;
        if(f.op==Op::withdraw){view_.reset();retired_=true;}
        else view_=std::make_shared<const Frame>(f);
        return true;
    }
    std::uint32_t sequence()const noexcept{return sequence_;}
    const View& view()const noexcept{return view_;}
};
}
