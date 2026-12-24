#pragma once
#include "oxrmp/companion_input_wire.hpp"
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <array>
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
    std::uint64_t session()const noexcept{return native_session_;}
    std::uint32_t world()const noexcept{return link_.world;}
    const bootstrap::Offer& offer()const noexcept{return link_.offer;}
    bool alive()const noexcept{return native_session_&&native_session_==link_.offer.token.epoch&&(link_.world&1u)&&link_.socket.alive()&&body_.alive()&&
        bootstrap::wire::codec::offer_ok(link_.offer)&&link_.offer.basis==bootstrap::Basis::live_after_save;}
    bool same_lifetime(const Lease& b)const noexcept{return alive()&&b.alive()&&session()==b.session()&&world()==b.world()&&
        link_.socket.same(b.link_.socket)&&body_.same(b.body_)&&bootstrap::same(offer(),b.offer());}
};
struct View {companion_input::BodyPose body;std::int16_t pitch{};std::uint32_t sequence{};std::uint64_t grant_serial{};};
struct Frame {bootstrap::Token token;companion_input::Packet input;std::int16_t pitch{};};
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
