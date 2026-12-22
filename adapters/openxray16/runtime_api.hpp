#pragma once
#include <cstdint>
class CActor;
namespace oxrmp::runtime {
// Implemented in the patched Level.cpp translation unit only.
void frame(CActor*,const char*);
void campaign_destroyed(std::uint16_t id) noexcept;
void draw_campaign();
void talk_scene_seen() noexcept;
std::uint64_t talk_agent(std::uint16_t local) noexcept;
bool talk_shortcut(unsigned row);
bool guest_invite_talk(CActor*);
bool host_accept_talk();
void shutdown() noexcept;
}
