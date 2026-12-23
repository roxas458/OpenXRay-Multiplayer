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
}
