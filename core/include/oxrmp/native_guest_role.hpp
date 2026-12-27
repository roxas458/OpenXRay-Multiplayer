#pragma once
#include "oxrmp/native_guest_game.hpp"
#include <array>

namespace oxrmp::native_guest_role {
// OV4 is an explicit typed managed-role handshake on an exact pending NPSB
// socket. It is not a stock packet/connection/Ready or a native spawn request.
// A guest request alone conveys no host gameplay authority.
struct Scope {
    bootstrap::Token token;std::uint64_t grant{};std::uint32_t world{},actor_sequence{},game_sequence{};
    native_guest_actor::GameIdentity identity;
};
inline bool valid(const Scope& s){return bootstrap::wire::codec::token_ok(s.token)&&s.grant&&(s.world&1u)&&s.actor_sequence&&s.game_sequence&&
    s.identity.id&&native_guest_actor::valid(s.identity);}
inline bool same_owner(const Scope& a,const Scope& b){return a.token==b.token&&a.grant==b.grant&&a.world==b.world&&a.identity==b.identity;}
inline bool follows(const Scope& a,const Scope& b){return same_owner(a,b)&&b.actor_sequence>=a.actor_sequence&&b.game_sequence>=a.game_sequence;}
inline std::optional<Scope> scope(const native_guest_actor::View& actor,const native_guest_actor::GameView& game){
    using namespace native_guest_actor;
    if(!valid(static_cast<const Observation&>(actor))||!actor.grant||!actor.sequence||!game.sequence||!valid(game.clock)||game.clock.paused||
       !(game_identity(actor)==static_cast<const GameIdentity&>(game))||!(actor.offer==game.offer)||actor.grant!=game.grant||actor.world!=game.world||
       !game.actor_sequence||game.actor_sequence>actor.sequence)return {};
    Scope s{actor.offer,actor.grant,actor.world,actor.sequence,game.sequence,game_identity(actor)};
    return valid(s)?std::optional<Scope>(s):std::nullopt;
}
inline bool matches(const native_guest_actor::View& actor,const native_guest_actor::GameView& game,const Scope& requested){
    const auto current=scope(actor,game);return current&&valid(requested)&&follows(requested,*current);
}
struct Solved{std::uint64_t role{},step{};};
inline bool operator==(const Solved& a,const Solved& b){return a.role==b.role&&a.step==b.step;}
inline bool valid(const Solved& s){return s.role&&s.step;}
enum class Op:std::uint8_t {request=1,grant=2,acknowledge=3,withdraw=4,release=5};
struct Frame {Op op;Scope scope;std::uint32_t sequence{};Solved solved;};
inline bool valid(const Frame& f){
    if(!valid(f.scope))return false;
    switch(f.op){case Op::request:case Op::release:return !f.sequence&&!f.solved.role&&!f.solved.step;
        case Op::grant:case Op::acknowledge:case Op::withdraw:return f.sequence&&valid(f.solved);}
    return false;
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t size=106;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==4;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','V',4,std::uint8_t(f.op)};const auto& s=f.scope;c::put_token(b,s.token);c::put(b,s.grant,8);c::put(b,s.world,4);
    c::put(b,s.actor_sequence,4);c::put(b,s.game_sequence,4);c::put(b,f.sequence,4);c::put(b,s.identity.id,2);
    c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);
    c::put(b,f.solved.role,8);c::put(b,f.solved.step,8);return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n!=size||d[3]<1||d[3]>5)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4)),{}};
    f.scope.identity.id=std::uint16_t(r.get(2));f.scope.identity.native_client=std::uint32_t(r.get(4));f.scope.identity.birth=r.get(8);
    for(auto& x:f.scope.identity.member)x=r.get(8);
    f.solved={r.get(8),r.get(8)};return r.n==0&&valid(f)?std::optional<Frame>(f):std::nullopt;
}
}
// All weak marks must name independently held real local resources. Not a
// remotely verifiable proof: host must independently prove its active role.
struct LocalSource{
    lifetime::Mark scene,actor,game,socket;
    bool alive()const noexcept{
        const std::array<lifetime::Mark,4> marks{{scene,actor,game,socket}};
        for(std::size_t i=0;i<marks.size();++i){if(!marks[i].alive())return false;for(std::size_t j=0;j<i;++j)if(marks[i].same(marks[j]))return false;}
        return true;
    }
    bool same(const LocalSource& s)const noexcept{return alive()&&s.alive()&&scene.same(s.scene)&&actor.same(s.actor)&&game.same(s.game)&&socket.same(s.socket);}
};
class HostSource final {
    friend class HostEvidence;friend class ::oxrmp::native_guest::Registry;
    native_guest_actor::Source native_;lifetime::Mark role_,controller_;
    HostSource(native_guest_actor::Source native,lifetime::Mark role,lifetime::Mark controller):native_(native),role_(role),controller_(controller){}
public:
    bool alive()const noexcept{return native_.distinct(role_)&&native_.distinct(controller_)&&!role_.same(controller_);}
    bool same(const HostSource& s)const noexcept{return alive()&&s.alive()&&native_.same(s.native_)&&role_.same(s.role_)&&controller_.same(s.controller_);}
    bool native(const native_guest_actor::Source& s)const noexcept{return alive()&&native_.same(s);}
    const native_guest_actor::Source& native_source()const noexcept{return native_;}
    bool role_lifetime_matches(const lifetime::Mark& mark)const noexcept{return alive()&&role_.same(mark);}
    lifetime::Mark role_lifetime()const noexcept{return role_;}
    bool overlaps_native_role(const HostSource& s)const noexcept{
        return native_.overlaps_native_owner(s.native_)||role_.same(s.role_)||role_.same(s.controller_)||
            controller_.same(s.role_)||controller_.same(s.controller_);
    }
};
// Only the native Registry can construct this new proof after actual managed
// host actor + independent owner, clock, active controller and genuine stock
// solver step. The pending OV1/2 source alone CANNOT mint an active role.
// Never serialize the evidence or retain/call native callbacks in ENet poll.
class HostEvidence final {
    friend class ::oxrmp::Endpoint;friend class ::oxrmp::native_guest::Registry;
    HostSource source_;observer_control::Lease lease_;personal::Binding member_;Scope owner_;
    std::thread::id thread_;std::function<std::optional<Solved>()> inspect_;
    HostEvidence(HostSource source,const observer_control::Lease& lease,const personal::Binding& member,Scope owner,
        std::function<std::optional<Solved>()> inspect):source_(source),lease_(lease),member_(member),owner_(owner),thread_(std::this_thread::get_id()),inspect_(std::move(inspect)){}
    std::optional<Solved> read()const noexcept{try{
        if(thread_!=std::this_thread::get_id()||!source_.alive()||!lease_.alive()||!valid(owner_)||!(owner_.token==lease_.offer().token)||
           owner_.world!=lease_.world()||owner_.identity.member!=member_.player()||!observer_action::matches(member_,lease_.offer())||!inspect_)return {};
        const auto s=inspect_();return s&&valid(*s)&&source_.alive()&&lease_.alive()?s:std::nullopt;
    }catch(...){return {};}}
};
class Mirror final{
    std::optional<Frame> last_;bool retired_{};
public:
    bool apply(const Scope& current,const Frame& f){
        if(retired_||!valid(f)||!follows(f.scope,current)||(f.op!=Op::grant&&f.op!=Op::withdraw)||
           (last_&&(!follows(last_->scope,f.scope)||f.sequence<=last_->sequence||f.solved.role!=last_->solved.role||f.solved.step<last_->solved.step)))return false;
        last_=f;if(f.op==Op::withdraw)retired_=true;return true;
    }
    void expire(){retired_=true;}
    bool retired()const noexcept{return retired_;}
    std::uint32_t sequence()const noexcept{return last_?last_->sequence:0;}
    std::optional<Frame> view()const{return retired_?std::nullopt:last_;}
};
}
