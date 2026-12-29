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
// The exact admitted role may outlive a temporarily busy Windows
// Credential Manager writer. Three fast attempts are followed by a low
// frequency retry while that same authenticated actual owner remains alive.
// No credentials from a retired or merely downloaded checkpoint are saved.
inline constexpr unsigned credential_fast_attempts=3;
constexpr std::uint64_t credential_retry_delay_ms(unsigned attempted)noexcept{
    return attempted<credential_fast_attempts?1000:10000;
}
// Pending role/late-enrollment setup has a short existing deadline (the
// signed late-first notice only lives for ten seconds). Keep protected
// write/readback retries paced at one second inside that original window;
// a ten-second backoff could otherwise prevent the fourth attempt entirely.
// This is NOT a link/role/notice lifetime or a new connection attempt.
inline constexpr std::uint64_t pending_credential_retry_ms=1000;
constexpr std::uint64_t pending_credential_retry_delay_ms()noexcept{return pending_credential_retry_ms;}
// A refused or briefly unavailable remote host can fail a probe immediately.
// Preserve four quick LAN reconnect opportunities, but don't spend all 60
// attempts before the allowed stock map load plus new common writer finish.
// Slots are offsets from the original loss, not delays reset by a map retry.
inline constexpr unsigned quick_attempts=4;
static_assert(quick_attempts>1&&quick_attempts<total_attempts);
static_assert(guest_wait_ms/total_attempts>=probe_retry_ms);
constexpr std::uint64_t remote_probe_offset_ms(unsigned used) noexcept{
    if(used>=total_attempts)return guest_wait_ms;
    if(used<quick_attempts)return used*probe_retry_ms;
    constexpr auto quick_span=(quick_attempts-1)*probe_retry_ms;
    constexpr auto spread=guest_wait_ms-guest_wait_ms/total_attempts-quick_span;
    return quick_span+(used-(quick_attempts-1))*spread/(total_attempts-quick_attempts);
}
}
