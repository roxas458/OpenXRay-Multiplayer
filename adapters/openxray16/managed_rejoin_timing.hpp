#pragma once
#include <cstdint>
namespace oxrmp::managed_rejoin_timing {
// Bound actual Windows ALife/asset loading, not an ordinary network ping.
// A slow source teardown or post-load owner frame must not exhaust the
// successor's probe attempts. Title interaction still cancels immediately.
inline constexpr std::uint64_t native_load_ms=120000;
inline constexpr std::uint64_t host_export_ms=120000;
inline constexpr std::uint64_t guest_wait_ms=300000;
inline constexpr std::uint64_t probe_retry_ms=2000;
inline constexpr unsigned per_candidate_attempts=15,total_attempts=60;
}
