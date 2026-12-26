#pragma once
#include "oxrmp/party_profile.hpp"
#include "oxrmp/checkpoint_size.hpp"
#include "oxrmp/protocol.hpp"
#include <bitset>
#include <map>
#include <optional>
#include <variant>

// Portable admission coordinator; the live loopback preflight only READS the
// snapshot and cannot admit a native actor. One host instance
// per live transport session; peers must be taken from transport, not payloads.
// There is no save stream, path, spawn, inventory or script action in this API.
namespace oxrmp::bootstrap {
constexpr unsigned max_guests=7; // legacy read-only/observer transport capacity
// CoP Shared Campaign targets host + three real managed guests. Pending
// native sockets consume a slot until disconnect, not merely after pairing.
constexpr unsigned max_managed_guests=3;
static_assert(max_managed_guests<=max_guests);
constexpr std::uint64_t pending_ms=60000;
constexpr std::uint64_t observed_grace_ms=2500;
// A handshake has a hard deadline; it is not the lifetime of an already
// running CoP participant. Only a strictly newer, actually acknowledged
// native role receipt may retain this socket past preflight. It grants no
// install/action permission and cannot revive an expired ticket.
class ObservationLifetime {
    std::uint64_t grant_{},last_{};
    std::uint32_t sequence_{};
public:
    bool open(std::uint64_t start,std::uint64_t now)const noexcept{
        return now>=start&&(!sequence_||now>=last_)&&
            (now-start<pending_ms||(sequence_&&now-last_<observed_grace_ms));
    }
    bool acknowledge(std::uint64_t start,std::uint64_t now,std::uint64_t grant,std::uint32_t sequence)noexcept{
        if(!open(start,now)||!grant||!sequence||grant<grant_||(grant==grant_&&sequence<=sequence_)||
           (sequence_&&grant!=grant_&&now-start>=pending_ms))return false;
        grant_=grant;sequence_=sequence;last_=now;return true;
    }
};
struct BaselineId {
    // Epoch is from the live HOST, not a local guest connection counter. Receipt
    // and size identify the verified host checkpoint, not a guest's personal save.
    std::uint64_t epoch{},level{},receipt{},byte_count{};
    std::uint32_t generation{};
};
inline bool operator==(const BaselineId& a,const BaselineId& b) noexcept {
    return std::tie(a.epoch,a.level,a.receipt,a.byte_count,a.generation)==
           std::tie(b.epoch,b.level,b.receipt,b.byte_count,b.generation);
}
inline bool newer(const BaselineId& a,const BaselineId& b) noexcept {
    return std::tie(a.epoch,a.generation)>std::tie(b.epoch,b.generation);
}
inline bool campaign_profile(const Profile& p){
    return party_profile::is_campaign(p)&&party_profile::label_ok(std::string_view(p.adapter).substr(11));
}
inline bool compatible_world(const Profile& a,const Profile& b){
    return campaign_profile(a)&&campaign_profile(b)&&a.manifest==b.manifest;
}
inline bool valid_base(const Profile& p,const BaselineId& b){
    return campaign_profile(p)&&b.epoch&&b.receipt&&checkpoint_size::valid_image(b.byte_count)&&b.generation&&b.level&&b.level==campaign_level_id(p.adapter);
}
struct Snapshot {
    EnvironmentState sky;
    std::vector<AgentState> agents;
    std::vector<QuestState> quests;
};
using Row=std::variant<EnvironmentState,AgentState,QuestState>;
struct Token {
    std::uint64_t session{},epoch{},peer{},serial{};
};
inline bool operator==(const Token& a,const Token& b) noexcept {
    return std::tie(a.session,a.epoch,a.peer,a.serial)==std::tie(b.session,b.epoch,b.peer,b.serial);
}
// Exact native save bytes and the latest observed gameplay rows do NOT
// establish that the rows belonged to that save tick. Preserve this
// distinction across wire, host acknowledgement, and guest installation.
enum class Basis:std::uint8_t { checkpoint_bound=1,live_after_save=2 };
inline bool valid(Basis b){return b==Basis::checkpoint_bound||b==Basis::live_after_save;}
struct Offer {
    Token token;
    Profile target;
    BaselineId base;
    std::uint16_t agents{},quests{};
    std::uint64_t checksum{};
    party_profile::Guid campaign{}; // installed local campaign, not a peer slot or transport nonce
    Basis basis=Basis::checkpoint_bound;
    std::size_t count()const {return std::size_t(1)+agents+quests;}
};
inline bool same(const Offer& a,const Offer& b){
    return a.token==b.token && a.base==b.base && a.basis==b.basis && a.campaign==b.campaign && a.agents==b.agents && a.quests==b.quests && a.checksum==b.checksum &&
        std::tie(a.target.game,a.target.protocol,a.target.adapter,a.target.manifest)==
        std::tie(b.target.game,b.target.protocol,b.target.adapter,b.target.manifest);
}
struct Piece {Token token;std::uint16_t index{};Row row;};
struct Ack {Offer offer;std::uint64_t checksum{};};
struct Admit {Token token;};
namespace detail {
inline bool valid(const Snapshot& s,std::uint64_t level){
    if(s.agents.size()>max_campaign_agents||s.quests.size()>max_campaign_quests||s.sky.level!=level||!valid_environment(s.sky))return false;
    std::bitset<max_campaign_agents> used;std::uint64_t last=0;
    for(const auto& row:s.agents){
        if(!valid_agent(row)||row.level!=level||row.id<=last||used.test(campaign_agent_slot(row.id)))return false;
        used.set(campaign_agent_slot(row.id));last=row.id;
    }
    last=0;
    for(const auto& row:s.quests){if(!valid_quest(row)||row.id<=last)return false;last=row.id;}
    return true;
}
inline Row row_at(const Snapshot& s,std::size_t i){
    if(!i)return s.sky;
    if(--i<s.agents.size())return s.agents[i];
    return s.quests[i-s.agents.size()];
}
// Consistency check only, not authentication. Encode the actual typed rows using
// the game's canonical field codec. Delimit each packet with its exact length.
inline std::uint64_t checksum(const Snapshot& s){
    std::uint64_t h=14695981039346656037ull;
    const auto feed=[&](std::uint8_t v){h^=v;h*=1099511628211ull;};
    const auto hash=[&](const Message& m){auto bytes=encode(m);if(bytes.empty()||bytes.size()>max_packet)return false;
        feed(static_cast<std::uint8_t>(bytes.size()));feed(static_cast<std::uint8_t>(bytes.size()>>8));
        for(auto b:bytes)feed(b);
        return true;
    };
    Message env{Kind::environment,1};env.environment=s.sky;if(!hash(env))return 0;
    Message agents{Kind::agent_batch,1};
    for(const auto& a:s.agents){agents.agents={a};if(!hash(agents))return 0;}
    Message quests{Kind::quest_batch,1};
    for(const auto& q:s.quests){quests.quests={q};if(!hash(quests))return 0;}
    return h?h:1;
}
}

// Fence BEFORE any destructive save/load, travel or authority replacement.
// A new immutable coherent baseline is published explicitly. No slot survives it;
// never reuse a session nonce across host process/session restarts.
class Host {
    struct Slot {Offer offer;std::uint64_t start{};std::size_t sent{};bool ready{};ObservationLifetime observation{};};
    std::uint64_t session_,serial_{},checksum_{};
    Profile target_{};
    party_profile::Guid campaign_{};
    Basis basis_=Basis::checkpoint_bound;
    BaselineId last_{};
    std::optional<Snapshot> snapshot_;
    std::map<std::uint64_t,Slot> slots_;
public:
    explicit Host(std::uint64_t session):session_(session){}
    void fence(){snapshot_.reset();slots_.clear();}
    bool publish(const Profile& target,const BaselineId& base,const Snapshot& snap,const party_profile::Guid& campaign,Basis basis){
        if(!valid(basis)||!session_||campaign==party_profile::Guid{}||(campaign_!=party_profile::Guid{}&&campaign_!=campaign)||!valid_base(target,base)||!newer(base,last_)||!detail::valid(snap,base.level))return false;
        const auto sum=detail::checksum(snap);if(!sum)return false;
        fence();basis_=basis;campaign_=campaign;target_=target;last_=base;snapshot_=snap;checksum_=sum;return true;
    }
    void expire(std::uint64_t now){
        for(auto it=slots_.begin();it!=slots_.end();){
            const auto& s=it->second;
            if(!s.ready&&!s.observation.open(s.start,now))it=slots_.erase(it);else ++it;
        }
    }
    std::optional<Offer> offer(std::uint64_t peer,const Profile& installed,std::uint64_t now){
        expire(now);
        if(peer<2||!snapshot_||!compatible_world(target_,installed))return {};
        const auto old=slots_.find(peer);if(old!=slots_.end())return old->second.offer;
        if(slots_.size()>=max_guests||serial_==UINT64_MAX)return {};
        Offer o{{session_,last_.epoch,peer,++serial_},target_,last_,static_cast<std::uint16_t>(snapshot_->agents.size()),
            static_cast<std::uint16_t>(snapshot_->quests.size()),checksum_,campaign_,basis_};
        slots_.emplace(peer,Slot{o,now,0,false});return o;
    }
    // Reliable ordered transport takes one typed piece at a time. If enqueue
    // fails, cancel the pending slot and retry with a new ticket, never skip.
    std::optional<Piece> next(std::uint64_t peer){
        auto it=slots_.find(peer);if(it==slots_.end()||!snapshot_)return {};
        auto& s=it->second;if(s.sent>=s.offer.count())return {};
        auto i=s.sent++;return Piece{s.offer.token,static_cast<std::uint16_t>(i),detail::row_at(*snapshot_,i)};
    }
    std::optional<Admit> accept(std::uint64_t peer,const Ack& ack,std::uint64_t now){
        expire(now);auto it=slots_.find(peer);if(it==slots_.end())return {};
        auto& s=it->second;
        if(s.offer.basis!=Basis::checkpoint_bound||s.sent!=s.offer.count()||!same(s.offer,ack.offer)||ack.checksum!=s.offer.checksum)return {};
        s.ready=true;return Admit{s.offer.token};
    }
    // Queue completion is not an install receipt. A pending observation may
    // only request its own fully emitted immutable baseline.
    bool emitted(const Token& token)const{auto it=slots_.find(token.peer);return it!=slots_.end()&&
        it->second.offer.token==token&&it->second.sent==it->second.offer.count();}
    // Transport retention only. Live-after-save observations never produce
    // checkpoint installation receipts or change Slot::ready. Use the actual
    // connection start as well as the (potentially later) offer start.
    bool keep_managed_observation(const Token& token,std::uint64_t connected,std::uint64_t grant,std::uint32_t sequence,std::uint64_t now){
        auto it=slots_.find(token.peer);
        if(it==slots_.end()||it->second.offer.basis!=Basis::live_after_save||!emitted(token)||connected>it->second.start)return false;
        return it->second.observation.acknowledge(connected,now,grant,sequence);
    }
    bool managed_observation_open(const Token& token,std::uint64_t connected,std::uint64_t now)const{
        auto it=slots_.find(token.peer);
        return it!=slots_.end()&&it->second.offer.basis==Basis::live_after_save&&emitted(token)&&
            connected<=it->second.start&&it->second.observation.open(connected,now);
    }
    bool ready(std::uint64_t peer)const{auto it=slots_.find(peer);return it!=slots_.end()&&it->second.ready;}
    void leave(std::uint64_t peer){slots_.erase(peer);}
};

class Guest {
    std::uint64_t session_,peer_,serial_{};
    BaselineId last_{},invalidated_{};
    std::optional<Offer> plan_;
    Snapshot pending_;
    std::size_t received_{};
    bool installed_{},ready_{},complete_{};
    void clear(){plan_.reset();pending_={};received_=0;installed_=ready_=complete_=false;}
public:
    Guest(std::uint64_t transport_session,std::uint64_t assigned_peer):session_(transport_session),peer_(assigned_peer){}
    // Drop any private staging on destructive transition/disconnect. Keep the
    // serial AND invalidated baseline, including an unseen higher retry ticket.
    void fence(){if(newer(last_,invalidated_))invalidated_=last_;clear();}
    bool begin(const Offer& o,const Profile& local){
        if(!valid(o.basis)||!session_||peer_<2||o.token.session!=session_||o.token.peer!=peer_||!o.token.serial||
           o.token.epoch!=o.base.epoch||!valid_base(o.target,o.base)||!compatible_world(o.target,local)||
           o.campaign==party_profile::Guid{}||o.agents>max_campaign_agents||o.quests>max_campaign_quests||!o.checksum)return false;
        if(plan_&&same(*plan_,o))return true;
        if(o.token.serial<=serial_||!newer(o.base,invalidated_)||(!(o.base==last_)&&!newer(o.base,last_)))return false;
        clear();plan_=o;last_=o.base;serial_=o.token.serial;return true;
    }
    bool receive(const Piece& p){
        if(!plan_||!(p.token==plan_->token)||p.index!=received_||received_>=plan_->count())return false;
        if(!received_){
            auto e=std::get_if<EnvironmentState>(&p.row);if(!e||!valid_environment(*e)||e->level!=plan_->base.level)return false;
            pending_.sky=*e;
        }else if(received_<=plan_->agents){
            auto a=std::get_if<AgentState>(&p.row);if(!a||!valid_agent(*a)||a->level!=plan_->base.level||
                (!pending_.agents.empty()&&pending_.agents.back().id>=a->id))return false;
            pending_.agents.push_back(*a);
        }else{
            auto q=std::get_if<QuestState>(&p.row);if(!q||!valid_quest(*q)||(!pending_.quests.empty()&&pending_.quests.back().id>=q->id))return false;
            pending_.quests.push_back(*q);
        }
        ++received_;
        if(received_==plan_->count())complete_=detail::valid(pending_,plan_->base.level)&&detail::checksum(pending_)==plan_->checksum;
        return true;
    }
    bool complete()const{return complete_;} // integrity checked, NOT a native install
    // Only the trusted native adapter may supply the independently verified
    // local target context and install callback. A positive return means the
    // complete typed snapshot is staged/applied atomically. No receipt is
    // issued on false. The caller must fence before changing that native world.
    template<class Apply> std::optional<Ack> install(const Profile& loaded,const BaselineId& verified,Apply&& apply){
        if(!plan_||plan_->basis!=Basis::checkpoint_bound||received_!=plan_->count()||!(verified==plan_->base)||!compatible_world(plan_->target,loaded)||
           plan_->target.adapter!=loaded.adapter)return {};
        if(!installed_){
            if(!complete_||
               !apply(static_cast<const Snapshot&>(pending_)))return {};
            installed_=true;
        }
        return Ack{*plan_,plan_->checksum};
    }
    bool confirm(const Admit& result){
        if(!plan_||!installed_||!(result.token==plan_->token))return false;
        ready_=true;return true;
    }
    bool ready()const{return ready_;}
};
}
