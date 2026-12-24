#pragma once
#include <atomic>
#include <cstdint>
namespace oxrmp::live_inventory {
// Event observations ONLY, never replay or suppress a stock native event.
// ModifyFrame() uses Device.dwFrame, so same-frame mutations can otherwise
// escape a two-read audit. This does not synchronize native registries: an
// independently verified current/frozen owner thread is still required.
class Events final{
    static inline std::atomic<unsigned> watches_{0};
    static inline std::atomic<std::uint64_t> serial_{1};
public:
    static void note()noexcept{
        if(!watches_.load(std::memory_order_acquire))return;
        auto n=serial_.load(std::memory_order_relaxed);
        while(n!=UINT64_MAX&&!serial_.compare_exchange_weak(n,n+1,std::memory_order_acq_rel,std::memory_order_relaxed)){}
    }
    class Watch final{
        std::uint64_t mark_{};
    public:
        Watch()noexcept{watches_.fetch_add(1,std::memory_order_acq_rel);mark_=serial_.load(std::memory_order_acquire);}
        ~Watch(){watches_.fetch_sub(1,std::memory_order_acq_rel);}
        Watch(const Watch&)=delete;Watch& operator=(const Watch&)=delete;
        bool current()const noexcept{return mark_!=UINT64_MAX&&serial_.load(std::memory_order_acquire)==mark_;}
    };
};
}
