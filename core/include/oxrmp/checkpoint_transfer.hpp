#pragma once
#include "oxrmp/checkpoint_digest.hpp"
#include "oxrmp/checkpoint_preflight_timing.hpp"
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include "oxrmp/personal_profile.hpp"
#include "oxrmp/local_lifetime.hpp"
#include "oxrmp/companion_input.hpp"
#include "oxrmp/checkpoint_native_role_wire.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <memory>

namespace oxrmp {class Endpoint;}
namespace oxrmp::checkpoint_transfer {
using Digest=checkpoint_digest::Digest;
using Clock=std::chrono::steady_clock;
// OCPZ: original S_ACTOR native travel writer boundary, exact shared artifact turn-ins and passive outfit/Echo world custody; canonical already-authorized IP returning profile, expanded original host detector and actual host stock mount, independent active guest A-Life availability; exact equipped ordinary supply drop/settlement, real authenticated host guest presentation and original guest-area equipment; optional trusted-network OE2 admission, canonical retail S_ACTOR save and guest body config; signed party faction, equipped repair receipts, full original Zulus continuation and verified automatic introductions; signed checkpoint NPC faction, original endgame starters, equipped stock pickups and spawn vertices; canonical compact OY4 NPC life census, stock party-aware smart terrains and native crossfade semantics; original additional guide destinations, Product 62 shared custody, individual surge shelter and equipped guest transfers; exact provider-specific OV29 repair quotes, original Pilot paid route and authored party occupancy semantics; signed actual observed torso reload phase, stock repair receipts, exact durable guest identity before initial role ACK and original Zulus continuation; signed stock gait, typed contained loot, original three-document turn-in and paid guide; original shared turn-in and free guest guide continuation, verified carrier custody and same-reader cancellation recovery; original finale party conditions, exact scenario-save departure receipts, same-reader listener recovery and expanded original custody; original shared quest inquiries, ordered X8 document custody and exact whole-box guest-to-host gifts; original smart-terrain dialogue, group task callbacks and same-native-item guest gifts; fail closed against older application semantics. Original dynamic universal dialogue and typed host gifts, authenticated concurrent native enrollment and expanded original stock interactions; six independent OD presentation lanes, compact expanded A-Life membership and stale authenticated actions; original terminal member choices without synthetic NPC speech; recover ordered journal and marker reads across legitimate ACK expiry; separate authenticated member and quest marker packet families; negotiate source-driven original quest state and registered NPC contacts, bounded signed journal row runs, tagged Lua contacts and OV17 NPC-first offers, and exact OG6/OY3 native appearance, not the ordinary 3-channel
// session's wire version. ENet's fragmented unreliable sequence is per
// channel; unrelated completed snapshots must not retire each other's partial
// fragments. Wishes and party snapshots only share opposite directions.
constexpr std::uint32_t capability=0x4f43505au;
constexpr unsigned control_channel=0,scene_channel=1,party_channel=2,detail_channel=3,detail_channels=6,
    death_channel=9,props_channel=10,weather_channel=11,channel_count=12;
static_assert(control_channel==0&&scene_channel==control_channel+1&&party_channel==scene_channel+1&&
    detail_channel==party_channel+1&&detail_channels>0&&detail_channel+detail_channels==death_channel&&
    props_channel==death_channel+1&&weather_channel==props_channel+1&&channel_count==weather_channel+1,
    "Every checkpoint presentation family has a distinct channel range");
constexpr std::size_t chunk_bytes=4096,packet_limit=chunk_bytes+128;
constexpr auto idle_timeout=std::chrono::seconds(15);
constexpr std::uint64_t proof_ms=2500;
inline std::uint64_t now_ms()noexcept{return static_cast<std::uint64_t>(
    std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count());}
inline std::uint64_t fingerprint(const void* p,std::size_t n)noexcept{
    const auto* d=static_cast<const std::uint8_t*>(p);std::uint64_t h=14695981039346656037ull;
    for(std::size_t i=0;i<n;++i){h^=d[i];h*=1099511628211ull;}return h;
}
inline bool valid_header(const Bytes& b)noexcept{
    if(!checkpoint_size::valid_image(b.size()))return false;
    auto word=[&](unsigned at){std::uint32_t value=0;for(unsigned n=0;n<4;++n)value|=std::uint32_t(b[at+n])<<(8*n);return value;};
    return word(0)==UINT32_MAX&&word(4)&&word(8)&&word(8)<=512u*1024u*1024u;
}
inline bool offer_ok(const bootstrap::Offer& o){
    // Separate checkpoint-only selection; never an OB snapshot or native
    // actor admission. Checksum is the legacy image receipt, not quest rows.
    return bootstrap::wire::codec::offer_ok(o)&&o.basis==bootstrap::Basis::checkpoint_bound&&
        !o.agents&&!o.quests&&o.checksum==o.base.receipt;
}
inline bool verify_image(const bootstrap::Offer& o,const Bytes& image,const Digest& digest)noexcept{
    return offer_ok(o)&&image.size()==o.base.byte_count&&valid_header(image)&&checkpoint_digest::valid(digest)&&
        fingerprint(image.data(),image.size())==o.base.receipt&&checkpoint_digest::sha256(image.data(),image.size())==digest;
}
struct ClientHello{party_profile::World world;};
inline bool world_matches(const party_profile::World& world,const Profile& target){
    if(!world.valid()||!bootstrap::campaign_profile(target))return false;
    const auto at=target.manifest.rfind(':');
    return at!=std::string::npos&&party_profile::manifest(world,std::string_view(target.manifest).substr(at+1))==target.manifest;
}
struct Selection {bootstrap::Offer offer;Digest digest{},content{};};
inline bool valid(const Selection& s){return offer_ok(s.offer)&&checkpoint_digest::valid(s.digest)&&checkpoint_digest::valid(s.content);}
inline Digest auth_content(const Selection& s)noexcept{
    // One authenticated scope commits BOTH distinct digest domains.
    if(!valid(s))return {};
    constexpr std::uint8_t label[]{'O','X','R','M','P','-','C','P','-','3'};
    checkpoint_digest::Sha256 hash;return hash.update(label,sizeof label)&&hash.update(s.digest.data(),s.digest.size())&&
        hash.update(s.content.data(),s.content.size())?hash.finish():Digest{};
}
inline bool same(const Selection& a,const Selection& b){return bootstrap::same(a.offer,b.offer)&&a.digest==b.digest&&a.content==b.content;}
enum class Phase:std::uint8_t {offline,waiting,selected,authenticated,receiving,verified,complete};
struct Progress{Phase phase=Phase::waiting;std::uint64_t received{},total{};};
struct LiveProof {
    // Weak read leases can be carried to the private disk staging worker;
    // a resumed menu cannot refresh an expired old proof from queued data.
    std::atomic<std::uint64_t> at{};
    bool live()const noexcept{const auto n=now_ms(),v=at.load(std::memory_order_acquire);return v&&n>=v&&n-v<proof_ms;}
};
class Completed final{
    friend class ::oxrmp::Endpoint;
    Selection selected_;personal::Binding member_;std::shared_ptr<const Bytes> image_;
    std::weak_ptr<const LiveProof> proof_;lifetime::Mark link_;
    Completed(Selection selected,personal::Binding member,std::shared_ptr<const Bytes> image,
        const std::shared_ptr<LiveProof>& live,lifetime::Mark link)
        :selected_(std::move(selected)),member_(std::move(member)),image_(std::move(image)),proof_(live),link_(std::move(link)){}
public:
    const bootstrap::Offer& offer()const noexcept{return selected_.offer;}
    const personal::Binding& member()const noexcept{return member_;}
    const Digest& digest()const noexcept{return selected_.digest;}
    const Digest& content_digest()const noexcept{return selected_.content;}
    const std::shared_ptr<const Bytes>& image()const noexcept{return image_;}
    bool live()const noexcept{const auto p=proof_.lock();return link_.alive()&&p&&p->live()&&image_;}
};
// Local owner handoff is a second, separately approved protocol. It does
// not claim a native actor, issue an observer lease, or turn the file copy
// into an installed campaign. The exact weak marks cannot be serialized.
constexpr auto native_request_timeout=std::chrono::seconds(120);
// One authenticated loading reservation per retained checkpoint link. This
// is a fixed local deadline, not a longer ordinary freshness window.
constexpr auto native_load_timeout=std::chrono::seconds(120);
constexpr auto native_load_challenge_timeout=std::chrono::seconds(12);
class LoadReservation final{
    friend class ::oxrmp::Endpoint;
    Selection selected_;personal::Binding member_;std::uint64_t serial_{};
    lifetime::Mark link_,owner_,reservation_;Clock::time_point deadline_{};
    LoadReservation(Selection selected,personal::Binding member,std::uint64_t serial,lifetime::Mark link,
        lifetime::Mark owner,lifetime::Mark reservation,Clock::time_point deadline)
        :selected_(std::move(selected)),member_(std::move(member)),serial_(serial),link_(std::move(link)),
        owner_(std::move(owner)),reservation_(std::move(reservation)),deadline_(deadline){}
public:
    const bootstrap::Offer& offer()const noexcept{return selected_.offer;}
    const personal::Binding& member()const noexcept{return member_;}
    const Digest& digest()const noexcept{return selected_.digest;}
    const Digest& content_digest()const noexcept{return selected_.content;}
    std::uint64_t reservation_serial()const noexcept{return serial_;}
    lifetime::Mark owner_lifetime()const noexcept{return owner_;}
    lifetime::Mark link_lifetime()const noexcept{return link_;}
    bool live()const noexcept{
        const auto now=Clock::now();
        return serial_&&link_.alive()&&owner_.alive()&&reservation_.alive()&&
            now<deadline_&&deadline_-now<=native_load_timeout;
    }
    bool same(const LoadReservation& other)const noexcept{
        return live()&&other.live()&&checkpoint_transfer::same(selected_,other.selected_)&&
            member_.manifest()==other.member_.manifest()&&member_.campaign()==other.member_.campaign()&&member_.player()==other.member_.player()&&
            serial_==other.serial_&&link_.same(other.link_)&&owner_.same(other.owner_)&&reservation_.same(other.reservation_)&&deadline_==other.deadline_;
    }
};
// Pre-role local frontend setup is a second explicitly reserved, bounded
// lifetime. The immutable descriptor is setup evidence ONLY; its old
// ordinary freshness must never authorize a role during or after the hold.
constexpr auto native_context_timeout=std::chrono::seconds(60);
class ContextReservation final{
    friend class ::oxrmp::Endpoint;
    Selection checkpoint_;bootstrap::Offer live_;personal::Binding member_;checkpoint_native_role_wire::Context setup_;
    std::uint64_t serial_{};lifetime::Mark scene_,link_,reservation_;Clock::time_point deadline_{};
    ContextReservation(Selection checkpoint,bootstrap::Offer live,personal::Binding member,checkpoint_native_role_wire::Context setup,
        std::uint64_t serial,lifetime::Mark scene,lifetime::Mark link,lifetime::Mark reservation,Clock::time_point deadline)
        :checkpoint_(std::move(checkpoint)),live_(std::move(live)),member_(std::move(member)),setup_(std::move(setup)),serial_(serial),
        scene_(std::move(scene)),link_(std::move(link)),reservation_(std::move(reservation)),deadline_(deadline){}
public:
    const bootstrap::Offer& offer()const noexcept{return checkpoint_.offer;}
    const bootstrap::Offer& live_offer()const noexcept{return live_;}
    const personal::Binding& member()const noexcept{return member_;}
    native_guest_actor::View actor()const{return checkpoint_native_role_wire::actor(setup_);}
    native_guest_actor::GameView game()const{return checkpoint_native_role_wire::game(setup_);}
    lifetime::Mark scene_lifetime()const noexcept{return scene_;}
    lifetime::Mark link_lifetime()const noexcept{return link_;}
    std::uint64_t reservation_serial()const noexcept{return serial_;}
    bool live()const noexcept{
        const auto now=Clock::now();
        return serial_&&scene_.alive()&&link_.alive()&&reservation_.alive()&&now<deadline_&&deadline_-now<=native_context_timeout;
    }
    bool same(const ContextReservation& other)const noexcept{
        try{return live()&&other.live()&&checkpoint_transfer::same(checkpoint_,other.checkpoint_)&&bootstrap::same(live_,other.live_)&&
            member_.manifest()==other.member_.manifest()&&member_.campaign()==other.member_.campaign()&&member_.player()==other.member_.player()&&
            checkpoint_native_role_wire::encode(setup_)==checkpoint_native_role_wire::encode(other.setup_)&&serial_==other.serial_&&
            scene_.same(other.scene_)&&link_.same(other.link_)&&reservation_.same(other.reservation_)&&deadline_==other.deadline_;
        }catch(...){return false;}
    }
};
// A still-pending real locally prepared guest may receive a one-shot intent
// to retry a NEW authenticated baseline after local host enrollment save.
// This notice is not enrollment, a local disk import proof or a NativeReceipt.
constexpr auto native_late_first_timeout=std::chrono::seconds(10);
class LateFirstNotice final{
    friend class ::oxrmp::Endpoint;
    Selection selected_;personal::Binding member_;checkpoint_native_role_wire::LateFirst notice_;
    lifetime::Mark scene_,link_;Clock::time_point deadline_{};
    LateFirstNotice(Selection selected,personal::Binding member,checkpoint_native_role_wire::LateFirst notice,
        lifetime::Mark scene,lifetime::Mark link,Clock::time_point deadline)
        :selected_(std::move(selected)),member_(std::move(member)),notice_(std::move(notice)),scene_(std::move(scene)),link_(std::move(link)),deadline_(deadline){}
public:
    const bootstrap::Offer& offer()const noexcept{return selected_.offer;}
    const personal::Binding& member()const noexcept{return member_;}
    const Digest& digest()const noexcept{return selected_.digest;}
    const Digest& content_digest()const noexcept{return selected_.content;}
    const native_guest_role::Scope& scope()const noexcept{return notice_.scope;}
    std::uint32_t minimum_generation()const noexcept{return notice_.minimum_generation;}
    std::uint64_t request_serial()const noexcept{return notice_.request;}
    bool live()const noexcept{const auto now=Clock::now();return scene_.alive()&&link_.alive()&&notice_.request&&
        now<deadline_&&deadline_-now<=native_late_first_timeout;}
    bool same(const LateFirstNotice& other)const noexcept{
        try{return live()&&other.live()&&checkpoint_transfer::same(selected_,other.selected_)&&
            observer_action::same(member_,other.member_)&&checkpoint_native_role_wire::late_first_bytes(notice_)==checkpoint_native_role_wire::late_first_bytes(other.notice_)&&
            scene_.same(other.scene_)&&link_.same(other.link_)&&deadline_==other.deadline_;}catch(...){return false;}
    }
};
struct LoadChallenge{std::uint64_t reservation{};Digest nonce{};};
inline Bytes challenge_bytes(const LoadChallenge& c){
    if(!c.reservation||!checkpoint_digest::valid(c.nonce))return {};
    Bytes out;bootstrap::wire::codec::put(out,c.reservation,8);out.insert(out.end(),c.nonce.begin(),c.nonce.end());return out;
}
inline std::optional<LoadChallenge> load_challenge(const Bytes& bytes){
    if(bytes.size()!=40)return {};
    bootstrap::wire::codec::Reader r{bytes.data(),bytes.size()};LoadChallenge c;c.reservation=r.get(8);
    std::copy(r.d,r.d+32,c.nonce.begin());
    return c.reservation&&checkpoint_digest::valid(c.nonce)?std::optional<LoadChallenge>(c):std::nullopt;
}
enum class NativeSide:std::uint8_t{host,guest};
class NativeRequest final{
    friend class ::oxrmp::Endpoint;
    Selection selected_;personal::Binding member_;std::uint64_t serial_{};
    lifetime::Mark link_,pending_,source_,attachment_;Clock::time_point requested_{};
    NativeRequest(Selection selected,personal::Binding member,std::uint64_t serial,lifetime::Mark link,lifetime::Mark pending,
        lifetime::Mark source,lifetime::Mark attachment,Clock::time_point requested)
        :selected_(std::move(selected)),member_(std::move(member)),serial_(serial),link_(std::move(link)),pending_(std::move(pending)),
        source_(std::move(source)),attachment_(std::move(attachment)),requested_(requested){}
public:
    const bootstrap::Offer& offer()const noexcept{return selected_.offer;}
    const personal::Binding& member()const noexcept{return member_;}
    const Digest& digest()const noexcept{return selected_.digest;}
    const Digest& content_digest()const noexcept{return selected_.content;}
    std::uint64_t request_serial()const noexcept{return serial_;}
    lifetime::Mark link_lifetime()const noexcept{return link_;}
    bool live()const noexcept{
        const auto now=Clock::now();
        return serial_&&link_.alive()&&pending_.alive()&&source_.alive()&&attachment_.alive()&&now>=requested_&&now-requested_<native_request_timeout;
    }
};
class NativeReceipt final{
    friend class ::oxrmp::Endpoint;
    NativeSide side_;
    Selection selected_;personal::Binding member_;std::uint64_t serial_{};
    lifetime::Mark link_,owner_,source_,attachment_;
    std::weak_ptr<const LiveProof> proof_;
    NativeReceipt(NativeSide side,Selection selected,personal::Binding member,std::uint64_t serial,
        lifetime::Mark link,lifetime::Mark owner,lifetime::Mark source,lifetime::Mark attachment,const std::shared_ptr<LiveProof>& live)
        :side_(side),selected_(std::move(selected)),member_(std::move(member)),serial_(serial),
        link_(std::move(link)),owner_(std::move(owner)),source_(std::move(source)),attachment_(std::move(attachment)),proof_(live){}
public:
    NativeSide side()const noexcept{return side_;}
    const bootstrap::Offer& offer()const noexcept{return selected_.offer;}
    const personal::Binding& member()const noexcept{return member_;}
    const Digest& digest()const noexcept{return selected_.digest;}
    const Digest& content_digest()const noexcept{return selected_.content;}
    std::uint64_t request_serial()const noexcept{return serial_;}
    lifetime::Mark link_lifetime()const noexcept{return link_;}
    lifetime::Mark owner_lifetime()const noexcept{return owner_;}
    lifetime::Mark install_lifetime()const noexcept{return side_==NativeSide::guest?owner_:lifetime::Mark{};}
    bool live()const noexcept{
        const auto p=proof_.lock();
        return serial_&&link_.alive()&&owner_.alive()&&source_.alive()&&attachment_.alive()&&p&&p->live();
    }
};
// Optional extension after an authenticated complete immutable image. Old
// checkpoint readers remain read-only and simply never send native_request.
// A stationary native pending-body observation, with no control permit,
// input, native object ID or client position. ACK can echo only an already
// issued exact host sample; it is not native installation or a role.
struct PendingFeedback{
    bootstrap::Token live;std::uint64_t request{};std::uint32_t sequence{};
    companion_input::BodyPose body;std::int16_t pitch{};
};
inline bool valid(const PendingFeedback& f){
    return bootstrap::wire::codec::token_ok(f.live)&&f.request&&f.sequence&&companion_input::valid(f.body)&&f.pitch>=-8900&&f.pitch<=8900;
}
inline bool same(const PendingFeedback& a,const PendingFeedback& b){
    return a.live==b.live&&a.request==b.request&&a.sequence==b.sequence&&a.body==b.body&&a.pitch==b.pitch;
}
inline Bytes pending_feedback_bytes(const PendingFeedback& f){
    if(!valid(f))return {};
    namespace c=bootstrap::wire::codec;Bytes b;
    c::put_token(b,f.live);c::put(b,f.request,8);c::put(b,f.sequence,4);
    for(auto x:f.body.position)c::put(b,x+10000000,4);
    c::put(b,int(f.body.yaw)+18000,2);c::put(b,f.body.health,2);c::put(b,int(f.pitch)+8900,2);return b;
}
inline std::optional<PendingFeedback> pending_feedback(const Bytes& b){
    if(b.size()!=62)return {};
    bootstrap::wire::codec::Reader r{b.data(),b.size()};PendingFeedback f{r.token(),r.get(8),std::uint32_t(r.get(4))};
    for(auto& x:f.body.position){const auto value=r.get(4);if(value>20000000)return {};x=std::int32_t(value)-10000000;}
    const auto yaw=r.get(2),hp=r.get(2),pitch=r.get(2);if(yaw>36000||hp>1000||pitch>17800||r.n)return {};
    f.body.yaw=std::int16_t(int(yaw)-18000);f.body.health=std::uint16_t(hp);f.pitch=std::int16_t(int(pitch)-8900);
    return valid(f)?std::optional<PendingFeedback>(f):std::nullopt;
}
enum class Op:std::uint8_t {hello=1,selection,begin,chunk,end,complete,confirmed,pulse,
    native_request,native_approved,native_ack,native_confirmed,native_keepalive,
    load_reserve,load_granted,load_started,load_resume,load_rechecked,load_recheck_ack,
    native_link_offer,native_link_piece,native_link_ack,native_link_confirmed,
    native_pending_feedback,native_pending_feedback_ack,
    native_actor_context,native_role_interest,native_solved_context,native_role_grant,native_role_seen,
    native_context_reserve,native_context_reserved,native_context_started,native_context_resume,native_context_rechecked,native_context_seen,
    native_late_first_notice,native_late_first_ack};
struct Data {Op op;bootstrap::Token token;std::uint64_t serial{},offset{};Bytes bytes;Digest tag{};};
inline bool valid_chunk_size(std::uint64_t offset,std::size_t size)noexcept{
    constexpr auto maximum=checkpoint_size::compressed_max+checkpoint_size::header_bytes;
    return size&&size<=chunk_bytes&&offset<=maximum&&size<=maximum-offset;
}
inline bool valid(const Data& f){
    if(f.op<Op::begin||f.op>Op::native_late_first_ack||!bootstrap::wire::codec::token_ok(f.token)||!f.serial||
       f.offset>checkpoint_size::compressed_max+checkpoint_size::header_bytes)return false;
    if(f.op==Op::load_resume||f.op==Op::load_rechecked||f.op==Op::load_recheck_ack)return bool(load_challenge(f.bytes));
    if(f.op==Op::native_pending_feedback||f.op==Op::native_pending_feedback_ack)return bool(pending_feedback(f.bytes));
    if(f.op==Op::native_actor_context)return bool(checkpoint_native_role_wire::decode(f.bytes));
    if(f.op==Op::native_context_reserve||f.op==Op::native_context_reserved||f.op==Op::native_context_started)
        return bool(checkpoint_native_role_wire::held_scope(f.bytes));
    if(f.op==Op::native_context_resume||f.op==Op::native_context_rechecked||f.op==Op::native_context_seen)
        return bool(checkpoint_native_role_wire::refresh(f.bytes,f.op!=Op::native_context_resume));
    if(f.op==Op::native_late_first_notice||f.op==Op::native_late_first_ack)return bool(checkpoint_native_role_wire::late_first(f.bytes));
    if(f.op==Op::native_solved_context){
        const auto row=native_solved_body::wire::decode(f.bytes.data(),f.bytes.size());
        return row&&row->op==native_solved_body::Op::snapshot&&native_solved_body::wire::encode(*row)==f.bytes;
    }
    if(f.op==Op::native_role_interest||f.op==Op::native_role_grant||f.op==Op::native_role_seen){
        const auto row=native_guest_role::wire::decode(f.bytes.data(),f.bytes.size());
        const auto expected=f.op==Op::native_role_interest?native_guest_role::Op::request:
            f.op==Op::native_role_grant?native_guest_role::Op::grant:native_guest_role::Op::acknowledge;
        return row&&row->op==expected&&native_guest_role::wire::encode(*row)==f.bytes;
    }
    if(f.op>=Op::native_link_offer&&f.op<=Op::native_link_confirmed){
        if(f.bytes.empty()||f.bytes.size()>chunk_bytes)return false;
        const auto typed=bootstrap::wire::unpack(f.bytes.data(),f.bytes.size());if(!typed)return false;
        if(f.op==Op::native_link_piece)return std::holds_alternative<bootstrap::Piece>(*typed);
        if(f.op==Op::native_link_ack){
            const auto* ack=std::get_if<bootstrap::Ack>(&*typed);
            return ack&&ack->offer.basis==bootstrap::Basis::live_after_save&&ack->checksum==ack->offer.checksum;
        }
        const auto* offer=std::get_if<bootstrap::Offer>(&*typed);
        return offer&&offer->basis==bootstrap::Basis::live_after_save;
    }
    return f.op==Op::chunk?valid_chunk_size(f.offset,f.bytes.size()):f.bytes.empty();
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t signed_header=4+32+8+8+2;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='T'&&d[2]==1;}
inline Bytes hello(const ClientHello& h){
    if(!h.world.valid())return {};
    Bytes out{'O','T',1,std::uint8_t(Op::hello)};c::put(out,wire_version,4);
    for(const auto& id:{h.world.spawn,h.world.graph})for(auto v:id)c::put(out,v,8);
    return out;
}
inline std::optional<ClientHello> hello(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||d[3]!=std::uint8_t(Op::hello)||n!=40)return {};
    c::Reader r{d+4,n-4};if(r.get(4)!=wire_version)return {};
    ClientHello h;for(auto id:{&h.world.spawn,&h.world.graph})for(auto& v:*id)v=r.get(8);
    return h.world.valid()&&!r.n?std::optional<ClientHello>(h):std::nullopt;
}
inline Bytes selection(const Selection& s){
    if(!valid(s))return {};
    const auto encoded=bootstrap::wire::pack(s.offer);if(encoded.empty()||encoded.size()>bootstrap::wire::limit)return {};
    Bytes out{'O','T',1,std::uint8_t(Op::selection)};out.insert(out.end(),s.digest.begin(),s.digest.end());
    out.insert(out.end(),s.content.begin(),s.content.end());out.insert(out.end(),encoded.begin(),encoded.end());return out;
}
inline std::optional<Selection> selection(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||d[3]!=std::uint8_t(Op::selection)||n<=68||n>68+bootstrap::wire::limit)return {};
    Selection s;std::copy(d+4,d+36,s.digest.begin());std::copy(d+36,d+68,s.content.begin());
    const auto f=bootstrap::wire::unpack(d+68,n-68);if(!f)return {};
    const auto* o=std::get_if<bootstrap::Offer>(&*f);if(!o)return {};s.offer=*o;
    return valid(s)?std::optional<Selection>(std::move(s)):std::nullopt;
}
// Authentication covers the entire canonical fixed header, offset, length
// and actual bytes. The tag is appended only after a local Grant signs.
inline Bytes signed_prefix(Op op,const bootstrap::Token& token,std::uint64_t serial,std::uint64_t offset,std::size_t size){
    Bytes out;out.reserve(signed_header+size+Digest{}.size());
    out.insert(out.end(),{'O','T',1,std::uint8_t(op)});c::put_token(out,token);
    c::put(out,serial,8);c::put(out,offset,8);c::put(out,size,2);return out;
}
inline Bytes payload(const Data& f){
    if(!valid(f))return {};
    auto out=signed_prefix(f.op,f.token,f.serial,f.offset,f.bytes.size());
    out.insert(out.end(),f.bytes.begin(),f.bytes.end());return out;
}
// The selected host image is immutable for the duration of this call. Copy
// directly into the canonical buffer; there is no intermediate owning piece.
inline Bytes chunk_payload(const bootstrap::Token& token,std::uint64_t serial,std::uint64_t offset,
        const std::uint8_t* first,std::size_t size){
    if(!first||!c::token_ok(token)||!serial||!valid_chunk_size(offset,size))return {};
    auto out=signed_prefix(Op::chunk,token,serial,offset,size);
    out.insert(out.end(),first,first+size);return out;
}
inline bool append_tag(Bytes& out,const Digest& tag){
    if(out.size()<signed_header||out.size()>packet_limit-tag.size()||!checkpoint_digest::valid(tag))return false;
    out.insert(out.end(),tag.begin(),tag.end());return true;
}
inline Bytes encode(const Data& f){auto out=payload(f);if(!append_tag(out,f.tag))return {};return out;}
// A synchronous view into the caller's packet. No member may outlive that
// packet. OT1 uses fixed-width little-endian fields and no header padding.
struct ChunkView{
    bootstrap::Token token;std::uint64_t serial{},offset{};const std::uint8_t* bytes{};
    std::size_t size{};Digest tag{};
};
inline std::optional<ChunkView> chunk_view(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<signed_header+Digest{}.size()||n>packet_limit||d[3]!=std::uint8_t(Op::chunk))return {};
    c::Reader r{d+4,n-4};ChunkView f{r.token(),r.get(8),r.get(8)};
    const auto size=static_cast<std::size_t>(r.get(2));
    if(r.n!=size+f.tag.size()||!c::token_ok(f.token)||!f.serial||!valid_chunk_size(f.offset,size))return {};
    f.bytes=r.d;f.size=size;std::copy(r.d+size,d+n,f.tag.begin());
    return checkpoint_digest::valid(f.tag)?std::optional<ChunkView>(f):std::nullopt;
}
inline std::optional<Data> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<signed_header+32||n>packet_limit||d[3]<std::uint8_t(Op::begin)||d[3]>std::uint8_t(Op::native_late_first_ack))return {};
    if(d[3]==std::uint8_t(Op::chunk)){
        const auto v=chunk_view(d,n);if(!v)return {};
        return Data{Op::chunk,v->token,v->serial,v->offset,Bytes(v->bytes,v->bytes+v->size),v->tag};
    }
    c::Reader r{d+4,n-4};Data f{Op(d[3]),r.token(),r.get(8),r.get(8)};
    const auto size=r.get(2);if(size>chunk_bytes||r.n!=size+32)return {};
    f.bytes.assign(r.d,r.d+size);std::copy(r.d+size,r.d+size+32,f.tag.begin());
    return valid(f)&&checkpoint_digest::valid(f.tag)?std::optional<Data>(std::move(f)):std::nullopt;
}
}
}
