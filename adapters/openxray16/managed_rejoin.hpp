#pragma once
#include "dropin_member_binding.hpp"
#include "oxrmp/native_guest_role.hpp"
#include "pending_inventory_activation.hpp"

// Local same-PC retry after the exact acknowledged native guest has retired.
// This contains no transport connection, game loader, save writer or Ready.
namespace oxrmp::managed_rejoin {
constexpr std::uint64_t timeout_ms=90000,retry_ms=2000;
constexpr unsigned max_attempts=15;
struct Origin {
    dropin_local::Manifest previous;
    bootstrap::Token socket;
    personal::Binding member;
    std::filesystem::path transfer;
    std::uint16_t port{};
    std::uint64_t checksum{};
    bootstrap::Basis basis=bootstrap::Basis::checkpoint_bound;
};
inline bool stock_map(std::string_view adapter)noexcept{
    return adapter=="openxray16:zaton"||adapter=="openxray16:jupiter"||adapter=="openxray16:pripyat";
}
inline bool same(const personal::Binding& a,const personal::Binding& b)noexcept{
    return a.manifest()==b.manifest()&&a.campaign()==b.campaign()&&a.player()==b.player();
}
inline std::optional<Origin> origin(const bootstrap::Offer& verified,party_profile::World world,
    const personal::Binding& member,const std::filesystem::path& transfer,std::uint16_t port,
    const native_guest_role::Frame& installed){
    const auto m=dropin_local::describe(verified.target,world,verified.campaign,verified.base);
    if(!m||!stock_map(m->target.adapter)||!port||!transfer.is_absolute()||transfer.filename()!="transfer"||
       !bootstrap::wire::codec::token_ok(verified.token)||verified.token.epoch!=m->base.epoch||!verified.checksum||!bootstrap::valid(verified.basis)||
       !native_guest_role::valid(installed)||installed.op!=native_guest_role::Op::grant||
       !(installed.scope.token==verified.token)||installed.scope.identity.member!=member.player()||
       member.manifest()!=m->target.manifest||member.campaign()!=m->campaign)return {};
    return Origin{*m,verified.token,member,transfer,port,verified.checksum,verified.basis};
}
inline bool compatible(const Origin& old,const dropin_local::Manifest& fresh,const personal::Binding& member,
    const std::filesystem::path& transfer,std::uint16_t port){
    return dropin_local::valid(fresh)&&stock_map(fresh.target.adapter)&&fresh.world==old.previous.world&&
        fresh.campaign==old.previous.campaign&&bootstrap::compatible_world(old.previous.target,fresh.target)&&
        same(old.member,member)&&member.manifest()==fresh.target.manifest&&member.campaign()==fresh.campaign&&
        transfer==old.transfer&&port==old.port;
}
inline bool successor(const Origin& old,const dropin_local::Manifest& fresh,const personal::Binding& member,
    const std::filesystem::path& transfer,std::uint16_t port){
    return compatible(old,fresh,member,transfer,port)&&bootstrap::newer(fresh.base,old.previous.base)&&
        (fresh.base.epoch!=old.previous.base.epoch||fresh.target.adapter==old.previous.target.adapter);
}
// A transient guest socket loss need not force a new host save: the
// original live Host may still own the exact immutable offered baseline.
// This candidate is NOT authority by itself; the new live offer must prove
// the same host/session/base and a genuinely new probe identity below.
inline bool same_baseline(const Origin& old,const dropin_local::Manifest& fresh,const personal::Binding& member,
    const std::filesystem::path& transfer,std::uint16_t port){
    return old.basis==bootstrap::Basis::live_after_save&&old.checksum&&
        compatible(old,fresh,member,transfer,port)&&dropin_local::same(old.previous,fresh);
}
inline bool candidate(const Origin& old,const dropin_local::Manifest& fresh,const personal::Binding& member,
    const std::filesystem::path& transfer,std::uint16_t port){
    return successor(old,fresh,member,transfer,port)||same_baseline(old,fresh,member,transfer,port);
}
inline bool matches(const Origin& old,const dropin_local::Manifest& fresh,const bootstrap::Offer& live){
    if(!candidate(old,fresh,old.member,old.transfer,old.port)||!(fresh.base==live.base)||fresh.campaign!=live.campaign||
       fresh.target.adapter!=live.target.adapter||!bootstrap::compatible_world(fresh.target,live.target)||
       !bootstrap::wire::codec::token_ok(live.token)||live.token==old.socket||live.token.epoch!=fresh.base.epoch||
       !bootstrap::valid(live.basis))return false;
    // Host::offer assigns monotonic peer/offer serials in one actual
    // transport session, and Host::fence prevents reissuing this base after
    // save/load/travel. Same-base reconnect additionally requires the same
    // immutable snapshot checksum and exact live-after-save basis. A stored
    // file alone, an old Probe token or a restarted host cannot satisfy it.
    if(same_baseline(old,fresh,old.member,old.transfer,old.port))
        return live.token.session==old.socket.session&&live.token.peer>old.socket.peer&&live.token.serial>old.socket.serial&&
            live.basis==old.basis&&live.checksum==old.checksum;
    // New checkpoint/route must advance the authoritative baseline.
    return fresh.base.epoch==old.previous.base.epoch?live.token.session==old.socket.session:live.token.session!=old.socket.session;
}
inline bool returning_group(const personal::CheckpointResult& group,const personal::Binding& member){
    if(group.status!=personal::Status::restored||group.members.empty()||group.members.size()>bootstrap::max_guests)return false;
    unsigned match=0;
    for(const auto& row:group.members)if(same(row.key,member)){
        ++match;if(!row.expected_revision||!pending_inventory::managed_state(row.state))return false;
    }
    return match==1;
}
inline bool durable_returning(const Origin& old,const dropin_local::Manifest& fresh)noexcept{
    try{
        const personal::Store store(old.transfer.parent_path());
        return returning_group(store.load_checkpoint(fresh.target,fresh.campaign,
            {fresh.base.level,fresh.base.receipt,fresh.base.byte_count}),old.member);
    }catch(...){return false;}
}
// Explicit checked Join after a previous actual managed actor retired.
// A complete fresh Probe on the locally verified export may name a new
// host process/session whose counters started over. Automatic Retry is
// unchanged: only this user action can accept that new incarnation.
inline bool explicit_matches(const Origin& old,const dropin_local::Manifest& fresh,const personal::Binding& member,
    const std::filesystem::path& transfer,std::uint16_t port,const bootstrap::Offer& live){
    if(!compatible(old,fresh,member,transfer,port)||!(fresh.base==live.base)||fresh.campaign!=live.campaign||
       fresh.target.adapter!=live.target.adapter||!bootstrap::compatible_world(fresh.target,live.target)||
       !bootstrap::wire::codec::token_ok(live.token)||live.token==old.socket||live.token.epoch!=fresh.base.epoch||
       !live.checksum||live.basis!=bootstrap::Basis::live_after_save)return false;
    if(live.token.session==old.socket.session)
        return live.token.peer>old.socket.peer&&live.token.serial>old.socket.serial&&matches(old,fresh,live);
    // Session identity is independently issued by the new live host, not
    // read from candidate.bin. No monotonic epoch/generation across process
    // restart is fabricated. A fresh complete offer and exact exported
    // bytes are still required by the actual Ticket.
    return true;
}
inline bool explicit_returning(const Origin& old,const dropin_local::Manifest& fresh,const personal::Binding& member,
    const std::filesystem::path& transfer,std::uint16_t port,const bootstrap::Offer& live)noexcept{
    try{
        if(!explicit_matches(old,fresh,member,transfer,port,live))return false;
        const personal::Store store(transfer.parent_path());
        auto rows=store.load_checkpoint(fresh.target,fresh.campaign,{fresh.base.level,fresh.base.receipt,fresh.base.byte_count});
        // The current native managed custody provider restores an exact
        // single independent row. No missing/foreign group or starter
        // substitution after a known prior live managed admission.
        return pending_inventory::exact_group(rows,member,true);
    }catch(...){return false;}
}
class ExplicitHistory final{
    std::optional<Origin> last_;
    bool unavailable_{};
public:
    const Origin* prior()const noexcept{return last_?&*last_:nullptr;}
    bool unavailable()const noexcept{return unavailable_;}
    // Set only after the actual local CActor/Game/body's acknowledged role.
    // The title check and queued surface cannot manufacture this history.
    void remember(const Origin& value)noexcept{
        try{last_=value;unavailable_=false;}
        catch(...){last_.reset();unavailable_=true;}
    }
};
inline ExplicitHistory& explicit_history(){static ExplicitHistory history;return history;}
class Retry final{
    std::optional<Origin> source_;
    std::uint64_t since_{},last_{};
    unsigned attempts_{};
public:
    bool arm(Origin one,std::uint64_t now){
        if(source_)return false;
        source_=std::move(one);since_=now;last_=0;attempts_=0;return true;
    }
    void clear()noexcept{source_.reset();since_=last_=0;attempts_=0;}
    const Origin* source()const noexcept{return source_?&*source_:nullptr;}
    bool live(std::uint64_t now)const noexcept{return source_&&now>=since_&&now-since_<timeout_ms;}
    bool attempt(std::uint64_t now)noexcept{
        if(!live(now)||attempts_>=max_attempts||(attempts_&&(now<last_||now-last_<retry_ms)))return false;
        ++attempts_;last_=now;return true;
    }
    bool exhausted()const noexcept{return attempts_>=max_attempts;}
    bool complete(const dropin_local::Manifest& candidate,const bootstrap::Offer& live_offer,std::uint64_t now){
        if(!live(now)||!attempts_||!matches(*source_,candidate,live_offer))return false;
        clear();return true; // one stock queue; no automatic second loader
    }
};
}
