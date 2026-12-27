#pragma once
#include "oxrmp/companion_input_wire.hpp"
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <array>
#include <chrono>
#include <utility>
namespace oxrmp { class Endpoint; }
namespace oxrmp::resident { class PendingResidents; }
namespace oxrmp::observer_control {
// This optional connection capability is distinct from camera-only/NPC-only
// observers, and never negotiates gameplay membership or stock Ready.
constexpr std::uint32_t capability=0x4e505333;
struct Link {bootstrap::Offer offer{};lifetime::Mark socket;std::uint32_t world{};};
struct Links {std::uint32_t world{};std::array<Link,bootstrap::max_guests> members{};std::size_t size{};};
template<class Body>class Book;
class Lease final {
    template<class>friend class Book;
    friend class ::oxrmp::resident::PendingResidents;
    friend class ::oxrmp::Endpoint;
    Link link_;
    lifetime::Mark body_;
    std::uint64_t native_session_;
    Lease(const Link& link,lifetime::Mark body,std::uint64_t native_session)
        :link_(link),body_(std::move(body)),native_session_(native_session){}
public:
    std::uint64_t peer()const noexcept{return link_.offer.token.peer;} // pending ID only, never OX player
    lifetime::Mark body_lifetime()const noexcept{return body_;} // weak actual local lease witness, not a wire identifier
    lifetime::Mark control_lifetime()const noexcept{return link_.socket;} // actual immutable local control link
    std::uint64_t session()const noexcept{return native_session_;}
    std::uint32_t world()const noexcept{return link_.world;}
    const bootstrap::Offer& offer()const noexcept{return link_.offer;}
    bool alive()const noexcept{return native_session_&&native_session_==link_.offer.token.epoch&&(link_.world&1u)&&link_.socket.alive()&&body_.alive()&&
        bootstrap::wire::codec::offer_ok(link_.offer)&&link_.offer.basis==bootstrap::Basis::live_after_save;}
    bool same_lifetime(const Lease& b)const noexcept{return alive()&&b.alive()&&session()==b.session()&&world()==b.world()&&
        link_.socket.same(b.link_.socket)&&body_.same(b.body_)&&bootstrap::same(offer(),b.offer());}
    // May identify a destroyed Book body only for its own inverse. Never
    // use this equality to arm input, publish or dispatch gameplay.
    bool same_retirement_lifetime(const Lease& b)const noexcept{return session()==b.session()&&world()==b.world()&&
        link_.socket.same_retirement_origin(b.link_.socket)&&body_.same_retirement_origin(b.body_)&&bootstrap::same(offer(),b.offer());}
};
struct View {companion_input::BodyPose body;std::int16_t pitch{};std::uint32_t sequence{};std::uint64_t grant_serial{};};
struct Frame {bootstrap::Token token;companion_input::Packet input;std::int16_t pitch{};};
// Disposable host body feedback can overtake its separately ordered permit.
// Keep ONE exact next-window observation (or first window on an unarmed
// verified offer). No body view, grant, input permission or sequence floor
// changes until the independently received actual reliable permit matches.
class FeedbackCrossing final{
    using Clock=std::chrono::steady_clock;
    struct Pending{Frame frame;Clock::time_point at;};
    std::optional<Pending> pending_;
public:
    struct Observation{View view;Clock::time_point at;};
    struct Promotion{std::uint32_t sequence{};std::optional<Observation> observation;};
    bool stage(const bootstrap::Token& bound,const std::optional<companion_input::Permit>& current,bool initial,
        std::uint32_t seen,const Frame& f,Clock::time_point now){
        using namespace companion_input;
        const auto& permit=f.input.permit;
        if(!(f.token==bound)||!bootstrap::wire::codec::token_ok(bound)||f.input.op!=Op::feedback||
           !valid(permit.key)||permit.key.session!=bound.session||!permit.window||!f.input.seq||f.input.seq<=seen||
           !valid(f.input.body)||!(f.input.axes==Move{})||f.pitch<-8900||f.pitch>8900)return false;
        if(current){
            if(!(current->key==permit.key)||current->window==UINT32_MAX||permit.window!=current->window+1)return false;
        }else if(!initial||permit.window!=1)return false;
        if(pending_&&(!(pending_->frame.token==bound)||!(pending_->frame.input.permit==permit)||
           f.input.seq<=pending_->frame.input.seq||now<pending_->at))return false;
        pending_=Pending{f,now};return true;
    }
    std::optional<Promotion> confirm(const bootstrap::Token& bound,const companion_input::Permit& permit,
        std::uint32_t seen,Clock::time_point now){
        using namespace companion_input;
        if(!pending_)return {};
        const auto held=*pending_;pending_.reset();
        if(!(held.frame.token==bound)||!(held.frame.input.permit==permit)||held.frame.input.seq<=seen)return {};
        // An expired confirmed observation is just an ordinal floor. It must
        // never revive a body view or gain a newer local arrival timestamp.
        if(now<held.at||now-held.at>=std::chrono::milliseconds(hold_ms))return Promotion{held.frame.input.seq,{}};
        return Promotion{held.frame.input.seq,Observation{{held.frame.input.body,held.frame.pitch,held.frame.input.seq,permit.key.serial},held.at}};
    }
    void clear()noexcept{pending_.reset();}
    void clear_for(const companion_input::Key& key)noexcept{if(pending_&&pending_->frame.input.permit.key==key)clear();}
};
namespace wire {
namespace c=bootstrap::wire::codec;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='Q'&&d[2]==1&&d[3]==0;}
inline Bytes encode(const Frame& f){
    using namespace companion_input;
    if(!c::token_ok(f.token)||f.input.op==Op::use||
       (f.input.op!=Op::hello&&f.input.permit.key.session!=f.token.session)||
       (f.input.op==Op::feedback?(f.pitch<-8900||f.pitch>8900):f.pitch!=0))return {};
    auto in=companion_input::wire::encode(f.input);if(in.empty())return {};
    Bytes out{'O','Q',1,0};c::put_token(out,f.token);out.insert(out.end(),in.begin(),in.end());
    if(f.input.op==Op::feedback)c::put(out,int(f.pitch)+8900,2);
    return out;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    using namespace companion_input;
    if(!prefix(d,n)||n<40||n>86)return {};
    c::Reader r{d+4,n-4};const auto token=r.token();if(!c::token_ok(token)||r.n<4)return {};
    const bool feedback=r.d[3]==static_cast<unsigned>(Op::feedback);
    if(feedback&&r.n<6)return {};
    const auto len=r.n-(feedback?2:0);auto in=companion_input::wire::decode(r.d,len);
    if(!in||in->op==Op::use||(in->op!=Op::hello&&in->permit.key.session!=token.session))return {};
    std::int16_t pitch=0;
    if(feedback){c::Reader p{r.d+len,2};const auto v=p.get(2);if(v>17800)return {};pitch=static_cast<std::int16_t>(int(v)-8900);}
    return Frame{token,*in,pitch};
}
}
}
