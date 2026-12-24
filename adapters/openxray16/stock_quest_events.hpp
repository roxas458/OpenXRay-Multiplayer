#pragma once
#include <cstdint>

namespace oxrmp::stock_quest::events {
// This is only a local wake-up hint. Never carry a task ID, native item, caller
// identity, reward or script argument. No request can arm/mark it remotely.
struct Scope {
    std::uint64_t epoch{},level{};
    std::uint32_t generation{};
    const void* registry{};
    const void* manager{};
    bool valid()const noexcept{return epoch&&level&&(generation&1u)&&registry&&manager;}
};
class Hints {
    Scope scope_{};
    bool pending_{};
public:
    // Only after verifying the actual host actor, canonical ALife registry and
    // exact current task manager cache; this also consumes prior dirty hints.
    void arm(Scope next)noexcept{scope_=next.valid()?next:Scope{};pending_=false;}
    void mark(const void* manager)noexcept{if(scope_.manager&&manager==scope_.manager)pending_=true;}
    void forget(const void* manager)noexcept{if(scope_.manager==manager)clear();}
    bool pending()const noexcept{return pending_;}
    void clear()noexcept{scope_={};pending_=false;}
};
// Stock callbacks and Level owner frame execute on the game thread. Calls on
// any other thread see an unarmed hint; no cross-thread pointers or reads.
inline Hints& owner()noexcept{static thread_local Hints hints;return hints;}
}
