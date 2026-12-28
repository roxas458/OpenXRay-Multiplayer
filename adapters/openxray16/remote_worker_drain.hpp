#pragma once
#include <chrono>
#include <future>

namespace oxrmp::remote_worker {
// Caller has already proved that no owner still needs this result.
// A cancelled disk read cannot be interrupted. Never wait on it on the
// title thread, and never let an obsolete exception poison a fresh attempt.
template<class T> bool drained(std::future<T>& work) noexcept {
    if(!work.valid())return true;
    try{
        if(work.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return false;
        (void)work.get();
    }catch(...){return !work.valid();}
    return true;
}
}
