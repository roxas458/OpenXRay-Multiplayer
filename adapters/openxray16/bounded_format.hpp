#pragma once
#include <cstddef>
#include <cstdarg>
#include <cstdio>

namespace oxrmp {
// Native game headers can inherit GameSpy's Windows object-like macro
// snprintf -> _snprintf. A qualified std::snprintf is still expanded.
// Format via the standard variadic sibling instead, leaving the stock
// macro in scope for its original consumers. Every destination is an
// array, so the exact capacity cannot drift away from the formatting call.
template<std::size_t N>
inline void bounded_format(char (&out)[N],const char* format,...){
    static_assert(N>0);
    va_list args;
    va_start(args,format);
    const int written=std::vsnprintf(out,N,format,args);
    va_end(args);
    if(written<0)out[0]='\0';
    out[N-1]='\0';
}
}
