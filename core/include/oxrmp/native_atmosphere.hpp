#pragma once
#include "oxrmp/native_npc_identity.hpp"
#include "oxrmp/environment.hpp"
#include <cmath>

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
struct Sample {
    EnvironmentState sky;
    // Unknown/incomplete host zone source is NOT a complete empty census.
    std::optional<Zones> zones;
    bool operator==(const Sample& b)const{return sky==b.sky&&zones==b.zones;}
};
inline bool valid(const Sample& s,std::size_t limit=zone_limit){return valid_environment(s.sky)&&(!s.zones||valid_zones(*s.zones,limit));}
// Optional extension on a separate negotiated OV6 operation. Original
// subscribe/snapshot/withdraw bytes stay unchanged. This is native point
// contact with the actual marked host task restrictor, NOT immunity.
enum class ContactState:std::uint8_t {unknown=0,outside=1,inside=2};
struct Contact {ContactState state=ContactState::unknown;std::array<std::int32_t,3> position{};std::uint64_t role{},step{};std::uint16_t source_age_ms{};};
inline bool valid(const Contact& c){return (c.state==ContactState::outside||c.state==ContactState::inside)&&c.role&&c.step&&c.source_age_ms<250&&
    companion_input::valid(companion_input::BodyPose{c.position,0,1});}
enum class Op:std::uint8_t {subscribe=1,snapshot=2,withdraw=3,subscribe_contact=4,contact_snapshot=5,subscribe_latest=6,latest_snapshot=7};
struct Frame {Op op;Scope scope;std::uint32_t sequence{};std::optional<Sample> sample;std::uint16_t source_age_ms{};std::optional<Contact> contact{};};
inline bool valid(const Frame& f){
    if(!native_npc_identity::valid(f.scope))return false;
    if(f.op==Op::subscribe||f.op==Op::subscribe_contact||f.op==Op::subscribe_latest)return !f.sequence&&!f.sample&&!f.source_age_ms&&!f.contact;
    if(f.op==Op::withdraw)return f.sequence&&!f.sample&&!f.source_age_ms&&!f.contact;
    return (f.op==Op::snapshot||f.op==Op::contact_snapshot||f.op==Op::latest_snapshot)&&f.sequence&&f.sample&&f.source_age_ms<1200&&valid(*f.sample)&&
        (!f.contact||((f.op==Op::contact_snapshot||f.op==Op::latest_snapshot)&&f.sample->sky.shelter.phase==ShelterPhase::target&&valid(*f.contact)));
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=88,zone_size=25,limit=header+2+environment_payload_max+2+zone_limit*zone_size+31;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==6;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    const auto& s=f.scope;Bytes b{'O','V',6,std::uint8_t(f.op)};c::put_token(b,s.token);c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);c::put(b,f.sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);c::put(b,f.source_age_ms,2);
    if(f.sample){Bytes e;if(!encode_environment(e,f.sample->sky))return {};c::put(b,e.size(),2);b.insert(b.end(),e.begin(),e.end());
        c::put(b,f.sample->zones?1:0,1);if(f.sample->zones){c::put(b,f.sample->zones->size(),1);for(const auto& z:*f.sample->zones){
            c::put(b,z.section,8);for(auto v:z.cm)c::put(b,std::uint32_t(v),4);c::put(b,z.radius_cm,4);c::put(b,std::uint8_t(z.phase),1);}}}
    if(f.op==Op::contact_snapshot||f.op==Op::latest_snapshot){c::put(b,f.contact?std::uint8_t(f.contact->state):0,1);
        if(f.contact){for(auto x:f.contact->position)c::put(b,std::uint32_t(x),4);c::put(b,f.contact->role,8);c::put(b,f.contact->step,8);c::put(b,f.contact->source_age_ms,2);}}
    return b.size()<=limit?std::move(b):Bytes{};
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit||d[3]<1||d[3]>7)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4)),{}};
    auto& i=f.scope.identity;i.id=std::uint16_t(r.get(2));i.native_client=std::uint32_t(r.get(4));i.birth=r.get(8);for(auto& x:i.member)x=r.get(8);f.source_age_ms=std::uint16_t(r.get(2));
    if(f.op==Op::snapshot||f.op==Op::contact_snapshot||f.op==Op::latest_snapshot){if(r.n<3)return {};const auto size=r.get(2);if(size>=r.n||size<environment_payload_min||size>environment_payload_max)return {};
        Sample s;if(!decode_environment(r.d,std::size_t(size),s.sky))return {};r.d+=size;r.n-=size;
        const auto known=r.get(1);if(known>1)return {};
        if(known){if(!r.n)return {};const auto count=r.get(1);if(count>zone_limit||r.n<count*zone_size||(f.op==Op::snapshot&&r.n!=count*zone_size))return {};Zones rows;
            for(std::size_t k=0;k<count;++k){Zone z;z.section=r.get(8);for(auto& p:z.cm){const auto u=r.get(4);p=std::int32_t(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}z.radius_cm=std::uint32_t(r.get(4));z.phase=Phase(r.get(1));rows.push_back(z);}s.zones=std::move(rows);}
        f.sample=std::move(s);
    }
    if(f.op==Op::contact_snapshot||f.op==Op::latest_snapshot){if(!r.n)return {};const auto state=r.get(1);if(state>2)return {};
        if(state){if(r.n!=30)return {};Contact contact;contact.state=ContactState(state);
            for(auto& p:contact.position){const auto u=r.get(4);p=std::int32_t(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
            contact.role=r.get(8);contact.step=r.get(8);contact.source_age_ms=std::uint16_t(r.get(2));f.contact=contact;}}
    return !r.n&&valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
}
using View=std::shared_ptr<const Frame>;
class Mirror final {
    View view_;std::optional<Scope> scope_;std::uint32_t sequence_{},revision_{};std::uint64_t level_{};bool retired_=false;
public:
    bool apply(const native_guest_actor::View& own,const Frame& f){
        if(retired_||!valid(f)||(f.op==Op::subscribe||f.op==Op::subscribe_contact||f.op==Op::subscribe_latest)||f.sequence<=sequence_||!native_npc_identity::matches(own,f.scope)||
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
struct Presentation {View image;EnvironmentView timing;bool has_shelter_distance=false;unsigned shelter_m=0;ContactState contact=ContactState::unknown;};
inline std::optional<Presentation> presentation(const View& view,std::uint64_t age_ms){
    if(!view||!valid(*view)||!view->sample||age_ms>=ttl_ms||age_ms+view->source_age_ms>=ttl_ms)return {};
    age_ms+=view->source_age_ms;
    const auto& s=view->sample->sky;
    const auto sky=std::uint32_t(age_ms*s.factor_milli/1000),clock=std::uint32_t(age_ms*s.clock_factor_milli/1000);
    return Presentation{view,{(sky+s.sky_ms)%environment_day,(clock+s.clock_ms)%environment_day,s.remaining_ms>sky?s.remaining_ms-sky:0}};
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
