#pragma once
#include "oxrmp/observer_action.hpp"
#include "oxrmp/native_guest_clock.hpp"
#include <functional>
#include <thread>

namespace oxrmp::native_guest {class Registry;}
namespace oxrmp::native_guest_actor {
// NPSC: revised managed local admission for OV17 NPC-first dialogues.
// NPSB described the prior OV7 lane. NPSA remains the independent
// movement-only visual overlay and cannot acquire a native managed role.
constexpr std::uint32_t previous_capability=0x4e505342;
constexpr std::uint32_t capability=0x4e505343;
struct Observation{
    std::uint16_t id{};std::uint32_t native_client{};companion_input::BodyPose body;std::int16_t pitch{};
    std::uint64_t birth{};bootstrap::Token offer;personal::Guid member{};
    std::uint32_t world{};
};
inline bool valid(const Observation& r){
    return r.id!=UINT16_MAX&&r.native_client&&r.birth&&bootstrap::wire::codec::token_ok(r.offer)&&
        r.member!=personal::Guid{}&&(r.world&1u)&&companion_input::valid(r.body)&&r.pitch>=-8900&&r.pitch<=8900;
}
inline bool same_identity(const Observation& a,const Observation& b){
    return a.id==b.id&&a.native_client==b.native_client&&a.birth==b.birth&&a.offer==b.offer&&a.member==b.member&&a.world==b.world;
}
// Only weak native lifetime evidence is retained by the transport. No cached
// engine pointer or callback is ever invoked while polling ENet.
class Source final {
    friend class Evidence;
    friend class ::oxrmp::Endpoint;
    friend class ::oxrmp::native_guest::Registry;
    lifetime::Mark registry_,actor_,client_;
    Source(lifetime::Mark r,lifetime::Mark a,lifetime::Mark c):registry_(r),actor_(a),client_(c){}
public:
    bool alive()const noexcept{return registry_.alive()&&actor_.alive()&&client_.alive();}
    bool same(const Source& b)const noexcept{return registry_.same(b.registry_)&&actor_.same(b.actor_)&&client_.same(b.client_);}
    // One registry may legitimately own several native bodies. Actor and
    // private client incarnations, however, cannot be shared across leases.
    bool overlaps_native_owner(const Source& b)const noexcept{
        return actor_.same(b.actor_)||actor_.same(b.client_)||client_.same(b.actor_)||client_.same(b.client_);
    }
    bool distinct(const lifetime::Mark& mark)const noexcept{return alive()&&mark.alive()&&!registry_.same(mark)&&!actor_.same(mark)&&!client_.same(mark);}
};
// An opaque local observation source, constructed only by the actual native
// stock Registry after resolving its native owner and CSE. The owner calls
// publish synchronously, and we re-read it before queuing the view. This is
// not an acknowledgement from the guest. Never serialize Evidence itself.
class Evidence final{
    friend class ::oxrmp::Endpoint;
    friend class ::oxrmp::native_guest::Registry;
    Source source_;
    observer_control::Lease lease_;
    personal::Binding member_;
    Observation identity_;
    std::thread::id thread_;
    std::function<std::optional<Observation>()> read_;
    std::function<std::optional<GameClock>()> clock_;
    Evidence(Source source,const observer_control::Lease& lease,const personal::Binding& member,Observation initial,
             std::function<std::optional<Observation>()> read,std::function<std::optional<GameClock>()> clock={})
        :source_(source),lease_(lease),member_(member),identity_(std::move(initial)),thread_(std::this_thread::get_id()),read_(std::move(read)),clock_(std::move(clock)){}
    std::optional<Observation> inspect()const noexcept{
        try{
            if(thread_!=std::this_thread::get_id()||!source_.alive()||!lease_.alive()||!read_||!observer_action::matches(member_,lease_.offer()))return {};
            auto r=read_();
            if(!r||!source_.alive()||!lease_.alive()||!valid(*r)||!same_identity(identity_,*r)||
               !(r->offer==lease_.offer().token)||r->member!=member_.player()||r->world!=lease_.world())return {};
            return r;
        }catch(...){return {};}
    }
    std::optional<GameClock> inspect_clock()const noexcept{
        try{
            if(!clock_||!inspect())return {};
            const auto clock=clock_();
            // Clock source may hit a native teardown boundary. The actor and
            // independent owner identity must still resolve after that read.
            if(!clock||!valid(*clock)||!inspect())return {};
            return clock;
        }catch(...){return {};}
    }
};
struct Frame {bootstrap::Token token;std::uint64_t grant{};std::uint32_t world{},sequence{};std::optional<Observation> row;};
struct View:Observation {std::uint64_t grant{};std::uint32_t sequence{};};
inline bool valid(const Frame& f){
    return bootstrap::wire::codec::token_ok(f.token)&&f.grant&&(f.world&1u)&&f.sequence&&
        (!f.row||(valid(*f.row)&&f.row->offer==f.token&&f.row->world==f.world));
}
// OV1 is one closed, bounded host-to-own-viewer descriptor or withdrawal.
// No section/asset path, arbitrary stock payload, Ready or response exists.
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=52,row_size=48;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=2&&d[0]=='O'&&d[1]=='V';}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','V',1,std::uint8_t(f.row?1:2)};c::put_token(b,f.token);c::put(b,f.grant,8);c::put(b,f.world,4);c::put(b,f.sequence,4);
    if(auto r=f.row){
        c::put(b,r->id,2);c::put(b,r->native_client,4);c::put(b,r->birth,8);
        for(auto g:r->member)c::put(b,g,8);
        for(auto v:r->body.position)c::put(b,static_cast<std::uint32_t>(v),4);
        c::put(b,static_cast<std::uint16_t>(r->body.yaw),2);c::put(b,static_cast<std::uint16_t>(r->pitch),2);c::put(b,r->body.health,2);
    }
    return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||d[2]!=1||(d[3]!=1&&d[3]!=2)||n!=(d[3]==1?header+row_size:header))return {};
    c::Reader r{d+4,n-4};
    Frame f{r.token(),r.get(8),static_cast<std::uint32_t>(r.get(4)),static_cast<std::uint32_t>(r.get(4)),{}};
    if(d[3]==1){
        Observation o;o.offer=f.token;o.world=f.world;o.id=static_cast<std::uint16_t>(r.get(2));
        o.native_client=static_cast<std::uint32_t>(r.get(4));o.birth=r.get(8);for(auto& x:o.member)x=r.get(8);
        for(auto& x:o.body.position){const auto u=r.get(4);x=static_cast<std::int32_t>(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-4294967296LL);}
        auto signed16=[&](){const auto u=r.get(2);return static_cast<std::int16_t>(u<=INT16_MAX?int(u):int(u)-65536);};
        o.body.yaw=signed16();o.pitch=signed16();o.body.health=static_cast<std::uint16_t>(r.get(2));f.row=o;
    }
    return valid(f)?std::optional<Frame>(f):std::nullopt;
}
}
class Mirror final{
    std::optional<Frame> image_;
    std::uint32_t sequence_=0;bool retired_=false;
    bootstrap::Token token_{};std::uint64_t grant_{};std::uint32_t world_{};personal::Guid member_{};
public:
    bool apply(const bootstrap::Token& bound,std::uint64_t grant,std::uint32_t world,personal::Guid member,const Frame& f){
        if(!valid(f)||!(f.token==bound)||!grant||f.grant!=grant||f.world!=world||member==personal::Guid{}||f.sequence<=sequence_||
           (sequence_&&(!(bound==token_)||grant!=grant_||world!=world_||member!=member_))||
           (f.row&&(retired_||f.row->member!=member||(image_&&image_->row&&!same_identity(*image_->row,*f.row)))))return false;
        token_=bound;grant_=grant;world_=world;member_=member;sequence_=f.sequence;
        if(!f.row){retired_=true;image_.reset();}
        else image_=f;
        return true;
    }
    void expire(){if(sequence_){retired_=true;image_.reset();}}
    bool retired()const noexcept{return retired_;}
    std::uint32_t sequence()const noexcept{return sequence_;}
    const std::optional<Frame>& view()const noexcept{return image_;}
};
}
