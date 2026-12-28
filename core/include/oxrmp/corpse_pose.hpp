#pragma once
#include "oxrmp/ranked_prefix.hpp"
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include "oxrmp/campaign.hpp"
#include <chrono>
#include <cmath>
#include <map>
#include <memory>
#include <set>

namespace oxrmp::corpse_pose {
// Explicit, movement-only render observer with settled corpse projections.
// Legacy NPSA and old NPSB do not receive this stream; explicit OV5 native
// guest observation may opt into the same grant-bound corpse frames.
constexpr std::uint32_t capability=0x4e505344; // NPSD
constexpr std::size_t max_rows=4,max_bones=64;
// Local source window: up to eight actual nearby candidates per current
// observer, to permit independent settled results without expanding wire.
constexpr std::size_t source_per_recipient=max_rows*2;
constexpr std::size_t max_source_rows=source_per_recipient*bootstrap::max_guests;
constexpr double relevance_cm=16000.; // 150m render radius + eye/interpolation margin
using Q=std::array<std::int16_t,4>; // x,y,z,w, normalized canonical sign
inline bool canonical_sign(const Q& q){
    for(auto i:{3u,0u,1u,2u})if(q[i])return q[i]>0;
    return false;
}
inline bool valid(const Q& q){
    if(!canonical_sign(q))return false;
    double squared=0;
    for(const auto x:q){if(x==INT16_MIN)return false;squared+=double(x)*x;}
    constexpr double unit=32767.*32767.;
    return squared>=unit*.9998&&squared<=unit*1.0002;
}
inline std::optional<Q> quantize(const std::array<float,4>& q){
    double squared=0;for(auto v:q){if(!std::isfinite(v))return {};squared+=double(v)*v;}
    if(squared<.98||squared>1.02)return {};
    const auto normal=32767./std::sqrt(squared);
    Q out{};for(unsigned i=0;i<4;++i)out[i]=static_cast<std::int16_t>(std::llround(q[i]*normal));
    if(!canonical_sign(out))for(auto& x:out)x=static_cast<std::int16_t>(-x);
    return valid(out)?std::optional<Q>(out):std::nullopt;
}
inline std::optional<std::array<float,4>> rotation(const Q& q){
    if(!valid(q))return {};
    double squared=0;for(auto x:q)squared+=double(x)*x;
    const auto norm=std::sqrt(squared);
    return std::array<float,4>{float(q[0]/norm),float(q[1]/norm),float(q[2]/norm),float(q[3]/norm)};
}
// Shortest-arc normalized interpolation of two verified local visual
// rotations. It never advances gameplay physics beyond observations.
inline std::optional<Q> blend_rotation(const Q& a,const Q& b,double t){
    const auto x=rotation(a),y=rotation(b);if(!x||!y||!std::isfinite(t)||t<0.||t>1.)return {};
    double dot=0.;for(unsigned i=0;i<4;++i)dot+=double((*x)[i])*(*y)[i];
    std::array<float,4> q{};double norm=0.;
    for(unsigned i=0;i<4;++i){q[i]=float((1.-t)*(*x)[i]+t*(dot<0.?-(*y)[i]:(*y)[i]));norm+=double(q[i])*q[i];}
    if(norm<.00001)return {};
    for(auto& c:q)c=float(c/std::sqrt(norm));return quantize(q);
}
struct Bone {std::array<std::int16_t,3> mm{};Q q{};
    bool operator==(const Bone& b)const{return mm==b.mm&&q==b.q;}
};
inline bool valid(const Bone& b){
    return valid(b.q)&&std::all_of(b.mm.begin(),b.mm.end(),[](auto n){return n>=-8192&&n<=8192;});
}
inline unsigned visible_count(std::uint64_t mask){unsigned n=0;for(;mask;mask&=mask-1)++n;return n;}
struct Snapshot{
    std::uint64_t id{},model{},rig{},visible{};
    std::array<std::int32_t,3> root_cm{};Q root_rotation{};
    std::uint8_t bones{},root{};std::vector<Bone> pose; // visible bones in local index order
    bool operator==(const Snapshot& x)const{return std::tie(id,model,rig,visible,root_cm,root_rotation,bones,root,pose)==
        std::tie(x.id,x.model,x.rig,x.visible,x.root_cm,x.root_rotation,x.bones,x.root,x.pose);}
};
using Rows=std::vector<Snapshot>;
inline bool valid(const Snapshot& s){
    if(!s.id||!s.model||!s.rig||!s.bones||s.bones>max_bones||s.root>=s.bones||
       !s.visible||!(s.visible&(UINT64_C(1)<<s.root))||
       (s.bones<64&&(s.visible>>s.bones))||s.pose.size()!=visible_count(s.visible)||!valid(s.root_rotation))return false;
    for(auto p:s.root_cm)if(p < -100000000||p>100000000)return false;
    return std::all_of(s.pose.begin(),s.pose.end(),[](const Bone& b){return valid(b);});
}
// Only pose/root coordinates may change on an already owned detached
// model. A different incarnation, installed rig, index layout or visible
// mask requires a new native bound model, never a partial callback update.
inline bool same_rig_layout(const Snapshot& a,const Snapshot& b){
    return valid(a)&&valid(b)&&std::tie(a.id,a.model,a.rig,a.visible,a.bones,a.root)==
           std::tie(b.id,b.model,b.rig,b.visible,b.bones,b.root);
}
using Position=std::array<std::int32_t,3>;
struct SourceCandidate{std::uint64_t id{};Position root_cm{};};
inline bool valid_position(const Position& p){
    return std::all_of(p.begin(),p.end(),[](auto n){return n>=-100000000&&n<=100000000;});
}
inline double distance_cm2(const Position& a,const Position& b){
    double squared=0.;for(unsigned i=0;i<3;++i){const auto d=double(a[i])-b[i];squared+=d*d;}return squared;
}
// Union the nearest source candidates per actual recipient, rather than
// spending the whole native capture budget close to only the first member.
// The caller holds the complete native census and exact local body centers.
inline std::vector<std::uint64_t> source_ids(const std::vector<SourceCandidate>& candidates,const std::vector<Position>& interests){
    if(candidates.size()>max_campaign_agents||interests.empty()||interests.size()>bootstrap::max_guests)return {};
    std::set<std::uint64_t> known,result;
    for(const auto& row:candidates)if(!row.id||!valid_position(row.root_cm)||!known.insert(row.id).second)return {};
    for(const auto& center:interests){
        if(!valid_position(center))return {};
        std::vector<std::pair<double,std::uint64_t>> nearby;
        for(const auto& row:candidates){const auto d=distance_cm2(center,row.root_cm);if(d<=relevance_cm*relevance_cm)nearby.emplace_back(d,row.id);}
        ranked_prefix(nearby,source_per_recipient);
        for(const auto& row:nearby)result.insert(row.second);
    }
    if(result.size()>max_source_rows)return {};
    return {result.begin(),result.end()};
}
// One immutable ordinary ON four-row image for this exact body only.
// Other recipients can receive different subsets of the same host source.
inline Rows recipient_rows(const Rows& source,const Position& center){
    if(source.size()>max_source_rows||!valid_position(center))return {};
    std::vector<std::pair<double,const Snapshot*>> nearby;
    for(const auto& row:source){if(!valid(row))return {};const auto d=distance_cm2(center,row.root_cm);
        if(d<=relevance_cm*relevance_cm)nearby.emplace_back(d,&row);}
    ranked_prefix(nearby,max_rows,[](const auto& a,const auto& b){return std::tie(a.first,a.second->id)<std::tie(b.first,b.second->id);});
    Rows rows;rows.reserve(nearby.size());for(const auto& row:nearby)rows.push_back(*row.second);
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    return rows;
}
// A still-paged projection need not be the latest nearest rank. It may
// complete only while every exact pose remains in the current complete
// source. Moving bodies, retired/recycled identities and source omission
// invalidate the old prefix; additions and relevance changes do not.
inline bool contains_exact_source(const Rows& source,const Rows& pending){
    if(source.size()>max_source_rows||pending.size()>max_rows)return false;
    for(const auto& row:pending){
        const auto found=std::lower_bound(source.begin(),source.end(),row.id,[](const auto& a,std::uint64_t id){return a.id<id;});
        if(found==source.end()||!(*found==row))return false;
    }
    return true;
}
// No settled result is retained after a complete source scan omits it, a
// pose changes/wakes up, or the host skips the timely observation window.
using Clock=std::chrono::steady_clock;
class Settled {
    struct Candidate{Snapshot pose;Clock::time_point first,last;};
    std::map<std::uint64_t,Candidate> candidates_;
public:
    void clear(){candidates_.clear();}
    Rows observe(Rows actual,Clock::time_point now){
        if(actual.size()>max_source_rows){clear();return {};}
        std::sort(actual.begin(),actual.end(),[](const auto& a,const auto& b){return a.id<b.id;});
        for(std::size_t i=0;i<actual.size();++i)if(!valid(actual[i])||(i&&actual[i-1].id==actual[i].id)){clear();return {};}
        for(auto it=candidates_.begin();it!=candidates_.end();){
            if(std::none_of(actual.begin(),actual.end(),[&](const auto& row){return row.id==it->first;}))it=candidates_.erase(it);else ++it;
        }
        Rows stable;
        for(auto& row:actual){
            auto it=candidates_.find(row.id);
            if(it==candidates_.end()||!(it->second.pose==row)||now<it->second.last||
               now-it->second.last>std::chrono::milliseconds(350)){
                candidates_.insert_or_assign(row.id,Candidate{std::move(row),now,now});continue;
            }
            it->second.last=now;
            if(now-it->second.first>=std::chrono::milliseconds(100))stable.push_back(it->second.pose);
        }
        return stable;
    }
};
}

namespace oxrmp::corpse_pose {
struct Image{std::uint32_t sequence{};Rows rows;};
struct Page{bootstrap::Token token;std::uint64_t grant{};std::uint32_t sequence{};std::uint8_t total{},index{};std::optional<Snapshot> row;};
inline bool valid(const Page& p){
    return bootstrap::wire::codec::token_ok(p.token)&&p.grant&&p.sequence&&p.total<=max_rows&&
        (p.total?(p.index<p.total&&p.row&&valid(*p.row)):(!p.index&&!p.row));
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=50,row_header=54,bone_width=14;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='N'&&d[2]==1&&d[3]==6;}
inline Bytes encode(const Page& p){
    if(!valid(p))return {};
    Bytes out{'O','N',1,6};c::put_token(out,p.token);c::put(out,p.grant,8);c::put(out,p.sequence,4);out.push_back(p.total);out.push_back(p.index);
    if(p.row){const auto& s=*p.row;
        c::put(out,s.id,8);c::put(out,s.model,8);c::put(out,s.rig,8);
        for(auto x:s.root_cm)c::put(out,std::uint32_t(x),4);
        for(auto x:s.root_rotation)c::put(out,std::uint16_t(x),2);
        out.push_back(s.bones);out.push_back(s.root);c::put(out,s.visible,8);
        for(const auto& bone:s.pose){for(auto x:bone.mm)c::put(out,std::uint16_t(x),2);for(auto x:bone.q)c::put(out,std::uint16_t(x),2);}
    }
    return out;
}
inline std::optional<Page> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>header+row_header+max_bones*bone_width)return {};
    c::Reader r{d+4,n-4};Page p{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint8_t(r.get(1)),std::uint8_t(r.get(1)),{}};
    if(!p.total)return !r.n&&valid(p)?std::optional<Page>(p):std::nullopt;
    if(r.n<row_header)return {};
    Snapshot s;s.id=r.get(8);s.model=r.get(8);s.rig=r.get(8);
    for(auto& x:s.root_cm){const auto u=r.get(4);x=static_cast<std::int32_t>(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
    auto word=[&]{const auto u=r.get(2);return static_cast<std::int16_t>(u<=INT16_MAX?int(u):int(u)-65536);};
    for(auto& x:s.root_rotation)x=word();
    s.bones=std::uint8_t(r.get(1));s.root=std::uint8_t(r.get(1));s.visible=r.get(8);
    const auto count=visible_count(s.visible);if(count>max_bones||r.n!=count*bone_width)return {};
    for(unsigned i=0;i<count;++i){Bone b;for(auto& x:b.mm)x=word();for(auto& x:b.q)x=word();s.pose.push_back(b);}
    p.row=std::move(s);return valid(p)?std::optional<Page>(std::move(p)):std::nullopt;
}
}
struct Received{bootstrap::Token token;std::uint64_t grant{};std::uint32_t sequence{};Rows rows;};
class Mirror{
    std::uint64_t grant_{};std::uint32_t sequence_{};std::uint8_t total_{};Rows staged_;
    std::shared_ptr<const Received> view_;
    std::array<std::uint64_t,max_campaign_agents> highest_{};
    Clock::time_point started_{},received_{};
public:
    bool apply(const bootstrap::Token& bound,std::uint64_t own,const Page& page,Clock::time_point now=Clock::now()){
        if(!valid(page)||!(page.token==bound)||!own||page.grant!=own)return false;
        const bool begin=!page.index,same=own==grant_;
        if(begin?(same&&sequence_>=page.sequence):(!same||sequence_!=page.sequence||total_!=page.total||staged_.size()!=page.index||now<started_))return false;
        if(page.row){
            const auto id=page.row->id;const auto slot=campaign_agent_slot(id);
            if(same&&id<highest_[slot])return false;
            if(!begin&&!staged_.empty()&&(staged_.back().id>=id||std::any_of(staged_.begin(),staged_.end(),[&](const auto& r){return campaign_agent_slot(r.id)==slot;})))return false;
        }
        if(begin){
            if(!same){view_.reset();highest_={};}
            grant_=own;sequence_=page.sequence;total_=page.total;staged_.clear();started_=now;
        }
        if(page.row)staged_.push_back(*page.row);
        if(staged_.size()==total_){
            for(const auto& row:staged_)highest_[campaign_agent_slot(row.id)]=row.id;
            received_=started_;view_=std::make_shared<const Received>(Received{bound,grant_,sequence_,std::move(staged_)});
        }
        return true;
    }
    std::shared_ptr<const Received> fresh(Clock::time_point now)const{
        return view_&&now>=received_&&now-received_<std::chrono::milliseconds(1200)?view_:nullptr;
    }
    const std::shared_ptr<const Received>& view()const{return view_;}
};
}
