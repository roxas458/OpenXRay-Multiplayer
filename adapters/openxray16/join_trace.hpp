#pragma once
#include "bounded_format.hpp"
#include <array>
#include <chrono>
#include <cstddef>

// Diagnostics only. Admitting a guest has many silent refusal and waiting
// points on both sides. Report the one holding it, at most once per ten
// seconds each. The text is a fixed literal and a source line: no names,
// addresses, identities or credentials. Never changes a decision.
namespace oxrmp::join_trace {
using Sink=void(*)(const char*);
inline Sink sink=nullptr; // installed by the engine runtime; silent elsewhere
inline void note(const char* why,unsigned line=__builtin_LINE())noexcept{
    if(!sink)return;
    struct Seen{const char* why{};unsigned line{};std::chrono::steady_clock::time_point at{};};
    static std::array<Seen,32> seen{};
    static std::size_t next=0;
    const auto now=std::chrono::steady_clock::now();
    Seen* slot=nullptr;
    for(auto& entry:seen)if(entry.line==line&&entry.why==why){slot=&entry;break;}
    if(slot){
        if(now-slot->at<std::chrono::seconds(10))return;
    }else{
        slot=&seen[next++%seen.size()];
    }
    *slot={why,line,now};
    char text[192];
    bounded_format(text,"OXRMP join: %s (line %u)",why,line);
    sink(text);
}
}
