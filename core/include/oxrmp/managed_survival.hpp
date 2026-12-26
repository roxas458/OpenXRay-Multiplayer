#pragma once
#include <cstdint>
#include <optional>

namespace oxrmp::managed_survival {
// Exact detached original INFO_DATA presence/receive timestamps. An
// absent optional Snapshot means an older, unknown personal owner, while
// a known empty Snapshot denotes two genuinely absent private info rows.
// The Lua persistent counter is separate; never infer it from either flag.
struct Snapshot {
    std::optional<std::uint64_t> marked,anabiotic;
    std::optional<std::uint32_t> counter;
};
inline bool operator==(const Snapshot& a,const Snapshot& b)noexcept{
    return a.marked==b.marked&&a.anabiotic==b.anabiotic&&a.counter==b.counter;
}
inline bool operator!=(const Snapshot& a,const Snapshot& b)noexcept{return !(a==b);}
inline bool valid(const Snapshot& s)noexcept{
    const auto time=[](const auto& t){return !t||(*t&&*t!=UINT64_MAX);};
    return time(s.marked)&&time(s.anabiotic)&&(!s.counter||*s.counter<=1000000u);
}
// Original CoP marks are durable; anabiotic is a timed callback state,
// cleared only after the actual second stage. The profile format retains
// both for lossless decode, but cannot restore a live drug from this row
// alone. Until that continuation exists, never checkpoint or import it.
inline bool checkpointable(const std::optional<Snapshot>& s)noexcept{
    return !s||!s->anabiotic;
}
}
