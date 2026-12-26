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
// Local renderer only. Actual token/section/model observations own the
// visual lifetime, independent of the authoritative pick/drop coordinates.
class VisualTrack final {
public:
    using Clock=std::chrono::steady_clock;
private:
    std::optional<Row> from_,target_;Clock::time_point changed_{};
    std::chrono::milliseconds duration_{100};
public:
    std::optional<Row> sample(Clock::time_point now)const{
        if(!target_)return {};
        if(!from_||now<changed_||now-changed_>=duration_)return target_;
        const double t=std::chrono::duration<double>(now-changed_).count()/std::chrono::duration<double>(duration_).count();
        auto shown=*target_;
        const auto rotation=corpse_pose::blend_rotation(from_->visual->q,target_->visual->q,t);if(!rotation)return target_;
        shown.visual->q=*rotation;
        for(unsigned i=0;i<3;++i)shown.cm[i]=std::int32_t(std::llround((1.-t)*from_->cm[i]+t*target_->cm[i]));
        return valid(shown)?std::optional<Row>(std::move(shown)):target_;
    }
    bool accept(const Row& row,Clock::time_point now){
        if(!valid(row)||!row.visual){from_.reset();target_.reset();return false;}
        if(target_&&now<changed_)return false;
        if(target_&&*target_==row)return true;
        const auto prior=sample(now);
        const auto interval=target_?now-changed_:Clock::duration::zero();
        const bool same=prior&&prior->token==row.token&&prior->section==row.section&&prior->visual->model==row.visual->model;
        from_=same&&interval<=std::chrono::milliseconds(650)&&corpse_pose::distance_cm2(prior->cm,row.cm)<=40000.?prior:std::nullopt;
        duration_=from_?std::clamp(std::chrono::duration_cast<std::chrono::milliseconds>(interval),std::chrono::milliseconds(75),std::chrono::milliseconds(300)):std::chrono::milliseconds(100);
        target_=row;changed_=now;return true;
    }
};
// Optional timed observation: old OV5 op1/2/3 are byte-identical. An
// unavailable source is not an authoritative empty census, and a cached
// palette must not obtain a new TTL merely by entering the reliable queue.
constexpr std::uint16_t source_ttl_ms=1400,ttl_ms=1500;
enum class Op:std::uint8_t {subscribe=1,snapshot=2,withdraw=3,subscribe_timed=4,timed_snapshot=5,timed_incomplete=6};
inline bool subscription(Op op){return op==Op::subscribe||op==Op::subscribe_timed;}
inline bool timed(Op op){return op==Op::subscribe_timed||op==Op::timed_snapshot||op==Op::timed_incomplete;}
struct Frame {Op op;Scope scope;std::uint32_t sequence{};Rows rows;std::uint16_t source_age_ms{};};
inline bool valid(const Frame& f){
    if(!native_npc_identity::valid(f.scope))return false;
    if(subscription(f.op))return !f.sequence&&f.rows.empty()&&!f.source_age_ms;
    if(f.op==Op::withdraw||f.op==Op::timed_incomplete)return f.sequence&&f.rows.empty()&&!f.source_age_ms;
    return f.sequence&&valid(f.rows)&&((f.op==Op::snapshot&&!f.source_age_ms)||(f.op==Op::timed_snapshot&&f.source_age_ms<source_ttl_ms));
}
// Immediate disappearance of an actually rendered row is not ordinary pose
// churn. A current complete census can retract it before the pose cadence.
inline bool withdrew_visual(const Rows& previous,const Rows& current){
    for(const auto& row:previous)if(row.visual){
        const auto i=std::lower_bound(current.begin(),current.end(),row.token,[](const Row& x,std::uint32_t token){return x.token<token;});
        if(i==current.end()||i->token!=row.token||i->section!=row.section||!i->visual||i->visual->model!=row.visual->model)return true;
    }
    return false;
}
using Clock=std::chrono::steady_clock;
inline std::chrono::milliseconds heartbeat(std::uint16_t sent_age){
    return std::chrono::milliseconds(std::clamp(int(ttl_ms)-int(sent_age)-250,150,600));
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=87,timed_header=header+2,row_fixed=25,row_visual=16,limit=timed_header+ground_loot::max_drops*(row_fixed+row_visual);
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==5;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    const auto& s=f.scope;Bytes b{'O','V',5,std::uint8_t(f.op)};c::put_token(b,s.token);c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);c::put(b,f.sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);
    c::put(b,f.rows.size(),1);if(timed(f.op))c::put(b,f.source_age_ms,2);
    for(const auto& row:f.rows){c::put(b,row.token,4);c::put(b,row.section,8);for(auto x:row.cm)c::put(b,std::uint32_t(x),4);c::put(b,row.visual?1u:0u,1);
        if(row.visual){c::put(b,row.visual->model,8);for(auto x:row.visual->q)c::put(b,std::uint16_t(x),2);}}
    return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit||d[3]<1||d[3]>6)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4)),{}};
    auto& i=f.scope.identity;i.id=std::uint16_t(r.get(2));i.native_client=std::uint32_t(r.get(4));i.birth=r.get(8);for(auto& x:i.member)x=r.get(8);
    const auto count=r.get(1);if(count>ground_loot::max_drops)return {};
    if(timed(f.op)){if(n<timed_header)return {};f.source_age_ms=std::uint16_t(r.get(2));}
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
    View view_;Rows last_complete_;std::optional<Scope> scope_;std::uint32_t sequence_{},highest_{};bool retired_=false,timed_=false;
    Clock::time_point received_{};
public:
    bool apply(const native_guest_actor::View& own,const Frame& f,Clock::time_point now=Clock::now()){
        if(retired_||!valid(f)||subscription(f.op)||f.sequence<=sequence_||!native_npc_identity::matches(own,f.scope)||
           (scope_&&(!native_npc_identity::same_owner(*scope_,f.scope)||f.scope.actor_sequence<scope_->actor_sequence||now<received_))||
           (timed_&&f.op==Op::snapshot))return false;
        for(const auto& r:f.rows){
            // An unavailable image retains the last complete token census
            // only as identity evidence, never as visible or fresh rows.
            const auto prior=std::lower_bound(last_complete_.begin(),last_complete_.end(),r.token,[](const Row& x,std::uint32_t t){return x.token<t;});
            const bool known=prior!=last_complete_.end()&&prior->token==r.token;
            if((known&&prior->section!=r.section)||(!known&&r.token<=highest_))return false;
        }
        if(!f.rows.empty())highest_=(std::max)(highest_,f.rows.back().token);
        scope_=f.scope;sequence_=f.sequence;received_=now;timed_=timed_||timed(f.op);
        if(f.op==Op::withdraw){view_.reset();last_complete_.clear();retired_=true;}
        else if(f.op==Op::timed_incomplete)view_.reset(); // no token retirement or TTL renewal
        else {last_complete_=f.rows;view_=std::make_shared<const Frame>(f);}
        return true;
    }
    // A real legacy snapshot confirms the old lane, not the absence of
    // newer support. After initial fallback, permit a separate bounded
    // timed upgrade on this owner. An actual timed snapshot/incomplete or
    // terminal withdrawal stops negotiation. No token/lifetime is renewed.
    std::optional<Op> subscription_candidate(unsigned initial,unsigned upgrade)const noexcept{
        if(retired_||timed_)return {};
        if(sequence_)return upgrade<3?std::optional<Op>(Op::subscribe_timed):std::nullopt;
        if(initial>=5)return {};
        return initial<3?Op::subscribe_timed:Op::subscribe;
    }
    std::uint32_t sequence()const noexcept{return sequence_;}
    const View& view()const noexcept{return view_;}
    View fresh(Clock::time_point now)const{
        return view_&&now>=received_&&now-received_+std::chrono::milliseconds(view_->source_age_ms)<std::chrono::milliseconds(ttl_ms)?view_:View{};
    }
};
}
