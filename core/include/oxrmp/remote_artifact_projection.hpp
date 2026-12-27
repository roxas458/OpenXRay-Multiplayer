#pragma once
#include "oxrmp/remote_native_scene.hpp"
#include "oxrmp/native_world_props.hpp"

namespace oxrmp::remote_artifacts {
// AP1, independent typed presentation. Every row is an actual host-visible
// stock artifact, loose outfit or Echo detector mesh and physical palette, never an entity, target, or
// permission to discover/collect a hidden artifact.
namespace nr=native_guest_role;
using Clock=std::chrono::steady_clock;
using Digest=checkpoint_transfer::Digest;
namespace wp=native_world_props;
constexpr std::size_t max_rows=3;
constexpr auto ttl=std::chrono::milliseconds(600);
enum class Op:std::uint8_t {subscribe=1,snapshot};
struct Frame {
    Op op;bootstrap::Token checkpoint;std::uint64_t request{},serial{};
    nr::Frame role;bool complete{};wp::Rows rows;Digest tag{};
};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||f.checkpoint==f.role.scope.token||!f.request||!f.serial||
       !nr::valid(f.role)||f.role.op!=nr::Op::grant)return false;
    if(f.op==Op::subscribe)return !f.complete&&f.rows.empty();
    if(f.op!=Op::snapshot||f.serial>UINT32_MAX||(!f.complete&&!f.rows.empty())||!wp::valid(f.rows,max_rows))return false;
    return std::all_of(f.rows.begin(),f.rows.end(),[](const auto& r){return r.kind==wp::Kind::physical;});
}
inline constexpr unsigned channel(Op op)noexcept{return op==Op::snapshot?checkpoint_transfer::props_channel:checkpoint_transfer::control_channel;}
inline wp::Rows nearest(const wp::Rows& source,const corpse_pose::Position& center){
    auto rows=wp::recipient_rows(source,center);
    if(rows.size()>max_rows){
        std::sort(rows.begin(),rows.end(),[&](const auto& a,const auto& b){
            const auto da=corpse_pose::distance_cm2(center,a.pose.root_cm),db=corpse_pose::distance_cm2(center,b.pose.root_cm);
            return std::tie(da,a.pose.id)<std::tie(db,b.pose.id);
        });
        rows.resize(max_rows);std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.pose.id<b.pose.id;});
    }
    return rows;
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+8+8+nr::wire::size;
constexpr std::size_t limit=checkpoint_transfer::packet_limit;
static_assert(header+32+2+max_rows*(2+corpse_pose::wire::header+corpse_pose::wire::row_header+
    corpse_pose::max_bones*corpse_pose::wire::bone_width)<=limit,"complete bounded artifact palettes fit one packet");
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='A'&&d[1]=='P'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'A','P',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put(b,f.request,8);c::put(b,f.serial,8);
    const auto role=nr::wire::encode(f.role);if(role.size()!=nr::wire::size)return {};b.insert(b.end(),role.begin(),role.end());
    if(f.op==Op::snapshot){
        b.push_back(f.complete?1:0);b.push_back(std::uint8_t(f.rows.size()));
        for(const auto& row:f.rows){
            const auto palette=corpse_pose::wire::encode({f.role.scope.token,f.role.scope.grant,std::uint32_t(f.serial),1,0,row.pose});
            if(palette.empty()||palette.size()>UINT16_MAX)return {};
            c::put(b,palette.size(),2);b.insert(b.end(),palette.begin(),palette.end());
        }
    }
    return b.size()+32<=limit?std::move(b):Bytes{};
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+32||n>limit||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4-32};const auto checkpoint=r.token();const auto request=r.get(8),serial=r.get(8);
    const auto role=nr::wire::decode(r.d,nr::wire::size);if(!role)return {};r.d+=nr::wire::size;r.n-=nr::wire::size;
    Frame f{Op(d[3]),checkpoint,request,serial,*role};
    if(f.op==Op::snapshot){
        if(r.n<2)return {};const auto complete=r.get(1),count=r.get(1);
        if(complete>1||count>max_rows)return {};f.complete=complete!=0;
        for(std::size_t i=0;i<count;++i){
            if(r.n<2)return {};const auto size=r.get(2);if(!size||size>r.n)return {};
            const auto palette=corpse_pose::wire::decode(r.d,size);r.d+=size;r.n-=size;
            if(!palette||!palette->row||!(palette->token==f.role.scope.token)||palette->grant!=f.role.scope.grant||
               palette->sequence!=f.serial||palette->total!=1||palette->index)return {};
            f.rows.push_back({wp::Kind::physical,*palette->row});
        }
    }
    if(r.n)return {};std::copy(d+n-32,d+n,f.tag.begin());
    if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto expected=payload(f);if(expected.size()!=n-32||!std::equal(expected.begin(),expected.end(),d))return {};
    return f;
}
}
class Mirror final{
    std::uint64_t serial_{};std::optional<nr::Frame> last_;wp::View view_;Clock::time_point received_{};
public:
    std::uint64_t sequence()const noexcept{return serial_;}
    bool apply(const Frame& frame,Clock::time_point now){
        if(!valid(frame)||frame.op!=Op::snapshot||frame.serial<=serial_||(last_&&
           (!remote_live_scene::follows_grant(*last_,frame.role)||now<received_)))return false;
        last_=frame.role;serial_=frame.serial;received_=now;view_.reset();
        if(frame.complete)view_=std::make_shared<const wp::Image>(wp::Image{remote_live_scene::scope(frame.role.scope),std::uint32_t(frame.serial),frame.rows});
        return true;
    }
    wp::View fresh(Clock::time_point now,const nr::Frame& current)const{
        return view_&&last_&&remote_live_scene::follows_grant(*last_,current)&&now>=received_&&now-received_<ttl?view_:wp::View{};
    }
};
}
