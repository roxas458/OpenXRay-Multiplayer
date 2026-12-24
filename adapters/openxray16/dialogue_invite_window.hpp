#pragma once
#include <chrono>
#include <cstdint>

namespace oxrmp::dialogue_invites {
// No stored action or native pointer. Only a *currently live* invite from
// the bridge may be passed here; endpoint::claim revalidates the lease.
struct Poll {bool first=false,attempt=false;};
struct Window {
    using Clock=std::chrono::steady_clock;
    std::uint64_t peer=0;
    std::uint32_t sequence=0;
    Clock::time_point last{},opened{};
    Poll observe(std::uint64_t p,std::uint32_t s,Clock::time_point now,bool campaign) noexcept {
        if(!p||!s){*this=Window{};return {};}
        if(p!=peer||s!=sequence){peer=p;sequence=s;last=opened=now;return {true,campaign};}
        // Throttle ray/identity checks while the host approaches. Never
        // prolong the bridge's 8 s lease, even if a stale sample were held.
        if(!campaign||now<last||now-opened>=std::chrono::seconds(8)||now-last<std::chrono::milliseconds(250))return {};
        last=now;return {false,true};
    }
};
// Guest-only explanation of silence after a forwarded invite. A displayed
// hint is deliberately not a receipt, refusal, retry or proof of host range.
class GuestWait {
public:
    using Clock=std::chrono::steady_clock;
private:
    struct Target {std::uint64_t level=0,npc=0;};
    Target pending_{},forwarded_{};
    Clock::time_point deadline_{};
public:
    void sent(std::uint64_t level,std::uint64_t npc) noexcept {pending_={level,npc};}
    // Called only for a reply Endpoint matched to the outstanding sequence.
    // A denied second request does not invalidate an earlier forwarded one.
    void reply(bool accepted,Clock::time_point now) noexcept {
        if(accepted&&pending_.level&&pending_.npc){
            forwarded_=pending_;deadline_=now+std::chrono::seconds(9);
        }
        pending_={};
    }
    void offered(std::uint64_t level,std::uint64_t npc) noexcept {
        if(forwarded_.level==level&&forwarded_.npc==npc)forwarded_={};
        if(pending_.level==level&&pending_.npc==npc)pending_={};
    }
    bool timeout(Clock::time_point now) noexcept {
        if(!forwarded_.npc||now<deadline_)return false;
        forwarded_={};return true;
    }
};

}
