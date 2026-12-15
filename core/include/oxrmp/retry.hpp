#pragma once
#include <chrono>
#include <algorithm>
namespace oxrmp {
// Per-level policy: retry transient failures, never retry explicit rejection.
// Time is supplied by the caller so the policy can be tested without sleeps.
class Retry {
public:
    using Clock=std::chrono::steady_clock;
    bool due(Clock::time_point now) const noexcept {
        return !blocked_ && now>=next_;
    }
    unsigned failed(Clock::time_point now) noexcept {
        const unsigned delay=delay_;
        next_=now+std::chrono::seconds(delay);
        delay_=std::min(8u,delay_*2u);
        return delay;
    }
    void connected() noexcept { delay_=1; }
    void reject() noexcept { blocked_=true; }
    void reset() noexcept { *this=Retry{}; }
private:
    Clock::time_point next_=Clock::time_point::min();
    unsigned delay_=1;
    bool blocked_=false;
};
}
