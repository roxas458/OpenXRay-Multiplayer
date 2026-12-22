#pragma once
#include <cstdint>
class CActor;
namespace oxrmp::runtime {
// Implemented in the patched Level.cpp translation unit only.
void frame(CActor*,const char*);
void campaign_destroyed(std::uint16_t id) noexcept;
void draw_campaign();
void shutdown() noexcept;
}
