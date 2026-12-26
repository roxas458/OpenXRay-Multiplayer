#pragma once
#include "corpse_rig_native.hpp"
namespace oxrmp::held {
// Fingerprint the actual loaded rigid stock offset using the existing
// canonical local millimeter/quaternion quantization; neither peer selects
// an arbitrary transmitted attachment transform.
inline std::uint64_t native_mount_offset_id(const Fmatrix& actual){
    const auto b=corpse_pose::native_rig::capture(actual);if(!b)return 0;
    std::uint64_t h=14695981039346656037ull;
    const auto word=[&](std::uint16_t v){h^=std::uint8_t(v);h*=1099511628211ull;h^=std::uint8_t(v>>8);h*=1099511628211ull;};
    for(auto x:b->mm)word(std::uint16_t(x));for(auto x:b->q)word(std::uint16_t(x));
    return h;
}
}
