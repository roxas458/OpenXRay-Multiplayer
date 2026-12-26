#pragma once
#include "dropin_member_binding.hpp"
#include "oxrmp/native_guest_role.hpp"
#include "pending_inventory_activation.hpp"
#include "managed_rejoin_timing.hpp"

// Local same-PC retry after the exact acknowledged native guest has retired.
// This contains no transport connection, game loader, save writer or Ready.
namespace oxrmp::managed_rejoin {
constexpr auto timeout_ms=managed_rejoin_timing::guest_wait_ms,retry_ms=managed_rejoin_timing::probe_retry_ms;
constexpr unsigned max_attempts=managed_rejoin_timing::per_candidate_attempts,max_total_attempts=managed_rejoin_timing::total_attempts;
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
    // Native host restoration currently accepts exactly one independent
    // managed member. Never queue a group the actual owner cannot restore.
    return pending_inventory::exact_group(group,member,true);
}
enum class GroupRead { verified,retry,invalid };
inline GroupRead returning_status(const Origin& old,const dropin_local::Manifest& fresh)noexcept{
    try{
        const personal::Store store(old.transfer.parent_path());
        const auto group=store.load_checkpoint(fresh.target,fresh.campaign,
            {fresh.base.level,fresh.base.receipt,fresh.base.byte_count});
        // Another local writer can hold the durable store lock briefly.
        // Its transient unavailability is not a missing or foreign group.
        if(group.status==personal::Status::unavailable)return GroupRead::retry;
        const auto primary=dropin_member::binding(old.transfer,fresh.target,fresh.campaign);
        const auto party=dropin_member::party_bindings(old.transfer,fresh.target,fresh.campaign);
        return primary&&party&&pending_inventory::select_member(group.members,old.member)&&pending_inventory::exact_group(group,*party,true)?
            GroupRead::verified:GroupRead::invalid;
    }catch(...){return GroupRead::retry;}
}
inline bool durable_returning(const Origin& old,const dropin_local::Manifest& fresh)noexcept{
    return returning_status(old,fresh)==GroupRead::verified;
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
        const auto primary=dropin_member::binding(transfer,fresh.target,fresh.campaign);
        const auto party=dropin_member::party_bindings(transfer,fresh.target,fresh.campaign);
        return primary&&party&&pending_inventory::select_member(rows.members,member)&&pending_inventory::exact_group(rows,*party,true);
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
    std::optional<dropin_local::Manifest> newest_;
    std::uint64_t since_{},last_{};
    unsigned candidate_attempts_{},total_attempts_{},queue_attempt_{};
    bool rejected_=false;
    bool queue_pending_=false;
    std::optional<bootstrap::Token> last_queue_token_;
public:
    bool arm(Origin one,std::uint64_t now){
        if(source_)return false;
        source_=std::move(one);since_=now;last_=0;candidate_attempts_=total_attempts_=queue_attempt_=0;newest_.reset();last_queue_token_.reset();rejected_=queue_pending_=false;return true;
    }
    void clear()noexcept{source_.reset();newest_.reset();last_queue_token_.reset();since_=last_=0;candidate_attempts_=total_attempts_=queue_attempt_=0;rejected_=queue_pending_=false;}
    const Origin* source()const noexcept{return source_?&*source_:nullptr;}
    bool live(std::uint64_t now)const noexcept{return source_&&now>=since_&&now-since_<timeout_ms;}
    bool global_exhausted()const noexcept{return total_attempts_>=max_total_attempts;}
    // Old same-baseline probes may time out while the real host transitions.
    // Once a genuinely newer compatible candidate appears, budget it
    // independently. Never revive an older candidate or same-generation
    // substituted receipt even if the transfer directory temporarily reverts.
    bool nominate(const dropin_local::Manifest& fresh){
        if(!source_||queue_pending_||!candidate(*source_,fresh,source_->member,source_->transfer,source_->port))return false;
        if(newest_){
            if(dropin_local::same(*newest_,fresh))return true;
            if(!bootstrap::newer(fresh.base,newest_->base))return false;
        }
        newest_=fresh;candidate_attempts_=0;rejected_=false;return true;
    }
    void reject_candidate(const dropin_local::Manifest& fresh)noexcept{
        if(newest_&&dropin_local::same(*newest_,fresh))rejected_=true;
    }
    bool candidate_exhausted()const noexcept{return rejected_||candidate_attempts_>=max_attempts;}
    bool attempt(const dropin_local::Manifest& fresh,std::uint64_t now){
        if(!live(now)||global_exhausted()||!nominate(fresh)||candidate_exhausted()||
           (total_attempts_&&(now<last_||now-last_<retry_ms)))return false;
        ++candidate_attempts_;++total_attempts_;last_=now;return true;
    }
    bool reserve_queue(const dropin_local::Manifest& candidate,const bootstrap::Offer& live_offer,std::uint64_t now){
        if(!live(now)||!candidate_attempts_||queue_pending_||queue_attempt_==total_attempts_||rejected_||!newest_||!dropin_local::same(*newest_,candidate)||
           !matches(*source_,candidate,live_offer))return false;
        // A prior refused prequeue check does not authorize recycling that
        // Probe. A new endpoint in the same actual host session has a new
        // monotonically issued peer AND offer serial, including after a
        // replacement save. A different epoch still needs matches() proof.
        if(last_queue_token_&&live_offer.token.session==last_queue_token_->session&&live_offer.token.epoch==last_queue_token_->epoch&&
           (live_offer.token.peer<=last_queue_token_->peer||live_offer.token.serial<=last_queue_token_->serial))return false;
        last_queue_token_=live_offer.token;queue_attempt_=total_attempts_;queue_pending_=true;return true;
    }
    bool queue_result(bool queued)noexcept{
        if(!queue_pending_)return false;
        queue_pending_=false;
        // Only a genuinely accepted stock surface queue consumes retry.
        // A clean false from queue() occurred BEFORE the pending frontend
        // and native KERNEL:start. The spent attempt/token stays burned;
        // another fresh Probe can prove a later committed host world.
        if(queued)clear();
        return true;
    }
};
}
