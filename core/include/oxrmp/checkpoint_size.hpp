#pragma once
#include <cstdint>

namespace oxrmp::checkpoint_size {
// Stock CoP file: marker, ALife version, uncompressed length, then RTC bytes.
// byte_count is descriptive metadata; it never grants an allocation or a read.
inline constexpr std::uint64_t header_bytes=3*sizeof(std::uint32_t);
inline constexpr std::uint64_t compressed_max=128ull*1024*1024;
inline constexpr bool valid_image(std::uint64_t n) noexcept {
    return n>header_bytes && n<=header_bytes+compressed_max;
}
}
