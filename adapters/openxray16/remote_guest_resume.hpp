#pragma once
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include "oxrmp/remote_member_auth.hpp"
#include "oxrmp/checkpoint_transfer.hpp"
#include "managed_rejoin_timing.hpp"
#include <chrono>
#include <string>

namespace oxrmp::remote_join_menu {
// Value-only continuation of the user's explicit native Join. Neither a
// credential secret, old socket, install mark, role, body, nor old local
// checkpoint path survives an actual native scene teardown in this record.
struct ResumeOrigin final {
    std::string host;
    std::uint16_t port{};
    bootstrap::Offer previous;
    party_profile::World world;
    personal::Binding member;
    std::uint32_t minimum_generation{}; // actual signed supplemental trial retry requires a strictly newer writer
    // Process-local bounded retry continuation. These values may survive
    // only a replacement map attempt derived from this previously admitted
    // member, never confer any new role/ready or extend a deadline.
    using Clock=std::chrono::steady_clock;
    Clock::time_point retry_deadline{};
    unsigned retry_attempts{};
    std::optional<bootstrap::BaselineId> retry_floor;
    std::optional<bootstrap::Token> retry_token;
    Clock::time_point retry_verified_at{}; // actual local verified import + signed load reservation
    // Existing bounded native route: signed map load, original initial
    // setup wait, then the native-request owner window. The five-minute
    // title search is independent; finishing this ONE already queued
    // exact map must not be mistaken for opening another connection.
    static constexpr auto native_handoff_window=checkpoint_transfer::native_load_timeout+
        std::chrono::seconds(30)+checkpoint_transfer::native_request_timeout;

    bool valid()const noexcept{
        return !host.empty()&&host.size()<=15&&host.find('\0')==std::string::npos&&port&&world.valid()&&
            previous.basis==bootstrap::Basis::checkpoint_bound&&bootstrap::wire::codec::offer_ok(previous)&&
            previous.campaign==member.campaign()&&previous.target.manifest==member.manifest();
    }
    bool matches(const bootstrap::Offer& offer,const party_profile::World& actual,const personal::Binding& exact)const noexcept{
        return valid()&&bootstrap::same(previous,offer)&&actual==world&&exact.campaign()==member.campaign()&&
            exact.manifest()==member.manifest()&&exact.player()==member.player();
    }
    // Same exact approved member may reconnect to the current unchanged
    // baseline after ordinary network loss, or a genuinely newer verified
    // baseline after host checkpoint/load/travel. In either case it MUST be
    // a new offered token on a fresh handshake. No rollback to a stale source.
    bool candidate(const bootstrap::Offer& offer,const party_profile::World& actual)const noexcept{
        return valid()&&bootstrap::wire::codec::offer_ok(offer)&&offer.basis==bootstrap::Basis::checkpoint_bound&&
            offer.campaign==previous.campaign&&bootstrap::compatible_world(offer.target,previous.target)&&actual==world&&
            !(offer.token==previous.token)&&(!retry_token||!(*retry_token==offer.token))&&
            (!retry_floor||offer.base==*retry_floor||bootstrap::newer(offer.base,*retry_floor))&&(minimum_generation?
                // A just-enrolled late member may still be rejoining while
                // the host performs another real save/level transition. In
                // the same epoch only that actual map is eligible; a newer
                // native scene epoch can name another verified campaign map,
                // but cannot drop the signed monotonically increasing
                // writer-generation floor. The host still independently
                // proves the actual enrolled profile, never a fake starter.
                ((offer.base.epoch>previous.base.epoch||
                  (offer.base.epoch==previous.base.epoch&&offer.base.level==previous.base.level))&&
                 offer.base.generation>=minimum_generation&&bootstrap::newer(offer.base,previous.base)):(offer.base==previous.base||bootstrap::newer(offer.base,previous.base)));
    }
    bool retry_live(Clock::time_point now)const noexcept{
        return valid()&&retry_deadline!=Clock::time_point{}&&
            now>=retry_deadline-std::chrono::milliseconds(managed_rejoin_timing::guest_wait_ms)&&
            now<retry_deadline&&retry_attempts<=managed_rejoin_timing::total_attempts;
    }
    bool begin_retry(Clock::time_point now)noexcept{
        if(!valid())return false;
        if(retry_deadline==Clock::time_point{}){
            if(retry_attempts||retry_floor||retry_token||retry_verified_at!=Clock::time_point{})return false;
            retry_deadline=now+std::chrono::milliseconds(managed_rejoin_timing::guest_wait_ms);
        }
        return retry_live(now);
    }
    bool waiting_probe_slot(Clock::time_point now)const noexcept{
        if(!retry_live(now)||retry_attempts>=managed_rejoin_timing::total_attempts)return false;
        const auto start=retry_deadline-std::chrono::milliseconds(managed_rejoin_timing::guest_wait_ms);
        return now<start+std::chrono::milliseconds(managed_rejoin_timing::remote_probe_offset_ms(retry_attempts));
    }
    bool next_attempt(Clock::time_point now,bool member_available,bool route_available)noexcept{
        if(!member_available||!route_available||!retry_live(now)||retry_attempts>=managed_rejoin_timing::total_attempts||waiting_probe_slot(now))return false;
        ++retry_attempts;return true;
    }
    bool same_retry(const ResumeOrigin& b)const noexcept{
        return host==b.host&&port==b.port&&world==b.world&&bootstrap::same(previous,b.previous)&&
            member.player()==b.member.player()&&member.campaign()==b.member.campaign()&&member.manifest()==b.member.manifest()&&
            minimum_generation==b.minimum_generation&&retry_deadline==b.retry_deadline&&retry_attempts==b.retry_attempts&&
            retry_floor==b.retry_floor&&retry_token==b.retry_token&&retry_verified_at==b.retry_verified_at;
    }
    // Called only after the actual verified immutable import and signed
    // native load reservation for this exact same durable member. Merely
    // seeing a remote unauthenticated offer cannot raise this floor.
    bool note_candidate(const bootstrap::Offer& verified,const party_profile::World& actual,const personal::Binding& exact,Clock::time_point now)noexcept{
        if(!retry_live(now)||!retry_attempts||!candidate(verified,actual)||exact.player()!=member.player()||
           exact.campaign()!=member.campaign()||exact.manifest()!=member.manifest()||
           (retry_verified_at!=Clock::time_point{}&&now<retry_verified_at))return false;
        retry_floor=verified.base;retry_token=verified.token;retry_verified_at=now;return true;
    }
    // Evidence that this exact candidate was verified IN the original
    // search window. This is historical value evidence only, not a new
    // socket, key, native body or permission to restart a timed-out probe.
    bool recorded_candidate(const bootstrap::Offer& verified,const party_profile::World& actual,const personal::Binding& exact,Clock::time_point now)const noexcept{
        return retry_verified_at!=Clock::time_point{}&&now>=retry_verified_at&&retry_live(retry_verified_at)&&
            retry_attempts&&retry_floor&&*retry_floor==verified.base&&retry_token&&*retry_token==verified.token&&
            bootstrap::wire::codec::offer_ok(verified)&&verified.basis==bootstrap::Basis::checkpoint_bound&&
            verified.campaign==previous.campaign&&bootstrap::compatible_world(verified.target,previous.target)&&actual==world&&
            exact.player()==member.player()&&exact.campaign()==member.campaign()&&exact.manifest()==member.manifest();
    }
    // Queueing a new title candidate or rearming after actual link loss
    // STILL requires the current original search lifetime.
    bool observed_candidate(const bootstrap::Offer& verified,const party_profile::World& actual,const personal::Binding& exact,Clock::time_point now)const noexcept{
        return retry_live(now)&&recorded_candidate(verified,actual,exact,now);
    }
    // A verified, already queued native map can finish load and its first
    // actual role/late-first receipt across the search deadline. The caller
    // still independently proves the exact active native receipt. Carry
    // only the ORIGINAL (possibly elapsed) retry budget; never create a
    // new dial opportunity merely because a map finished loading.
    bool inherit_retry(const ResumeOrigin& prior,Clock::time_point now)noexcept{
        if(host!=prior.host||port!=prior.port||!prior.recorded_candidate(previous,world,member,now)||
           now-prior.retry_verified_at>=native_handoff_window)return false;
        retry_deadline=prior.retry_deadline;retry_attempts=prior.retry_attempts;
        retry_floor=prior.retry_floor;retry_token=prior.retry_token;retry_verified_at=prior.retry_verified_at;return true;
    }
    void reset_retry()noexcept{retry_deadline={};retry_attempts=0;retry_floor.reset();retry_token.reset();retry_verified_at={};}
    bool durable()const noexcept{
        try{
            if(!valid())return false;
            const auto saved=remote_member_auth::load(remote_member_auth::Role::guest,previous.target,previous.campaign,member.player(),true);
            return saved&&saved->binding().player()==member.player()&&saved->binding().campaign()==member.campaign()&&saved->binding().manifest()==member.manifest();
        }catch(...){return false;}
    }
};
}
