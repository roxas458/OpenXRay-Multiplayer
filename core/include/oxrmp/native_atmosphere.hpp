#pragma once
#include "oxrmp/native_npc_identity.hpp"
#include "oxrmp/environment.hpp"
#include "oxrmp/corpse_pose.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>

namespace oxrmp::native_atmosphere {
// OV6 is an optional presentation receipt only. No raw stock clock, damage,
// zone activation, game/script invocation, native object ID or asset path.
using Scope=native_npc_identity::Scope;
using native_npc_identity::same_owner;
constexpr std::size_t source_limit=512,zone_limit=24;
constexpr std::uint64_t ttl_ms=2000;
enum class Phase:std::uint8_t {idle,awaking,blowout,accumulate,disabled};
// A complete current bounding-sphere observation. It is not a collider,
// persistent zone identity, detector visibility or exact damage footprint.
struct Zone {
    std::uint64_t section{};std::array<std::int32_t,3> cm{};std::uint32_t radius_cm{};Phase phase{};
    auto key()const{return std::tie(section,cm,radius_cm);}
    bool operator==(const Zone& z)const{return key()==z.key()&&phase==z.phase;}
};
using Zones=std::vector<Zone>;
inline bool valid(const Zone& z){
    return z.section&&z.radius_cm&&z.radius_cm<=100000&&z.phase<=Phase::disabled&&
        std::all_of(z.cm.begin(),z.cm.end(),[](auto n){return n>=-100000000&&n<=100000000;});
}
inline bool valid_zones(const Zones& z,std::size_t limit){
    if(z.size()>limit)return false;
    for(std::size_t i=0;i<z.size();++i)if(!valid(z[i])||(i&&!(z[i-1].key()<z[i].key())))return false;
    return true;
}
inline std::optional<Zones> near_zones(const Zones& source,const std::array<std::int32_t,3>& at){
    if(!valid_zones(source,source_limit))return {};
    std::vector<std::pair<double,const Zone*>> nearby;
    for(const auto& z:source){double d=0;for(unsigned i=0;i<3;++i){const double v=double(z.cm[i])-at[i];d+=v*v;}
        const auto radius=(std::max)(0.,std::sqrt(d)-z.radius_cm);if(radius<=16000.)nearby.emplace_back(radius,&z);}
    std::sort(nearby.begin(),nearby.end(),[](auto a,auto b){return std::tuple(a.first,a.second->key())<std::tuple(b.first,b.second->key());});
    Zones result;for(std::size_t i=0;i<std::min(nearby.size(),zone_limit);++i)result.push_back(*nearby[i].second);
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.key()<b.key();});return result;
}
// Only actual stock currently playing looped renderer groups, not zone
// geometry, detector discoveries, damage, or one-shot particle phases.
// id is a monotonically allocated native particle play birth, never a
// stock ID or address. asset is an exact installed library name fingerprint.
constexpr std::size_t idle_limit=8;
constexpr std::uint64_t idle_ttl_ms=1000;
inline std::uint64_t idle_asset(std::string_view name){
    if(name.empty()||name.size()>160||name.front()=='\\'||name.back()=='\\'||name.find("\\\\")!=std::string_view::npos)return 0;
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned char c:name){
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='\\'))return 0;
        hash^=c;hash*=1099511628211ull;
    }
    return hash;
}
struct IdleParticle{
    std::uint64_t id{},asset{};corpse_pose::Position origin_cm{};corpse_pose::Q rotation{};
    bool operator==(const IdleParticle& b)const{return std::tie(id,asset,origin_cm,rotation)==std::tie(b.id,b.asset,b.origin_cm,b.rotation);}
};
using IdleParticles=std::vector<IdleParticle>;
inline bool valid(const IdleParticle& row){return row.id&&row.asset&&corpse_pose::valid_position(row.origin_cm)&&corpse_pose::valid(row.rotation);}
inline bool valid_idle(const IdleParticles& rows,std::size_t limit){
    if(rows.size()>limit)return false;
    for(std::size_t i=0;i<rows.size();++i)if(!valid(rows[i])||(i&&rows[i-1].id>=rows[i].id))return false;
    return true;
}
inline std::optional<IdleParticles> near_idle(const IdleParticles& source,const corpse_pose::Position& at,std::size_t cap=idle_limit){
    if(cap>idle_limit||!valid_idle(source,source_limit)||!corpse_pose::valid_position(at))return {};
    std::vector<std::pair<double,const IdleParticle*>> ranked;
    for(const auto& row:source){const auto d=corpse_pose::distance_cm2(at,row.origin_cm);if(d<=16000.*16000.)ranked.emplace_back(d,&row);}
    std::sort(ranked.begin(),ranked.end(),[](auto a,auto b){return std::tie(a.first,a.second->id)<std::tie(b.first,b.second->id);});
    IdleParticles result;for(std::size_t i=0;i<(std::min)(cap,ranked.size());++i)result.push_back(*ranked[i].second);
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.id<b.id;});return result;
}
// A real finite stock group Play edge. Source age is measured at the
// native event capture, not inferred from zone phase. No raw object ID.
constexpr std::size_t burst_limit=4,burst_slots_per_zone=4,burst_source_limit=source_limit*burst_slots_per_zone;
constexpr std::uint64_t burst_ttl_ms=1000,burst_start_ms=500;
struct BurstParticle{
    IdleParticle particle;std::uint16_t duration_ms{},age_ms{};
    bool operator==(const BurstParticle& b)const{return particle==b.particle&&duration_ms==b.duration_ms&&age_ms==b.age_ms;}
};
using BurstParticles=std::vector<BurstParticle>;
inline bool valid(const BurstParticle& b){return valid(b.particle)&&b.duration_ms&&b.duration_ms<=5000&&b.age_ms<b.duration_ms;}
inline bool valid_bursts(const BurstParticles& rows,std::size_t limit){
    if(rows.size()>limit)return false;
    for(std::size_t i=0;i<rows.size();++i)if(!valid(rows[i])||(i&&rows[i-1].particle.id>=rows[i].particle.id))return false;
    return true;
}
inline bool burst_current(const BurstParticle& row,std::uint64_t elapsed){
    return valid(row)&&elapsed<burst_ttl_ms&&elapsed+row.age_ms<row.duration_ms;
}
inline std::optional<BurstParticles> near_bursts(const BurstParticles& source,const corpse_pose::Position& at,std::size_t cap,std::uint64_t elapsed){
    if(cap>burst_limit||!valid_bursts(source,burst_source_limit)||!corpse_pose::valid_position(at))return {};
    BurstParticles out;if(!cap)return out;
    using Rank=std::pair<double,const BurstParticle*>;
    // Keep at most the negotiated wire slots for THIS guest. The full,
    // bounded host census is shared, but proximity is never global.
    std::array<Rank,burst_limit> best{};std::size_t used=0;
    const auto key=[](const Rank& r){return std::tuple(r.first,r.second->age_ms,r.second->particle.id);};
    for(const auto& row:source){
        const auto d=corpse_pose::distance_cm2(at,row.particle.origin_cm);
        if(d>16000.*16000.||!burst_current(row,elapsed))continue;
        const Rank candidate{d,&row};
        auto pos=std::lower_bound(best.begin(),best.begin()+used,candidate,[&](const Rank& a,const Rank& b){return key(a)<key(b);});
        if(pos==best.begin()+cap)continue;
        if(used<cap)++used;
        std::move_backward(pos,best.begin()+used-1,best.begin()+used);
        *pos=candidate;
    }
    out.reserve(used);for(std::size_t i=0;i<used;++i){const auto* row=best[i].second;out.push_back(*row);}
    std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.particle.id<b.particle.id;});return out;
}
// Per exact recipient lifetime. Seed from the initial observed window;
// unseen older/reordered edges cannot restart a finished local effect.
class BurstEdges final{
    bool seeded_{};std::uint64_t seen_{};
public:
    bool seed(const BurstParticles& rows){
        if(seeded_)return false;seeded_=true;if(!rows.empty())seen_=rows.back().particle.id;return true;
    }
    bool take(std::uint64_t id){if(!seeded_||!id||id<=seen_)return false;seen_=id;return true;}
};
// A fresh observed birth may wait solely for the owner's bounded renderer
// allocation budget. Keep it only while the same current source still
// contains the exact immutable play identity and duration. Taking consumes
// it before lookup/creation; a missing asset or failed Play cannot retry.
class BurstPending final{
public:
    struct Admission{
        BurstParticle source;std::uint64_t age{},at{};
        std::optional<std::uint64_t> live_age(std::uint64_t now)const{
            if(!valid(source)||age>burst_start_ms||age>=source.duration_ms||now<at||now-at>burst_start_ms-age)return {};
            const auto elapsed=age+(now-at);
            return elapsed<source.duration_ms?std::optional<std::uint64_t>(elapsed):std::nullopt;
        }
    };
private:
    std::map<std::uint64_t,Admission> pending_;
public:
    void clear(){pending_.clear();}
    std::size_t size()const noexcept{return pending_.size();}
    void frame(const BurstParticles& current,const std::set<std::uint64_t>& fresh,std::uint64_t elapsed,std::uint64_t now){
        std::map<std::uint64_t,Admission> next;
        if(!valid_bursts(current,burst_limit)){clear();return;}
        for(const auto& row:current){
            const auto id=row.particle.id;
            if(!burst_current(row,elapsed))continue;
            auto age=elapsed+row.age_ms;
            const auto prior=pending_.find(id);
            if(prior!=pending_.end()){
                const auto& old=prior->second;
                if(!(old.source.particle==row.particle)||old.source.duration_ms!=row.duration_ms)continue;
                const auto actual=old.live_age(now);if(!actual)continue;
                age=(std::max)(age,*actual); // never extend the original fresh-start deadline
            }else if(!fresh.count(id))continue;
            Admission candidate{row,age,now};
            if(candidate.live_age(now))next.emplace(id,std::move(candidate));
        }
        pending_.swap(next); // absent/scope-retired/changed observations are never retained
    }
    std::optional<Admission> take(std::uint64_t now){
        while(!pending_.empty()){
            auto it=pending_.begin();auto value=it->second;pending_.erase(it);
            if(value.live_age(now))return value;
        }
        return {};
    }
};
struct Sample {
    EnvironmentState sky;
    // Unknown/incomplete host zone source is NOT a complete empty census.
    std::optional<Zones> zones;
    std::optional<IdleParticles> idle_particles{};
    std::optional<BurstParticles> bursts{};
    bool operator==(const Sample& b)const{return sky==b.sky&&zones==b.zones&&idle_particles==b.idle_particles&&bursts==b.bursts;}
};
inline bool valid(const Sample& s,std::size_t limit=zone_limit){return valid_environment(s.sky)&&(!s.zones||valid_zones(*s.zones,limit))&&
    (!s.idle_particles||(s.zones&&valid_idle(*s.idle_particles,limit==source_limit?source_limit:idle_limit)))&&
    (!s.bursts||(s.zones&&valid_bursts(*s.bursts,limit==source_limit?burst_source_limit:burst_limit)));}

// Optional extension on a separate negotiated OV6 operation. Original
// subscribe/snapshot/withdraw bytes stay unchanged. This is native point
// contact with the actual marked host task restrictor, NOT immunity.
enum class ContactState:std::uint8_t {unknown=0,outside=1,inside=2};
struct Contact {ContactState state=ContactState::unknown;std::array<std::int32_t,3> position{};std::uint64_t role{},step{};std::uint16_t source_age_ms{};};
inline bool valid(const Contact& c){return (c.state==ContactState::outside||c.state==ContactState::inside)&&c.role&&c.step&&c.source_age_ms<250&&
    companion_input::valid(companion_input::BodyPose{c.position,0,1});}
enum class Op:std::uint8_t {subscribe=1,snapshot=2,withdraw=3,subscribe_contact=4,contact_snapshot=5,subscribe_latest=6,latest_snapshot=7,subscribe_idle=8,idle_snapshot=9,subscribe_burst=10,burst_snapshot=11};
// Read-only optional subscription progress, not a received image or
// a native permission. Count only actually queued requests and accepted
// projection versions. An idle snapshot with no particle group still
// proves support, and a terminal withdrawal stops every retry.
class SubscribeRetry final{
    struct Attempt{unsigned count{};std::uint64_t at{};};
    std::array<Attempt,5> attempts_{};unsigned seen_{};bool retired_{};
    static constexpr unsigned request_rank(Op op){return op==Op::subscribe?1u:op==Op::subscribe_contact?2u:op==Op::subscribe_latest?3u:op==Op::subscribe_idle?4u:op==Op::subscribe_burst?5u:0u;}
    static constexpr unsigned projection_rank(Op op){return op==Op::snapshot?1u:op==Op::contact_snapshot?2u:op==Op::latest_snapshot?3u:op==Op::idle_snapshot?4u:op==Op::burst_snapshot?5u:0u;}
public:
    bool due(Op op,std::uint64_t now)const noexcept{
        const auto rank=request_rank(op);if(retired_||!rank||rank<=seen_)return false;
        const auto& a=attempts_[rank-1];return a.count<4&&(!a.count||(now>=a.at&&now-a.at>=700));
    }
    void sent(Op op,std::uint64_t now)noexcept{
        if(!due(op,now))return;auto& a=attempts_[request_rank(op)-1];++a.count;a.at=now;
    }
    void observe(Op accepted)noexcept{
        if(accepted==Op::withdraw){retired_=true;return;}
        if(!retired_)seen_=(std::max)(seen_,projection_rank(accepted));
    }
};
struct Frame {Op op;Scope scope;std::uint32_t sequence{};std::optional<Sample> sample;std::uint16_t source_age_ms{};std::optional<Contact> contact{};};
inline bool valid(const Frame& f){
    if(!native_npc_identity::valid(f.scope))return false;
    if(f.op==Op::subscribe||f.op==Op::subscribe_contact||f.op==Op::subscribe_latest||f.op==Op::subscribe_idle||f.op==Op::subscribe_burst)return !f.sequence&&!f.sample&&!f.source_age_ms&&!f.contact;
    if(f.op==Op::withdraw)return f.sequence&&!f.sample&&!f.source_age_ms&&!f.contact;
    return (f.op==Op::snapshot||f.op==Op::contact_snapshot||f.op==Op::latest_snapshot||f.op==Op::idle_snapshot||f.op==Op::burst_snapshot)&&f.sequence&&f.sample&&f.source_age_ms<1200&&valid(*f.sample)&&
        (!f.sample->idle_particles||f.op==Op::idle_snapshot||f.op==Op::burst_snapshot)&&
        (!f.sample->bursts||(f.op==Op::burst_snapshot&&std::all_of(f.sample->bursts->begin(),f.sample->bursts->end(),[&](const auto& row){return burst_current(row,f.source_age_ms);})))&&
        (!f.contact||((f.op==Op::contact_snapshot||f.op==Op::latest_snapshot||f.op==Op::idle_snapshot||f.op==Op::burst_snapshot)&&f.sample->sky.shelter.phase==ShelterPhase::target&&valid(*f.contact)));
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=88,zone_size=25,idle_size=36,burst_size=40,limit=header+2+environment_payload_max+2+zone_limit*zone_size+31+2+idle_limit*idle_size+2+burst_limit*burst_size;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==6;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    const auto& s=f.scope;Bytes b{'O','V',6,std::uint8_t(f.op)};c::put_token(b,s.token);c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);c::put(b,f.sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);c::put(b,f.source_age_ms,2);
    if(f.sample){Bytes e;if(!encode_environment(e,f.sample->sky))return {};c::put(b,e.size(),2);b.insert(b.end(),e.begin(),e.end());
        c::put(b,f.sample->zones?1:0,1);if(f.sample->zones){c::put(b,f.sample->zones->size(),1);for(const auto& z:*f.sample->zones){
            c::put(b,z.section,8);for(auto v:z.cm)c::put(b,std::uint32_t(v),4);c::put(b,z.radius_cm,4);c::put(b,std::uint8_t(z.phase),1);}}}
    if(f.op==Op::contact_snapshot||f.op==Op::latest_snapshot||f.op==Op::idle_snapshot||f.op==Op::burst_snapshot){c::put(b,f.contact?std::uint8_t(f.contact->state):0,1);
        if(f.contact){for(auto x:f.contact->position)c::put(b,std::uint32_t(x),4);c::put(b,f.contact->role,8);c::put(b,f.contact->step,8);c::put(b,f.contact->source_age_ms,2);}}
    if(f.op==Op::idle_snapshot||f.op==Op::burst_snapshot){
        c::put(b,f.sample->idle_particles?1:0,1);
        if(f.sample->idle_particles){c::put(b,f.sample->idle_particles->size(),1);
            for(const auto& row:*f.sample->idle_particles){c::put(b,row.id,8);c::put(b,row.asset,8);
                for(auto v:row.origin_cm)c::put(b,std::uint32_t(v),4);for(auto v:row.rotation)c::put(b,std::uint16_t(v),2);}}
    }
    if(f.op==Op::burst_snapshot){
        c::put(b,f.sample->bursts?1:0,1);
        if(f.sample->bursts){c::put(b,f.sample->bursts->size(),1);
            for(const auto& row:*f.sample->bursts){const auto& p=row.particle;c::put(b,p.id,8);c::put(b,p.asset,8);
                for(auto v:p.origin_cm)c::put(b,std::uint32_t(v),4);for(auto v:p.rotation)c::put(b,std::uint16_t(v),2);
                c::put(b,row.duration_ms,2);c::put(b,row.age_ms,2);}}
    }
    return b.size()<=limit?std::move(b):Bytes{};
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit||d[3]<1||d[3]>11)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4)),{}};
    auto& i=f.scope.identity;i.id=std::uint16_t(r.get(2));i.native_client=std::uint32_t(r.get(4));i.birth=r.get(8);for(auto& x:i.member)x=r.get(8);f.source_age_ms=std::uint16_t(r.get(2));
    if(f.op==Op::snapshot||f.op==Op::contact_snapshot||f.op==Op::latest_snapshot||f.op==Op::idle_snapshot||f.op==Op::burst_snapshot){if(r.n<3)return {};const auto size=r.get(2);if(size>=r.n||size<environment_payload_min||size>environment_payload_max)return {};
        Sample s;if(!decode_environment(r.d,std::size_t(size),s.sky))return {};r.d+=size;r.n-=size;
        const auto known=r.get(1);if(known>1)return {};
        if(known){if(!r.n)return {};const auto count=r.get(1);if(count>zone_limit||r.n<count*zone_size||(f.op==Op::snapshot&&r.n!=count*zone_size))return {};Zones rows;
            for(std::size_t k=0;k<count;++k){Zone z;z.section=r.get(8);for(auto& p:z.cm){const auto u=r.get(4);p=std::int32_t(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}z.radius_cm=std::uint32_t(r.get(4));z.phase=Phase(r.get(1));rows.push_back(z);}s.zones=std::move(rows);}
        f.sample=std::move(s);
    }
    if(f.op==Op::contact_snapshot||f.op==Op::latest_snapshot||f.op==Op::idle_snapshot||f.op==Op::burst_snapshot){if(!r.n)return {};const auto state=r.get(1);if(state>2)return {};
        if(state){if(r.n<30||(f.op!=Op::idle_snapshot&&f.op!=Op::burst_snapshot&&r.n!=30))return {};Contact contact;contact.state=ContactState(state);
            for(auto& p:contact.position){const auto u=r.get(4);p=std::int32_t(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
            contact.role=r.get(8);contact.step=r.get(8);contact.source_age_ms=std::uint16_t(r.get(2));f.contact=contact;}}
    if(f.op==Op::idle_snapshot||f.op==Op::burst_snapshot){
        if(!r.n)return {};const auto known=r.get(1);if(known>1)return {};
        if(known){
            if(!r.n)return {};const auto count=r.get(1);if(count>idle_limit||r.n<count*idle_size||(f.op==Op::idle_snapshot&&r.n!=count*idle_size))return {};IdleParticles rows;
            for(std::size_t k=0;k<count;++k){IdleParticle row;row.id=r.get(8);row.asset=r.get(8);
                for(auto& p:row.origin_cm){const auto u=r.get(4);p=std::int32_t(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
                for(auto& q:row.rotation){const auto u=r.get(2);q=std::int16_t(u<=INT16_MAX?std::int32_t(u):std::int32_t(u)-65536);}
                rows.push_back(row);}
            f.sample->idle_particles=std::move(rows);
        }
    }
    if(f.op==Op::burst_snapshot){
        if(!r.n)return {};const auto known=r.get(1);if(known>1)return {};
        if(known){
            if(!r.n)return {};const auto count=r.get(1);if(count>burst_limit||r.n!=count*burst_size)return {};BurstParticles rows;
            for(std::size_t k=0;k<count;++k){BurstParticle row;auto& p=row.particle;p.id=r.get(8);p.asset=r.get(8);
                for(auto& v:p.origin_cm){const auto u=r.get(4);v=std::int32_t(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
                for(auto& q:p.rotation){const auto u=r.get(2);q=std::int16_t(u<=INT16_MAX?std::int32_t(u):std::int32_t(u)-65536);}
                row.duration_ms=std::uint16_t(r.get(2));row.age_ms=std::uint16_t(r.get(2));rows.push_back(row);}
            f.sample->bursts=std::move(rows);
        }
    }
    return !r.n&&valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
}
using View=std::shared_ptr<const Frame>;
class Mirror final {
    View view_;std::optional<Scope> scope_;std::uint32_t sequence_{},revision_{};std::uint64_t level_{};bool retired_=false;
public:
    bool apply(const native_guest_actor::View& own,const Frame& f){
        if(retired_||!valid(f)||(f.op==Op::subscribe||f.op==Op::subscribe_contact||f.op==Op::subscribe_latest||f.op==Op::subscribe_idle||f.op==Op::subscribe_burst)||f.sequence<=sequence_||!native_npc_identity::matches(own,f.scope)||
           (scope_&&(!same_owner(*scope_,f.scope)||f.scope.actor_sequence<scope_->actor_sequence)))return false;
        if(f.sample&&(f.sample->sky.revision<=revision_||(level_&&f.sample->sky.level!=level_)))return false;
        scope_=f.scope;sequence_=f.sequence;
        if(f.sample){revision_=f.sample->sky.revision;level_=f.sample->sky.level;view_=std::make_shared<const Frame>(f);}
        else{view_.reset();retired_=true;}
        return true;
    }
    std::uint32_t sequence()const noexcept{return sequence_;}
    const View& view()const noexcept{return view_;}
};
struct Presentation {View image;EnvironmentView timing;bool has_shelter_distance=false;unsigned shelter_m=0;ContactState contact=ContactState::unknown;bool idle_current=false;std::uint64_t source_elapsed_ms{};};
inline std::optional<Presentation> presentation(const View& view,std::uint64_t age_ms){
    if(!view||!valid(*view)||!view->sample||age_ms>=ttl_ms||age_ms+view->source_age_ms>=ttl_ms)return {};
    age_ms+=view->source_age_ms;
    const auto& s=view->sample->sky;
    const auto sky=std::uint32_t(age_ms*s.factor_milli/1000),clock=std::uint32_t(age_ms*s.clock_factor_milli/1000);
    Presentation result{view,{(sky+s.sky_ms)%environment_day,(clock+s.clock_ms)%environment_day,s.remaining_ms>sky?s.remaining_ms-sky:0}};
    result.idle_current=(view->op==Op::idle_snapshot||view->op==Op::burst_snapshot)&&view->sample->idle_particles&&age_ms<idle_ttl_ms;
    result.source_elapsed_ms=age_ms;
    return result;
}
// Use this recipient's actual host-reported position, never the story actor's
// location, a camera or a client-supplied claim. The objective is not proof
// of safety, emission damage, or physical shelter membership.
inline std::optional<Presentation> presentation(const View& view,std::uint64_t age_ms,const native_guest_actor::View& own){
    if(!view||!native_npc_identity::matches(own,view->scope)||!companion_input::valid(own.body))return {};
    auto result=presentation(view,age_ms);
    if(result&&view->sample->sky.shelter.phase==ShelterPhase::target){
        double meters2=0;
        for(unsigned i=0;i<3;++i){const double m=(double(own.body.position[i])-view->sample->sky.shelter.point[i])*.01;meters2+=m*m;}
        result->has_shelter_distance=true;result->shelter_m=unsigned(std::lround(std::sqrt(meters2)));
        // Independent, fresh native source; don't extrapolate across even
        // a quantized position change. It remains a last observed point.
        if(view->contact&&age_ms+view->contact->source_age_ms<500&&view->contact->position==own.body.position)
            result->contact=view->contact->state;
    }
    return result;
}

}
